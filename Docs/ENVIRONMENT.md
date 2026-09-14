# Entwicklungsumgebung — 14.09.2026

| Eigenschaft | Tatsächlich ermittelt |
|---|---|
| OS | Ubuntu 24.04.4 LTS, Linux 6.8.0-137, x86_64, KVM-VM |
| CPU | AMD Ryzen 5 3600 als Hostmodell; 11 bereitgestellte virtuelle CPUs |
| RAM | ca. 56 GiB; beim ersten Audit ca. 35 GiB verfügbar; 8 GiB Swap |
| Speicher | Root-Dateisystem ca. 98 GiB; zuerst ca. 39 GiB frei, nach Toolinstallation ca. 38 GiB |
| Grafik | Virtio GPU; OpenGL 4.5 über Mesa llvmpipe 25.2.8; `Accelerated: no` |
| Vulkan | `vulkaninfo`: kein Treiber, `ERROR_INCOMPATIBLE_DRIVER` |
| Display | X11, `:0` |
| Unreal | Kein Editor oder Engine-Quellbaum an den untersuchten Standardorten; `UE_ROOT` nicht gesetzt |
| Blender | 4.0.2 installiert, Python-Automatisierung ausgeführt |
| Compiler | GCC/G++ 13.3.0 vorhanden; System-Clang nicht installiert |
| Builds | CMake 3.28.3 vorhanden; Ninja 1.11.1 installiert |
| Weitere Tools | Git 2.43.0, Python 3.12.3, Node 22.23.1, npm, Chrome |

Installiert aus konfigurierten Ubuntu-Paketquellen: Blender, Ninja, SDL2-/SDL2_ttf-/OpenGL-Entwicklungsbibliotheken, Grafikdiagnose (`mesa-utils`, `vulkan-tools`), Xvfb sowie Python NumPy/Pillow. Insgesamt etwa 576 MB zusätzliche Paketdateien laut apt-Plan. Keine Engine heruntergeladen, keine fremden Game-Assets bezogen, kein Systemneustart durchgeführt. Vorhandene Kernel-Update-Hinweise stammen aus dem Systemzustand und wurden nicht durch einen Kernelwechsel beantwortet.

Administratorzugriff wurde nur für diese Pakete genutzt; das lokale Passwort wurde nicht ausgegeben, gespeichert oder in das Repository kopiert. Installationsskripte enthalten keine Zugangsdaten.

Neuer Bericht: `python3 Tools/doctor.py`, Ausgabe unter `artifacts/environment.json`. Dieser enthält ausschließlich gezielte Hardware-/Tool-Abfragen. Epics Download verlangt Anmeldung; aktuelle Hinweise stehen im [Linux Quickstart](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-quickstart-for-unreal-engine). Die GPU-Anforderungen sind in [Epics Linux-Anforderungen](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-requirements-for-unreal-engine) dokumentiert.
