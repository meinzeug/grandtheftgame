# Build und Start

## Godot — primärer, lokal geprüfter Weg

Ubuntu 24.04, Linux x86_64. Benötigt werden GCC/CMake/Ninja, Python, Git und Blender mit NumPy:

```bash
sudo apt-get install --no-install-recommends build-essential cmake ninja-build git python3 blender python3-numpy
./Tools/dev.sh setup
./Tools/dev.sh play
```

Auf dem aktuellen Rechner ist dies bereits eingerichtet. `setup` installiert die offizielle Godot-Binärdatei und godot-cpp unter `~/.local/share/brackwater/toolchains`, ohne sudo. URLs, Versionen und SHA-256-Prüfsummen liegen in `Tools/godot/toolchain.json`. Der erste Abruf benötigt Internet; danach kann mit lokalem Cache gearbeitet werden. Keine Engine-Binärdateien oder Zugangsdaten gehören ins Repository.

`build` kompiliert die C++-Erweiterung, generiert fehlende Blender-Assets, prüft Katalog-Hashes, kopiert Daten nach `Game/Generated` und führt den Godot-Import aus. Direktes Öffnen des Projekts vor diesem Schritt meldet fehlende native Bibliotheken/Assets.

```bash
./Tools/dev.sh build
./Tools/dev.sh editor
./Tools/dev.sh test
./Tools/dev.sh smoke
./Tools/dev.sh package
```

`package` lädt einmalig das offizielle Exportvorlagenarchiv (ca. 1,2 GiB), prüft dessen Hash und entpackt nur Linux x86_64. Es baut zusätzlich `template_release`, exportiert nach `artifacts/Brackwater-Linux`, legt Lizenztexte bei und spielt die vollständige Mission im **exportierten** Programm automatisiert durch. Editor und Release benutzen unterschiedliche GDExtension-Bibliotheken. Alle Dateien des Pakets gemeinsam aufbewahren:

```bash
./artifacts/Brackwater-Linux/Brackwater.x86_64
```

Das fertige Paket braucht keinen Editor, Blender oder Compiler. Benötigt werden eine grafische Linux-Sitzung und ein OpenGL-3.3-fähiger Treiber. Auf dieser VM läuft llvmpipe; bei hoher CPU-Last das Fenster verkleinern. Der Treiber meldet beim Fensterstart eine nicht unterstützte VSync-Einstellung. Das verhindert das Rendern nicht. Logs und Screenshots stehen in `artifacts/`.

Checkpoints werden in Godots `user://checkpoint.sav` geschrieben, standardmäßig `~/.local/share/godot/app_userdata/BRACKWATER/checkpoint.sav`. Ein Checkpoint ist ein Story-Spielstand und kein kompletter Welt-Snapshot.

## Kern und Diagnose

```bash
./Tools/dev.sh core-test
python3 Tools/verify_repo.py
python3 Tools/doctor.py
```

`core-test` braucht keine Grafik, Blender oder Engine. Der frühere Diagnoseclient ist optional über `./Tools/dev.sh dev-client` erreichbar und benötigt zusätzlich SDL2/SDL2_ttf/OpenGL-Entwicklungspakete. `Tools/unreal` und das Unreal-Projekt bleiben als ungetestetes Altmaterial erhalten; Unreal ist keine Voraussetzung mehr.

## CI

`.github/workflows/ci.yml` baut den Kern mit Sanitizern und die Godot-Integration einschließlich Blender-Generierung und Missionstest. Der Workflow wurde eingerichtet, aber noch nicht auf GitHub ausgeführt. Der Linux-Export wurde lokal getestet; er ist bisher kein separater CI-Job. Grafik-Smoke-Tests benötigen eine Display-Sitzung und sind vom Headless-Missionstest getrennt.
