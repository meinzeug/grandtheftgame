# Entwicklungsumgebung — 14.09.2026

| Eigenschaft | Tatsächlich ermittelt |
|---|---|
| OS | Ubuntu 24.04.4 LTS, Linux 6.8.0-137, x86_64, KVM-VM |
| CPU | AMD Ryzen 5 3600 als Hostmodell; 11 virtuelle CPUs |
| RAM | ca. 56 GiB; 8 GiB Swap |
| Speicher | Root ca. 98 GiB; nach Tools, Engine, Vorlagen und Builds ca. 37 GiB frei |
| Grafik | Virtio GPU; OpenGL 4.5 über Mesa llvmpipe 25.2.8; keine Hardwarebeschleunigung |
| Vulkan | Kein funktionierender Treiber, `ERROR_INCOMPATIBLE_DRIVER` |
| Display | X11, `:0` |
| Godot | 4.7.2 stable, offizieller Linux-Download, Prüfsumme validiert |
| Native Bindings | Offizielle godot-cpp 4.5 stable, Commit in Toolchain-Lock; Debug und Release gebaut |
| Exportvorlagen | Offizielle 4.7.2; nur Linux x86_64 entpackt; Release-Mission erfolgreich |
| Blender | 4.0.2; Python-Export und Roundtrip ausgeführt |
| Compiler | GCC/G++ 13.3.0; System-Clang nicht installiert und nicht benötigt |
| Builds | CMake 3.28.3, Ninja 1.11.1 |
| Weitere Tools | Git 2.43.0, Python 3.12.3, Node 22.23.1, npm, Chrome |
| Unreal | Nicht installiert; seit Enginewechsel nicht mehr erforderlich |

Aus Ubuntu-Paketquellen installiert: Blender, Ninja, SDL2-/SDL2_ttf-/OpenGL-Entwicklungsbibliotheken, Grafikdiagnose, Xvfb und NumPy/Pillow. Die Godot-Toolchain wurde ohne Administratorrechte nach `~/.local/share/brackwater/toolchains` geladen. Keine fremden Spielassets bezogen und kein Systemneustart durchgeführt.

Administratorzugriff wurde ausschließlich für notwendige Pakete verwendet. Zugangsdaten wurden weder ausgegeben noch ins Repository oder in Installationsskripte geschrieben. Der Diagnosebericht erfasst ausschließlich gezielte Hardware-/Tool-Abfragen:

```bash
python3 Tools/doctor.py
```

Godots Compatibility-Renderer ist wegen des vorhandenen OpenGL-Treibers gewählt. Das Fenster rendert auf der CPU; der VSync-Hinweis des virtuellen Treibers ist bekannt. Eine dedizierte GPU bleibt für höhere Grafikqualität und belastbare Leistungsziele sinnvoll, ist aber keine Voraussetzung für die hier geprüfte Entwicklung. [Offizieller Godot-Download](https://godotengine.org/download/).
