# Architektur und technische Entscheidungen

## Laufzeit

`BrackwaterSim` ist ein C++20-Runtime-Modul ohne Renderer-Abhängigkeit. Derselbe Quelltext wird von CMake/GCC und später UnrealBuildTool kompiliert. `Simulation` hält Einwohner-IDs, Missionszustand, Fahrzeuge und Meldungen. Rendering- oder World-Partition-Akteure besitzen diese Zustände nicht. Ein-/Ausblenden löscht daher keine Erinnerung.

`Brackwater` enthält die Unreal-Adapter: GameMode, Pawn, Director und HUD. Eingabeaktionen nutzen Enhanced Input; der Pawn führt die gemeinsamen Regeln aus, der Director stellt dynamische Objekte dar. Der Python-Editoraufbau erzeugt statische Akteure in einer partitionierten Map. Diese Integration wurde bisher nur als Quelltext und Python-Syntax geprüft, nicht mit Unreal kompiliert.

`Tools/DevClient` ist ein begrenzter SDL/OpenGL-Adapter für diese VM. Keine zweite Produktionsengine. Seine Darstellung, Audioausgabe und Fensterverwaltung dürfen später entfallen; Missions-, Fahndungs-, Bevölkerungs- und Speicherregeln bleiben im gemeinsamen Modul. Die niedrigen Grafik-APIs dieses Testclients sind ausdrücklich keine Wahl für das endgültige Rendering.

## Verträge

| Bereich | M0-Vertrag |
|---|---|
| Koordinaten | Kern: Meter, XY-Ebene, Z nach oben, Winkel in Radiant. Unreal: `(x*100, -y*100, z*100)`, Yaw negiert. Blender-Assets: Meter, Fahrzeugfront +X, Ursprung am Boden. |
| Zeit | 60 Hz feste Schritte; maximal 250 ms Aufholzeit pro Frame. Einmalige Eingaben bleiben bis zum nächsten Simulationsschritt erhalten. |
| Bevölkerung | 144 feste IDs, 30 Hz nahe / 5 Hz fern; vier Geschwindigkeits-/Pausen-/Meldungsvarianten. Kein vollständiges Tagesablaufsystem. |
| Zeugen | Sichtprüfung, 45 m Wahrnehmungsradius, 2,5 s Meldezeit, 90 s Erinnerung. Gemeldet wird der beobachtete Tatort. Meldung und Erinnerung überleben Zellwechsel. |
| Polizei | Direkte Sicht und Meldungen; Suche am zuletzt bekannten Ort; A* für Hindernisse; Fahndungsabbau erst nach 8 s ohne Sichtkontakt. Drei Fußstreifen. |
| Verkehr | 24 Fahrzeuge auf einem zweispurigen Ring, Signalphasen und Abstandhalten. Kein stadtweites Fahrspurgraph-Netz. |
| Fortbewegung | Kinematischer Blockout mit Substeps gegen Tunneln; Ausdauer, Fahrzeugbeschleunigung/Bremse, einfache Kollisionsreaktionen. Keine Chaos-Simulation. |
| Kampf | Begrenzte Munition, Abklingzeit, Sichtlinien für Treffer, Nahkampf und Zeugenreaktion. Keine ballistische oder taktische Kampfsimulation. |
| Streaming | Entwicklungsclient: neun detaillierte 80-m-Zellen, Silhouetten außerhalb; Einwohner bleiben simuliert. Unreal: generierte World-Partition-Map und Streaming-Source im Pawn, Laufzeitprüfung offen. |
| Speichern | Versionierter Story-Checkpoint, temporäre Datei + atomarer Rename; vor Mutation validierter Load. Nur zu Fuß, ohne laufende Meldung/Suche. Bevölkerung und Verkehr werden beim Laden neu initialisiert. Kein vollständiger Welt-Snapshot. |

## Entscheidungen

1. **UE 5.7 als festes Integrationsziel.** Keine lokale Engine vorhanden. Versionsspezifische Includes und Build-Schritte sind prüfbar festgelegt; die Installation bringt Epics passende Linux-Toolchain mit. Andere Versionen verlangen eine ausdrückliche Migration und Testläufe.
2. **World Partition + Lumen als nächste Renderingbasis.** Renderer-Einstellungen und partitionierte Levelerzeugung sind angelegt. Nanite, PCG, Mass, StateTree, GAS und Chaos werden erst aktiviert, wenn ein konkreter, profilierten Nutzen und ein Engine-Test vorliegen. Keine Aktivierung bloß wegen moderner Produktnamen.
3. **Datengetriebene Authoring-Pipeline.** `Data/district.json` erzeugt identische Gebäude-/Markerdefinitionen für Kern und Editor. Kleine generierte Textdateien bleiben in Git und werden auf Veraltung geprüft. Binäre Exporte werden reproduzierbar erzeugt.
4. **Authoring bleibt getrennt von generierten Daten.** Nur `Assets/Generated` und `/Game/Generated` gehören den Generatoren. Der Unreal-Generator verweigert das Überschreiben einer vorhandenen Map. Künstlerische Überarbeitungen vor Regeneration in einen eigenen Content-Pfad verschieben.
5. **Erst vertikale Funktionen, dann Dichte.** NPC- und Verkehrs-Nachbarschaften sind bei dieser Zahl teilweise linear/quadratisch. Vor Erhöhung auf tausende Agenten: Spatial Hash, jobfähige Arrays, Mass-Repräsentation und Performance-Messungen. A* verwendet ein unveränderliches Belegungsraster; dynamische Hindernisse benötigen Invalidierung/Neuplanung.

## Nächste technische Übergänge

Die heutigen Bewegungsregeln werden hinter einer Motion-Schnittstelle durch Unreal Character Movement und Chaos-Fahrzeuge ersetzt. Missions- und Fahndungsregeln erhalten deren Positions-/Kontakt-Ereignisse. Chaos darf nicht gleichzeitig mit dem jetzigen kinematischen Positionsschreiber aktiv sein. Ebenso darf pro Welt nur ein Simulationsbesitzer laufen. Netzwerkreplikation, vertikale Navigation, Interiors, vollwertige Actor-Pools, Mass und replizierbare Ereignisprotokolle sind noch nicht implementiert.
