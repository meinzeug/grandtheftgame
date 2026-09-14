# Stand, Roadmap und Backlog

**14.09.2026 — 0.2: spielbare Godot-Integration und eigenständiger Linux-Export.** Die Engine wurde auf Wunsch des Nutzers von Unreal auf Godot umgestellt. Der vollständige AAA-Vertical-Slice ist weiterhin das Ausbauziel.

| Bereich | Nachgewiesener Stand |
|---|---|
| Eigene IP, Welt und Auftrag | Morrow Quay und „Toter Kanal“ implementiert |
| C++-Simulation | 512 Prüfungen; GCC und Sanitizer erfolgreich |
| Godot 4.7.2 | Heruntergeladen, native Erweiterung gebaut, Szene importiert und gestartet |
| Mission in Godot | Mit Bevölkerung, Verkehr und Zeugen ausschließlich per Bewegung/Interaktion abgeschlossen; 100 Gesundheit, 770 OM inklusive Belohnung |
| Linux-Release | Exportiert; kompletter Missionstest einschließlich sauberem Prozessende bestanden |
| Darstellung | Eigene Blender-Fahrzeuge/Kioske, bewegte Platzhalterfiguren, Schatten, Nebel, Wasser, deutsche UI und Minikarte |
| Weltladen | Neun Detailzellen, ferne Silhouetten; noch kein asynchrones Asset-Streaming |
| Blender-Pipeline | Fünf Originalmeshes und Hafenaudio; FBX-Roundtrip, UV/Bounds/UCX-Prüfung und CPU-Vorschaurender erfolgreich |
| Production-Art, Interiors, Radphysik | Offen |
| GitHub-CI | Angelegt; noch nicht remote ausgeführt |

## Nächster Meilenstein: überzeugende Fortbewegung

Priorität: Fahrzeugdarstellung um lenkende/drehende Räder, Motor-/Reifensound und klare Schadensreaktionen ergänzen; Bewegungsschnittstelle für echte Physikkontakte schaffen. Geriggte Mara mit Animationen und besseren Übergängen; Controller-Eingabe und skalierende UI. Abnahme: reproduzierbare Fahrt mit Beschleunigung, Bremsen, Kollision und sicherem Aussteigen im Linux-Paket.

## Danach: Qualität des Vertical Slice

Zwei ausgearbeitete Straßenzüge und begehbare Druckerei; Material-/Lichtgestaltung auf geeigneter GPU; Fahrspurgraph statt Ringverkehr; bessere Fußgängernavigation und Polizeisuchgebiete; Tagesabläufe und kleine Stadtaktivitäten. Mission auf 15–20 Minuten mit mindestens einer alternativen Fluchtroute und audiovisueller Inszenierung ausbauen. Wetter sichtbar umsetzen. Hintergrundladen von Szenenzellen unter Bewegung messen.

Abnahme: kompletter Auftrag ohne Softlock, plausible Zeugenreaktionen, verständliche Suchzustände, aufgezeichnete Framezeiten/Speicher/Ladehänger auf festgelegter Zielhardware. Keine Flächenerweiterung vor diesem Qualitätsnachweis.

## Kontrolliertes Wachstum

Zweiter Auftrag und angrenzender Bezirk; persistente Fraktionsreaktionen und Stadtaktivitäten; vollständiger Welt-Snapshot; Shops/Progression; Asset-Budgets und Build-Automatisierung. Physik, Darstellung und Simulationszustand getrennt halten, damit höhere Dichte nicht sämtliche Gameplay-Regeln ersetzt.

## Bekannte Grenzen

Noch ein sichtbarer Blockout: prozedurale Figuren ohne Rigging, flache Welt und Gebäudehüllen, kinematische Fahrzeuge ohne Federung, abrupte Ringverkehrskurven und nur Fußpolizei. Keine Interiors, Shops, Immobilien, vollständigen Tagesabläufe oder Multiplayer. Manche Props sind rein dekorativ. Flüchtende Einwohner können vor Gebäuden hängen bleiben. Wetter-/Tageszeitwerte existieren im Kern; Godot hat bisher einfache Sonnenbewegung und Hafenaudio, keine vollständige Wetter-/Nachtgestaltung. Der Gezeitenwert im HUD ist Kulisseninformation. CPU-Rendering begrenzt die VM; daraus wird kein GPU-Leistungsziel abgeleitet.
