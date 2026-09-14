# Abhängigkeiten und Herkunft

Eigener Code, Dialoge, Daten und Asset-Rezepte sind Projektarbeit. Es wird keine pauschale Open-Source-Lizenz für die eigene IP vergeben. Keine Rockstar-/GTA-Inhalte, kopierten Markenassets oder fremden Musikaufnahmen.

| Komponente | Verwendung / Lizenzherkunft |
|---|---|
| Godot 4.7.2 | Primäre Engine, offizielles Release, MIT. Paket enthält `GODOT-LICENSE.txt` sowie `GODOT-THIRD-PARTY.json` mit Lizenztexten/Zuordnungen eingebundener Komponenten, aus der verwendeten Engine erzeugt. |
| godot-cpp 4.5 stable | Native C++-Bindings, MIT, festgelegter Commit. `GODOT-CPP-LICENSE.txt` wird aus diesem Checkout beigelegt. |
| Blender 4.0.2 | Externes Authoring-Werkzeug, GPL. Eigene erzeugte Modelle enthalten keinen Blender-Programmcode. |
| NumPy / Pillow | Externe Authoring-/QA-Werkzeuge, BSD bzw. HPND; nicht im Spiel gebündelt. |
| SDL2 2.30 / SDL2_ttf 2.22 | Optionaler Diagnoseclient, zlib; nicht im Godot-Spiel gebündelt. |
| DejaVu Sans | Systemschrift nur im SDL-Diagnoseclient, DejaVu-/Bitstream-Vera-Lizenz. Godots Standardfont gehört zu den Engine-Lizenzhinweisen. |
| Mesa/OpenGL | Grafiktreiber des Betriebssystems, jeweilige Paketlizenzen; nicht mit dem Spiel ausgeliefert. |
| Unreal Engine | Nicht mehr erforderlich; nur eigener früherer Adaptercode erhalten. Keine Unreal-Engine-Binärdateien oder Epic-Assets im Projekt. |

Toolchain-Versionen, Herkunft und Download-Prüfsummen: `Tools/godot/toolchain.json`. Ubuntu-Paketlizenzen: `/usr/share/doc/<paket>/copyright`. Generierte Assetherkunft: `Assets/Generated/catalog.json`. Alle Lizenzdateien des Linux-Pakets bei Weitergabe beibehalten.

Quellen: [Godot-Lizenz](https://godotengine.org/license/), [offizielle Bindings](https://github.com/godotengine/godot-cpp/tree/godot-4.5-stable).
