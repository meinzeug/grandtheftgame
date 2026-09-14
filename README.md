# BRACKWATER

Eine eigene Open-World-Action-IP: Kurierin Mara Venn deckt in der Hafenstadt Veyra die absichtliche Abschaltung von Sturmflutpumpen auf. Schauplatz des ersten Abschnitts ist **Morrow Quay**, Republik Ordan, 2038.

**Stand: M0, spielbarer System-Blockout.** Der lokale 3D-Entwicklungsclient kompiliert und läuft. Er demonstriert den gemeinsamen C++-Simulationskern; seine Grafik ist keine Vorschau auf Unreal-Rendering oder AAA-Qualität. Der vollständige Vertical Slice ist noch nicht fertig.

```bash
./Tools/dev.sh play
```

Alternativ direkt:

```bash
python3 Tools/world/generate.py --check
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j 6
ctest --test-dir build --output-on-failure
./build/brackwater_dev
```

Im Startbildschirm **Enter** drücken. WASD bewegt die Figur bzw. fährt/lenkt das Auto, Maus dreht die Kamera, Shift sprintet, E interagiert und steigt ein/aus, Leertaste bremst, linke Maustaste schießt, Q schlägt. Esc pausiert, R startet neu, M schaltet Ton um, F3 zeigt Diagnose, F5/F9 speichert/lädt einen Checkpoint, F10 beendet.

Mission **„Toter Kanal“**: mit Nila am türkis markierten Kiosk sprechen → gelben Leihwagen nutzen oder zum Ostdepot laufen → Protokoll mit E aufnehmen → Sichtkontakt zur Polizei verlieren → Protokoll zu Ivos Druckerei im Nordwesten bringen. Am Ziel erst anhalten und aussteigen. Belohnung: 650 Ordan-Mark. Danach bleibt der Stadtbereich frei begehbar.

Enthalten: Third-Person-Kamera, Bewegung und Ausdauer, einfache Fahrzeuge, 144 persistente Einwohner mit Pausen und Zeugenreaktionen, 24 Verkehrsfahrzeuge, drei Polizeistreifen, Fahndung mit Sichtprüfung, Trefferprüfung/Nahkampf, Gesundheit, Mission, Geld, Checkpoints, Tageszeit, Regen, synthetischer Hafensound und Minikarte. Fahrzeugphysik, Darstellung, Verkehrsnetz und Verhaltensweisen sind frühe Näherungen.

**Unreal Engine 5.7 ist die primäre Zielengine.** Das Repository enthält `Brackwater.uproject`, Runtime-Module, Enhanced-Input-Anbindung und einen automatisierten World-Partition-Levelaufbau. Unreal ist auf diesem Rechner nicht installiert. Unreal-C++-Build, Import, PIE, Cooking und Packaging sind daher **noch nicht verifiziert**. Hier sind nur Software-OpenGL und derzeit kein funktionierender Vulkan-Treiber verfügbar; der offizielle Engine-Download erfordert eine Epic-Anmeldung. Siehe [Build-Anleitung](Docs/BUILD.md).

Blender erzeugt ausschließlich eigene modulare Assets. Build-Verzeichnisse, exportierte Binärassets, Logs und lokale Speicherstände gehören nicht in Git. Bestehender Repository-Name: `grandtheftgame`.

Weitere Informationen: [Vision und Welt](Docs/VISION.md), [Architektur und Entscheidungen](Docs/ARCHITECTURE.md), [Roadmap und Entwicklungsstand](Docs/STATUS.md), [Asset-Pipeline](Docs/ASSETS.md), [Tests](Docs/TESTING.md), [Umgebung](Docs/ENVIRONMENT.md), [Abhängigkeiten](THIRD_PARTY.md).
