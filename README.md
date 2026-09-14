# BRACKWATER

Eine eigene Open-World-Action-IP: Kurierin Mara Venn deckt in der Hafenstadt Veyra die absichtliche Abschaltung von Sturmflutpumpen auf. Erster Bezirk: **Morrow Quay**, Republik Ordan, 2038.

**Engine: Godot 4.7.2 + C++20, Content: Blender. Unreal wird nicht benötigt.** Godot, die nativen Bindings und Linux-Exportvorlagen sind lokal installiert. Der frühe 3D-System-Blockout ist spielbar; die vollständige Mission wurde auch im exportierten Linux-Spiel automatisiert abgeschlossen. Das ist die Grundlage des Vertical Slice, noch keine AAA-Demonstration.

```bash
cd ~/grandtheftgame
./Tools/dev.sh play
```

Im Startbildschirm **Enter** drücken. Der Startbefehl lädt beim ersten Aufruf die festgelegte offizielle Toolchain, kompiliert die C++-Erweiterung und importiert die eigenen Assets. Editor: `./Tools/dev.sh editor`. Ein bereits erzeugtes Paket startet ohne Editor und Build-Werkzeuge:

```bash
./artifacts/Brackwater-Linux/Brackwater.x86_64
```

WASD bewegt die Figur bzw. fährt/lenkt das Auto; Maus dreht die Kamera, Shift sprintet, E interagiert und steigt ein/aus, Leertaste bremst, linke Maustaste schießt, Q schlägt. Esc pausiert, R startet neu, M schaltet Ton um, F3 zeigt Diagnose, F5/F9 speichert/lädt einen Checkpoint, F10 beendet.

**„Toter Kanal“:** mit Nila am türkis markierten Kiosk sprechen → gelben Leihwagen nutzen oder zum Ostdepot laufen → Protokoll mit E aufnehmen → Sichtkontakt zur Polizei verlieren → Protokoll zu Ivos Druckerei im Nordwesten bringen. Am Ziel anhalten und aussteigen. Belohnung: 650 Ordan-Mark. Danach bleibt der Bezirk frei begehbar.

Enthalten: Third-Person-Kamera, Bewegung und Ausdauer, Fahrzeuge, 144 persistente Einwohner mit Pausen und Zeugenreaktionen, 24 Verkehrsfahrzeuge, drei Polizeistreifen, sichtbasierte Fahndung, einfacher Kampf, Mission, Geld, Checkpoints, Tageszeit, Hafensound und Minikarte. Godot zeigt importierte Blender-Fahrzeuge, animierte Platzhalterfiguren, Schatten, Nebel, Wasser und zellenweise ein-/ausgeblendete Stadtdekoration. Physik, Animationen und Verkehr sind frühe Näherungen; Wetterdarstellung und Interiors fehlen noch.

```bash
./Tools/dev.sh test       # C++-, Daten- und vollständiger Godot-Missionstest
./Tools/dev.sh smoke      # Grafiktest mit Screenshot
./Tools/dev.sh package    # Linux-Export einschließlich Missionstest im Paket
```

Die VM rendert derzeit per **llvmpipe auf der CPU**. Godots Compatibility-Renderer läuft hier ohne Vulkan; hochwertige Grafik und belastbare Leistungsziele brauchen später GPU-Messungen. Frühere Unreal-Integrationsdateien und der SDL-Diagnoseclient bleiben erhalten, gehören aber nicht zum primären Build.

[Vision und Welt](Docs/VISION.md) · [Architektur](Docs/ARCHITECTURE.md) · [Roadmap/Stand](Docs/STATUS.md) · [Assets](Docs/ASSETS.md) · [Build](Docs/BUILD.md) · [Tests](Docs/TESTING.md) · [Umgebung](Docs/ENVIRONMENT.md) · [Abhängigkeiten](THIRD_PARTY.md)
