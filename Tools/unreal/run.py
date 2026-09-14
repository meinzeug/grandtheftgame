#!/usr/bin/env python3
"""Explicit Unreal build/authoring/test entry points; never downloads an engine."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("action", choices=["doctor", "build", "bootstrap", "editor", "test", "package"])
    args = parser.parse_args()
    if not os.environ.get("UE_ROOT"):
        raise SystemExit("Unreal is unavailable: set UE_ROOT to a licensed Unreal Engine 5.7 installation. See Docs/BUILD.md.")
    engine = Path(os.environ["UE_ROOT"]).expanduser().resolve()
    version_path = engine / "Engine/Build/Build.version"
    if not version_path.is_file():
        raise SystemExit(f"Invalid UE_ROOT: missing {version_path}")
    version = json.loads(version_path.read_text())
    if (version["MajorVersion"], version["MinorVersion"]) != (5, 7):
        raise SystemExit("This source targets Unreal 5.7. Review/migrate the project explicitly for another engine version.")
    project = str(ROOT / "Brackwater.uproject")
    editor = str(engine / "Engine/Binaries/Linux/UnrealEditor")
    cli = str(engine / "Engine/Binaries/Linux/UnrealEditor-Cmd")
    batches = engine / "Engine/Build/BatchFiles"
    (ROOT / "artifacts").mkdir(exist_ok=True)
    if args.action == "doctor":
        print(f"Engine 5.7.{version['PatchVersion']}: {engine}")
        return
    if args.action == "build":
        cmd = [str(batches / "Linux/Build.sh"), "BrackwaterEditor", "Linux", "Development", project, "-WaitMutex"]
    elif args.action == "bootstrap":
        report = ROOT / "artifacts/unreal-bootstrap.json"
        if report.exists():
            report.unlink()
        if not (ROOT / "Assets/Generated/catalog.json").is_file():
            raise SystemExit("Generate original assets first: Tools/dev.sh assets")
        subprocess.run([sys.executable, str(ROOT / "Tools/world/generate.py"), "--check"], check=True)
        cmd = [cli, project, "-run=pythonscript", f"-script={ROOT / 'Tools/unreal/bootstrap.py'}", "-unattended", "-nosplash", "-stdout", "-FullStdOutLogOutput"]
    elif args.action == "editor":
        cmd = [editor, project]
    elif args.action == "test":
        test_report = Path(tempfile.mkdtemp(prefix="unreal-tests-", dir=ROOT / "artifacts"))
        cmd = [cli, project, "-unattended", "-NullRHI", "-nosplash", "-ExecCmds=Automation RunTests Brackwater", "-TestExit=Automation Test Queue Empty", f"-ReportExportPath={test_report}", "-stdout"]
    else:
        cmd = [str(batches / "RunUAT.sh"), "BuildCookRun", f"-project={project}", "-platform=Linux", "-clientconfig=Development", "-build", "-cook", "-stage", "-pak", "-archive", f"-archivedirectory={ROOT / 'artifacts/package'}", "-utf8output", "-unattended"]
    env = dict(os.environ, BW_PROJECT_ROOT=str(ROOT))
    print(f"Running Unreal action: {args.action}", flush=True)
    subprocess.run(cmd, cwd=ROOT, env=env, check=True)
    if args.action == "test":
        summary = test_report / "index.json"
        if not summary.is_file():
            raise SystemExit("Unreal did not produce an automation report; test success is unconfirmed.")
        results = json.loads(summary.read_text(encoding="utf-8-sig"))
        if results.get("failed", -1) != 0 or results.get("succeeded", 0) < 2:
            raise SystemExit(f"Unreal automation did not pass both required tests: {summary}")
    if args.action == "bootstrap":
        report = ROOT / "artifacts/unreal-bootstrap.json"
        if not report.is_file() or not json.loads(report.read_text()).get("success"):
            raise SystemExit("Unreal exited without the bootstrap success report. Inspect the editor log.")


if __name__ == "__main__":
    main()
