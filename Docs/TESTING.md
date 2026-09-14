# Testing

## Tatsächlich ausgeführt, 14.09.2026

- GCC-Debug-Build mit `-Wall -Wextra -Wpedantic -Werror`: erfolgreich.
- CTest: 512 C++-Prüfungen, deterministischer Weltabgleich und sieben Python-Pipeline-/Voraussetzungstests erfolgreich.
- Separater Build mit AddressSanitizer und UndefinedBehaviorSanitizer: erfolgreich, keine gemeldeten Fehler.
- 3D-Client: abschließend 180 Frames über llvmpipe gerendert, 180 Simulationsschritte, sauberes Ende; Screenshot visuell geprüft.
- Blender-Export und FBX-Roundtrip: fünf Originalmeshes mit geprüften Maßen, UVs, Ursprüngen und Kollisionskörpern; eigener synthetischer Harbor-Loop erzeugt. Kestrel mit Cycles CPU gerendert und visuell geprüft.
- Unreal-Build-Launcher: fehlendes `UE_ROOT` wird mit Exit-Code 1 und konkreter Anleitung erkannt. **Kein Unreal-Build ausgeführt.**

Die C++-Suite prüft Spawnkollisionen, Wiederholbarkeit, 30/120-FPS-Unabhängigkeit, Eingabeerhalt zwischen Schritten, Wände, Fahrzeugbeschleunigung, sicheres Aussteigen, Beobachtung/Meldeverzug, Tatortwissen, Erinnerung außerhalb aktiver Zellen, Fahndungsabbau, Sichtverfolgung, A*-Umgehung, Treffer/Deckung, Munition, Missionsabschluss ohne Teleportation, einmalige Belohnung, Checkpointvalidierung, Fehlschlag/Neustart und 120 s Bevölkerung/Verkehr.

Ein isolierter Missionstest deaktiviert Bevölkerung und Verkehr. Ein zusätzlicher Integrationstest durchläuft den Auftrag mit aktiver Bevölkerung, Verkehr, Zeugenaussagen und Polizei erfolgreich, ausschließlich durch Bewegung und Interaktionen. Beide ersetzen noch keinen manuellen Missionstest im Unreal-Spiel. Der Grafik-Smoke-Test prüft Start/Rendern/Bewegung/Ende, keine vollständige Missionsinszenierung.

```bash
./Tools/dev.sh test
./Tools/dev.sh smoke
cmake -S . -B build-sanitize -DBW_BUILD_CLIENT=OFF -DBW_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-sanitize --parallel 6
ctest --test-dir build-sanitize --output-on-failure
python3 Tools/verify_repo.py
```

## Offene Unreal-Abnahme

1. UE 5.7-Editorziel bauen, dann Generator ausführen und Importlogs prüfen.
2. `Brackwater.Core.FixedStep` und `Brackwater.Content.GeneratedMap` ausführen.
3. PIE: Startmap, Zentimetermaßstab, Kameraorientierung, Kollision, Ein-/Aussteigen und vollständige Mission prüfen.
4. World-Partition-Ladevorgänge beim Durchfahren beobachten; NPC-IDs dürfen sich nicht ändern. Framezeiten, Game Thread, Render Thread, GPU, Speicher und Ladehänger messen.
5. Linux Development cooken, packen und das gepackte Spiel separat starten. Lumen, Audio und importierte Assets prüfen.

Vorher gelten C++-Engineintegration, World-Partition-Laufzeit, Lumen, Importreferenzen und Packaging als unbestätigt. Kein Ziel-FPS behauptet: llvmpipe-Messungen sind kein GPU-Benchmark.
