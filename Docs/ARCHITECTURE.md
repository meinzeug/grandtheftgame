# Architektur und technische Entscheidungen

**Primäre Engine ist Godot 4.7.2.** Der Nutzer hat den Wechsel weg von Unreal ausdrücklich gewünscht. Godot lässt sich ohne Konto aus offiziellen Releases beziehen, unterstützt native C++-Erweiterungen und läuft mit dem OpenGL-Treiber dieser VM. Blender bleibt das Authoring-Werkzeug. Es wird keine eigene Renderingengine entwickelt.

## Laufzeit

`Source/BrackwaterSim` enthält engineunabhängige C++20-Regeln. `Source/GodotBridge` bindet sie als `BrackwaterSimulation` über GDExtension ein. Ein `RefCounted`-Objekt besitzt die Simulation; Godot erhält Zustandskopien und gepackte Arrays. `Game/Scripts/main.gd` verbindet Eingabe, Darstellung, Kamera, UI und Audio. Missions-/KI-Regeln werden nicht ein zweites Mal in GDScript geschrieben.

`world.gd` baut Stadtgeometrie aus gemeinsamen Daten, fasst Gebäude/Dekoration mit MultiMesh zusammen und hält neun Detailzellen um die Spielfigur. Die grobe Stadtgeometrie bleibt resident. Das ist derzeit synchrones Detail-Culling, **kein asynchrones Streaming großer Assetpakete**. Einwohnerzustände bleiben beim Ausblenden erhalten; 144 IDs werden weiter simuliert, die Darstellung erfolgt im Nahbereich.

Die bestehenden Unreal-Dateien (`Brackwater.uproject`, `Config`, `Source/Brackwater`, Build.cs/Targets, `Tools/unreal`) sind nicht gebautes Altmaterial. `Tools/DevClient` bleibt als SDL-Diagnoseadapter nutzbar. Beide sind unabhängig vom Godot-Build und bestimmen dessen Architektur nicht.

| Bereich | Aktueller Vertrag |
|---|---|
| Koordinaten | Kern: Meter, XY-Ebene, Radiant. Godot: `(x, 0, -y)`, Y nach oben; Yaw um Y. Blender-Fahrzeugfront +X, Ursprung am Boden. |
| Zeit | 60 Hz feste Kernschritte; maximal 250 ms Aufholzeit. Einmalige Eingaben bleiben bis zum nächsten Schritt erhalten. Godot-Physik ruft den Kern auf; Rendering verändert keine Regeln. |
| Bevölkerung | 144 persistente IDs; nahe 30 Hz, fern 5 Hz; vier Geschwindigkeits-/Pausen-/Meldungsvarianten. Keine vollständigen Tagesabläufe. |
| Zeugen | Sichtprüfung, 45 m Wahrnehmungsradius, 2,5 s Meldung, 90 s Erinnerung. Gemeldet wird der beobachtete Tatort; Zellwechsel löschen ihn nicht. |
| Polizei | Sicht und Zeugenaussagen; Suche am letzten bekannten Ort; A*-Umgehung; Abbau nach 8 s ohne Sichtkontakt. Drei Fußstreifen. |
| Verkehr | 24 Fahrzeuge auf zweispurigem Ring, Signalphasen und Abstandhalten; ein Leihwagen. Kein allgemeiner Fahrspurgraph. |
| Bewegung/Kampf | Kinematik mit Kollisions-Substeps, sicheres Aussteigen, Ausdauer; Munition, Sichtlinientreffer, Nahkampf. Noch keine Rad-/Federungsphysik oder ballistische Simulation. |
| Speichern | Versionierter Story-Checkpoint, vor Mutation validiert und atomar ersetzt. Nur zu Fuß ohne Suche/Meldung. Bevölkerung und Verkehr werden neu initialisiert; kein vollständiger Welt-Snapshot. |
| Rendering | Godot Compatibility/OpenGL, Schatten, Nebel, Wasser-Shader, MultiMesh. Auf dieser VM Software-Rendering; keine Aussage über AAA-Zielhardware. |

## Festgelegte Entscheidungen

1. **Versionierte Toolchain:** Godot 4.7.2, offizielle godot-cpp-4.5-Bindings an festem Commit. Ältere GDExtension-Bindings werden von neueren Engineversionen unterstützt. Engine und Vorlagen werden anhand festgelegter SHA-256-Werte geprüft; Änderungen verlangen erneute Editor- und Pakettests. [Godot GDExtension-Kompatibilität](https://docs.godotengine.org/en/stable/tutorials/scripting/cpp/about_godot_cpp.html).
2. **Debug und Release getrennt:** `template_debug` für Editor/Tests, `template_release` für Export. Beide erzeugen eigene Bibliotheken und Build-Verzeichnisse. `CMAKE_BUILD_TYPE=Release` allein schaltet godot-cpp nicht auf Release-ABI um. Ein erfolgreicher Missionsmarker zählt nur zusammen mit Exit-Code 0; so wird auch ein Fehler beim Beenden erkannt.
3. **Gemeinsame Weltquelle:** `Data/district.json` erzeugt `world.generated.json` und den C++-Header. CI prüft Übereinstimmung. Binäre Assets und Import-Caches werden lokal erzeugt; handbearbeitete Assets gehören außerhalb der Generatorordner.
4. **Qualität vor Kartenfläche:** Erst Fahrzeug, Animation, Stadtleben und ein Interior verbessern. Vor tausenden Agenten: Nachbarschaftsindex, profilerbasierte Budgets und gebündelte Darstellung. Heutige Nachbarschaftssuchen sind teilweise linear/quadratisch.

## Nächste Übergänge

Bewegung hinter einer klaren Schnittstelle von Missions-/Fahndungsregeln entkoppeln; Godot-Körper und Fahrzeugkontakte sollen Positionen/Ereignisse an den Kern liefern. Nicht gleichzeitig Physik und jetzige Kinematik auf dieselben Objekte schreiben lassen. Anschließend Fahrspurgraph, Navigation, AnimationTree/Skeleton3D und Hintergrundladen über ResourceLoader erproben. Für eine geeignete GPU Forward+-Rendering separat messen. Kein Hardwareversprechen aus Engine-Featurelisten ableiten. Multiplayer, vertikale Navigation und komplette Weltpersistenz sind offen.
