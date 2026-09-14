# Asset-Pipeline

Quelle ist `Tools/blender/generate_assets.py`, getestet mit Blender 4.0.2. Installation auf Ubuntu:

```bash
sudo apt-get install --no-install-recommends blender python3-numpy
./Tools/dev.sh assets
```

Fünf eigene Modelle: `SM_Kestrel` (Sable-Kombi), `SM_Kiosk`, `SM_Facade`, `SM_Bollard`, `SM_Crate`. Bevels, Materialslots, UVs, Bodenursprung, Metermaße und ein expliziter konvexer `UCX_<Mesh>_00`-Kollisionskörper werden automatisch erzeugt. Das Dreiecksbudget beträgt höchstens 12.000 pro Asset. Texturen sind noch nicht ausgearbeitet. Kollisionskörper sind zunächst bewusst grobe Hüllen.

Ausgabe: `Assets/Generated/*.fbx`, `.blend`, `catalog.json` und `A_Harbor.wav`. Der Katalog enthält Maße, Dreieckszahl, Herkunft und SHA-256-Prüfsummen. Die Geometrie ist reproduzierbar; FBX-Zeitstempel können Byte-Hashes bei erneutem Export verändern. Der Katalog wird dabei aktualisiert. Generierte Dateien bleiben lokal; künstlerisch bearbeitete Varianten in einen anderen Ordner verschieben, bevor der Generator erneut läuft.

`verify_assets.py` importiert alle FBX-Dateien erneut in Blender und prüft Ursprung, UVs, Maße und Kollisionsnamen. Damit ist noch **nicht** der Unreal-Import validiert. `preview.py` rendert den Kestrel mit Cycles CPU nach `artifacts/kestrel.png`.

Der Unreal-Importer prüft Export-Hashes, importiert FBX und WAV, erzeugt Materialien und baut `Data/world.generated.json` in `/Game/Generated/Maps/MorrowQuay` auf. Maßstabskonvertierung: 1 m entspricht 100 Unreal Units. Fahrzeugausrichtung und Kollision bleiben verpflichtende Prüfungen im ersten Unreal-Editorlauf.

GLB-Export gehört nicht zur aktuellen Pipeline: Ubuntus Blender-glTF-Addon meldete fehlende optionale Draco-Bibliotheken; FBX ist für diesen Unreal-Weg ausreichend. Keine fremden Assets wurden heruntergeladen. Nanite-Konfiguration, LOD-Gruppen, HLODs, Texturatlanten, Rigging, Animationsretargeting und Production-Materialien folgen nach dem ersten Engine-Abnahmelauf.
