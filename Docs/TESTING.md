# Testing

## Tatsächlich ausgeführt, 14.09.2026

- C++20-Kern: GCC-Build mit `-Wall -Wextra -Wpedantic -Werror`, 512 Prüfungen, deterministischer Weltabgleich und elf Python-Tests erfolgreich. Separater AddressSanitizer-/UndefinedBehaviorSanitizer-Lauf des Kerns zuvor ebenfalls erfolgreich.
- Godot: Debug- und Release-GDExtension mit offizieller Toolchain gebaut. Eigene FBX-, Audio-, Shader- und Szenenressourcen importiert; keine Scriptfehler im abschließenden Import.
- Godot-Missionstest: vollständiger Auftrag mit aktiver Bevölkerung, Verkehr, Zeugen und Polizei, nur über Bewegung und Interaktion. Resultat: Mission abgeschlossen, Gesundheit 100, Geld 770, mindestens eine Zeugenaussage, Exit-Code 0.
- Eigenständiges Linux-Release: exportiert und derselbe Missionstest im Paket bestanden, einschließlich sauberem Prozessende. Debug/Release-ABI-Mischung wurde durch diesen Test entdeckt und korrigiert.
- Grafik: Editor-Laufzeit und exportiertes Programm jeweils 90 Frames/90 Simulationsschritte über llvmpipe, neun Detailzellen, Screenshot gespeichert, Exit-Code 0. Das Exportbild entspricht dem geprüften Projektbild. Bekannter Treiberhinweis: VSync-Modus kann nicht gesetzt werden.
- Audio-Lebenszyklus: grafischer Titelstart mit geladenem Audio und Dummy-Ausgabegerät, kontrolliertes Ende ohne Ressourcenleckmeldung. Kein Hörtest; Headless-Mission und Smoke aktivieren kein Audio-Playback.
- Blender: fünf Originalmeshes exportiert und per FBX-Roundtrip auf Maße, UVs, Ursprung und UCX-Namen geprüft. Kestrel mit Cycles CPU gerendert und visuell geprüft.
- Repo-Metadaten und Python-Syntax validiert. CI eingerichtet; noch nicht remote ausgeführt. Unreal nicht gebaut und nicht mehr erforderlich.

## Aussage der Tests

Die C++-Suite prüft Spawnkollisionen, Wiederholbarkeit, 30/120-FPS-Unabhängigkeit, Eingabeerhalt, Wände, Fahrzeugbeschleunigung, sicheres Aussteigen, Tatortwissen/Meldeverzug, Erinnerung außerhalb aktiver Zellen, Fahndungsabbau, Sichtverfolgung, A*-Umgehung, Treffer/Deckung, Munition, Missionsabschluss ohne Teleportation, einmalige Belohnung, Checkpointvalidierung, Fehlschlag/Neustart und 120 s Bevölkerung/Verkehr.

Die Godot-Abnahme ruft dieselbe Eingabeschnittstelle wie das Spiel auf, ohne Positionen oder Missionszustand direkt zu setzen. Sie prüft dadurch auch native Bindings, Szene und Importressourcen. Sie ersetzt keinen manuellen Bedienungs-/Balancingtest. Die Grafikprüfung kontrolliert Start, Darstellung, Bewegung und Ende; nicht die komplette Mission mit menschlicher Eingabe.

`Tools/godot/run.py` wertet Exit-Code, Script-/Enginefehler und bei Abnahmetests einen expliziten Erfolgsmarker aus. Ein Marker vor einem Absturz gilt als Fehler. Läufe haben ein Zeitlimit. Python-Regressionen prüfen diesen Fall, Godot-Scriptfehler trotz Exit-Code 0 sowie Download-Prüfsummen und Offline-Cache. Logs stehen in `artifacts/`.

```bash
./Tools/dev.sh test
./Tools/dev.sh smoke
./Tools/dev.sh package
python3 Tools/verify_repo.py
# Kern ohne Engine/Renderer:
./Tools/dev.sh core-test
# Speicherdiagnose:
cmake -S . -B build-sanitize -DBW_BUILD_CLIENT=OFF -DBW_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-sanitize --parallel 6
ctest --test-dir build-sanitize --output-on-failure
```

## Noch zu prüfen/verbessern

Manueller Missionsdurchlauf mit Tastatur/Maus und Fahrzeug; tatsächliche Audioausgabe; lange Sitzungen und wiederholtes Speichern/Laden im Spiel; Kameraverhalten an engen Ecken; Controller; echte GPU-Framezeiten, Speicher und Zellwechsel-Hänger. Noch kein verifiziertes FPS-Ziel und kein fertiger Performancebudgetnachweis. Asynchrones Asset-Streaming, Rigging, Interiors und Radphysik sind nicht implementiert und können daher noch nicht abgenommen werden.
