# Abhängigkeiten und Herkunft

Eigener Code, Dialoge, Spieldaten und prozedurale Asset-Rezepte in diesem Repository sind Projektarbeit. Es wird keine pauschale Open-Source-Lizenz für die eigene IP vergeben. Keine Rockstar-/GTA-Inhalte, keine fremden Musikaufnahmen und keine kopierten Markenassets.

| Komponente | Verwendung / Lizenzherkunft |
|---|---|
| Unreal Engine | Primäre Zielengine; separat zu installierende Epic-Software unter ihrer Unreal-Lizenz. Nicht im Repository enthalten. |
| Blender 4.0.2 | Externes Authoring-Werkzeug, GPL. Erzeugte eigene Modelle enthalten keinen Blender-Programmcode. |
| SDL2 2.30 / SDL2_ttf 2.22 | Dynamisch gelinkter Entwicklungsclient; zlib-Lizenz. |
| Mesa/OpenGL | Vom Betriebssystem bereitgestellte Grafikbibliotheken; jeweilige Paketlizenzen. |
| DejaVu Sans | Lokale Systemschrift im Entwicklungsclient; DejaVu-/Bitstream-Vera-Schriftlizenz. Nicht in diesem Repo kopiert. |
| NumPy / Pillow | Lokale Authoring-/QA-Werkzeuge; BSD bzw. HPND. Nicht als Spielcode gebündelt. |

Installierte Ubuntu-Pakete liefern ihre Lizenztexte unter `/usr/share/doc/<paket>/copyright`. Vor einem ausgelieferten Paket müssen die tatsächlich gebündelten Bibliotheken, Schriftdateien und Lizenztexte inventarisiert werden. Der aktuelle Git-Stand enthält deren Binärdateien nicht.
