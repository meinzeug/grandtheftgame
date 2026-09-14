# Build und Start

## Lokal geprüfter Entwicklungsclient

Ubuntu 24.04, GCC 13, CMake 3.28, Python 3.12. Benötigte Pakete:

```bash
sudo apt-get install --no-install-recommends build-essential cmake ninja-build libsdl2-dev libsdl2-ttf-dev libgl1-mesa-dev fonts-dejavu-core
./Tools/dev.sh test
./Tools/dev.sh play
```

Keine Downloads zur Spiel-Laufzeit. Für andere Linux-Distributionen entsprechende SDL2-/OpenGL-Entwicklungspakete installieren. Der Client nutzt standardmäßig DejaVu Sans unter `/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf`; `BW_FONT` kann eine andere lokale TTF-Datei angeben. Checkpoints liegen im durch SDL ermittelten Benutzer-Datenverzeichnis, auf diesem Linux normalerweise `~/.local/share/Brackwater/Development/checkpoint.sav`.

Ohne Grafiksystem kann nur der Kern gebaut werden:

```bash
cmake -S . -B build-core -DBW_BUILD_CLIENT=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build-core --parallel 6
ctest --test-dir build-core --output-on-failure
```

## Unreal 5.7 — vorbereiteter, noch nicht ausgeführter Weg

Eine lizenzierte Linux-Installation aus Epics Download oder verknüpftem Source-Zugang bereitstellen. Der offizielle Binärdownload benötigt eine Epic-Anmeldung; Zugangsdaten gehören nicht ins Repository. [Epic Linux Quickstart](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-quickstart-for-unreal-engine).

Für 5.7 nennt Epic Clang 20.1.8 bzw. die v26-Toolchain; ein beliebiges System-Clang ersetzt den passenden Sysroot nicht. [Epics Linux-Anforderungen](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-requirements-for-unreal-engine).

```bash
export UE_ROOT=/path/to/UnrealEngine-5.7
python3 Tools/unreal/run.py doctor
python3 Tools/unreal/run.py build
./Tools/dev.sh assets
python3 Tools/unreal/run.py bootstrap
python3 Tools/unreal/run.py test
python3 Tools/unreal/run.py editor
# Nach bestandenem PIE- und Content-Test:
python3 Tools/unreal/run.py package
```

`UE_ROOT` ist der Ordner oberhalb von `Engine`. Die Skripte ersetzen keine Installation und keinen Zugang. `bootstrap` muss vor dem ersten regulären Editor-/Spielstart laufen, da Maps und importierte Assets bewusst nicht eingecheckt sind. Vorher ist die konfigurierte Startmap nicht vorhanden. Bei Fehlern stehen Logs unter `Saved/Logs`; Erfolg wird zusätzlich in `artifacts/unreal-bootstrap.json` bestätigt. Einen vorhandenen generierten Level im Editor sichern/verschieben, bevor neu erzeugt wird.

Die VM hat nur ca. 38 GiB frei, Software-OpenGL und keinen funktionierenden Vulkan-Treiber. Für den nächsten Unreal-Meilenstein wird eine Entwicklungsumgebung mit geeigneter dedizierter GPU und deutlich mehr Speicher benötigt. Projektbudget: mindestens 200 GiB freier Arbeitsraum für Engine, Cache und Content; dies ist unsere Planung, keine pauschale Epic-Mindestanforderung. RAM reicht für den Beginn aus. Keine Engine-Binärdateien, DDC oder Build-Ausgaben committen.

## Kontinuierliche Integration

`.github/workflows/ci.yml` baut den portablen Kern mit Sanitizern und prüft Daten/Metadaten. Workflow angelegt, noch nicht auf GitHub ausgeführt. Unreal-CI benötigt einen separat eingerichteten Runner mit installiertem, lizenziertem UE 5.7. Keine Hardware-, PIE- oder Packaging-Aussage aus dem CMake-Test ableiten.
