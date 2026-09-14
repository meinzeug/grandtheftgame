# Stand, Roadmap und Backlog

**14.09.2026 — M0: spielbarer System-Blockout vorhanden.** Ausgangspunkt war eine einzelne README. Es existiert noch kein gebautes oder spielgetestetes Unreal-Spiel und kein fertiger AAA-Vertical-Slice.

| Bereich | Stand |
|---|---|
| Eigene IP / Mission / Bezirk | Entworfen; erste Mission und Stadtgrundriss implementiert |
| C++-Simulation | Kompiliert und automatisiert geprüft |
| Lokaler 3D-Client | Startbar, Grafik-Smoke-Test und Screenshot geprüft |
| Unreal-Projekt / Adapter / Build-Weg | Implementierter Quelltext; Engine-Build offen |
| World Partition / Lumen | Editor-Generator und Konfiguration vorhanden; Engineprüfung offen |
| Blender-Pipeline | Fünf Originalassets und eigener Audioloop exportiert; FBX-Roundtrip erfolgreich; Kestrel-Render visuell geprüft |
| Gameplay | Ein spielbarer Auftrag, Bewegung, rudimentäre Fahrzeuge/Kampf/KI/Fahndung |
| Production-Art / Animation / Innenräume | Offen |
| Mass / PCG / GAS / Chaos / Radio | Geplant, nicht implementiert |
| GitHub-CI | Angelegt; remote nicht ausgeführt |

## Nächster Meilenstein: M1, Unreal-Abnahme

Höchste Priorität: Unreal 5.7 in einer geeigneten Entwicklungsumgebung verfügbar machen; Build, Bootstrap, PIE, Automation und Packaging durchführen. Extern erforderlich sind Enginezugang/Installation, geeignete Grafik und zusätzlicher Speicher. Diese Voraussetzungen wurden auf der aktuellen VM nicht hergestellt.

Danach: importierten Kestrel und Kiosk in der Szene prüfen, alle Transformachsen/Kollisionen korrigieren, Inseln der Detaildarstellung mit World Partition prüfen, reproduzierbare Unreal-Referenzbilder und Profiling-Captures ablegen. Abnahmekriterium ist ein separat gestartetes Unreal-Paket mit vollständiger Mission.

## M2: Qualität des Vertical Slice

Character Movement mit Kamerakollision und eigener geriggter Figur; Animationszustände/IK; Chaos-Fahrzeug und Audio; dichter ausgearbeitete Straßenzüge; begehbare Druckerei; StateTree/Behavior-basierte Nah-KI, NavMesh und bessere Polizeisuchgebiete; Fahrspurgraph mit Kurven/Signalen/Engpässen. UI als UMG/CommonUI-Bildschirme, deutsche Texte mit richtiger Lokalisierung, Soundmischung und Controllerbedienung. Erst bei begründetem Nutzen Mass/PCG ergänzen.

Abnahme: 15–20 Minuten Mission mit Inszenierung, ohne Softlocks; mindestens eine alternative Fluchtroute; nachvollziehbare Zeugen-/Suchreaktion; gemessene Framezeiten und Streaminghänger auf festgelegter Zielhardware. Zielbudget wird nach erster Unreal-Messung beschlossen.

## M3: kontrolliertes Wachstum

Weitere Mission und ein anschließender Bezirk; persistente Fraktionsreaktionen, Tagesabläufe und lokale Ereignisse; vollständiger Welt-Snapshot statt Story-Checkpoint; Shops und kleine Progression; HLOD-/Asset-Budgets und Buildfarm. Keine Flächenerweiterung vor erfülltem M2.

## Bekannte M0-Grenzen

Kantige prozedurale Figuren ohne Rigging; nur flache Welt und einfache Gebäudehüllen; kinematische Fahrzeughüllen statt Rad-/Federungsphysik; ringförmiger Verkehr mit abrupten Kurven; Fußstreifen statt Polizeiautos; begrenzte Nahkampf-/Trefferreaktionen; keine Freizeitaktivitäten, Shops oder Gebäudeeigentümer; kein Multiplayer. Dekorative Props sind im Kern teilweise ohne Kollision. Einwohner können bei Flucht gegen Gebäude geraten; es gibt noch keine vollständige Navigationsrückkehr zum Tagesablauf. Tag/Nacht ist ein Zeitmodell mit einfacher Präsentation, kein vollständiges Umweltmodell.

Fortsetzung autonom in dieser Reihenfolge. Dokumentation bei tatsächlich erreichten Meilensteinen aktualisieren; Pläne niemals als getestete Funktionen ausgeben.
