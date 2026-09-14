# Asset-Pipeline

Quelle ist `Tools/blender/generate_assets.py`, getestet mit Blender 4.0.2:

```bash
./Tools/dev.sh assets
./Tools/dev.sh build
```

Fünf eigene Modelle: `SM_Kestrel` (Sable-Kombi), `SM_Kiosk`, `SM_Facade`, `SM_Bollard`, `SM_Crate`. Bevels, Materialslots, UVs, Bodenursprung, Metermaße und ein konvexer `UCX_<Mesh>_00`-Körper werden erzeugt. Budget höchstens 12.000 Dreiecke pro Asset; aktuelle Modelle liegen deutlich darunter. Fahrzeugfront +X. Noch keine ausgearbeiteten Texturen, Rigging oder Radaufhängung.

Ausgabe: `Assets/Generated/*.fbx`, `.blend`, `catalog.json`, `A_Harbor.wav`. Der Katalog enthält Maße, Dreiecke, Herkunft und SHA-256. Geometrie ist reproduzierbar; FBX-Zeitstempel können Byte-Hashes verändern. Nach Regeneration wird der Katalog aktualisiert. Bearbeitete Originale außerhalb der Generatorverzeichnisse aufbewahren.

`verify_assets.py` importiert alle FBX-Dateien erneut in Blender und prüft Ursprung, UVs, Maße und Kollisionsnamen. `preview.py` rendert den Kestrel mit Cycles CPU nach `artifacts/kestrel.png`. Godots Build prüft Export-Hashes, kopiert FBX/WAV nach `Game/Generated` und importiert sie mit dem eingebauten FBX-Importer. Kestrel und Kiosk wurden im gerenderten Godot-Spiel geprüft. Die fünf Meshes werden importiert, aber noch nicht alle im Level verwendet.

Die UCX-Hüllen werden in Godot ausgeblendet; sie werden derzeit nicht automatisch in Godot-Physikkörper umgewandelt. Kollision bleibt Aufgabe des gemeinsamen C++-Kerns. Damit wird kein falscher Physiktest aus dem erfolgreichen Meshimport abgeleitet. Stadthüllen und Dekoration entstehen aus `Data/world.generated.json` über MultiMesh.

Blender ist nur beim Erzeugen der Assets nötig; das fertige Spiel lädt Godots importierte Ressourcen. Generierte Binärdateien, `.godot`-Cache und Exporte sind ignoriert. `.uid` und Importkonfigurationen eigener Quelldateien bleiben in Git.

GLB wird momentan nicht benötigt: Das Ubuntu-Blender-Addon meldete eine fehlende Draco-Bibliothek. FBX funktioniert mit dem eingebauten Godot-Importer. Nächste Schritte: Radknoten, eigener Charakter mit Rig, Materialpaletten/Atlanten, Interiors und gemessene LOD-Budgets. Der frühere Unreal-Importer ist nur erhaltenes Altmaterial.
