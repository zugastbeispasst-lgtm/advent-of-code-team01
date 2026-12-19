# Tag 10 – Visualisierung

Die Streamlit-App zeigt die Lösung der beiden Tag-10-Aufgaben interaktiv:

- **Teil 1:** BFS-Distanzen zu den Sheltern, Kostenmatrix und Schritte der optimalen Zuordnung mit dem Hungarian-Algorithmus.
- **Teil 2:** A*-Suchverlauf mit `g`, `h` und `f`, geprüften Nachfolgern und einem Schritt-für-Schritt-Plan für die gemeinsame Bewegung.

## Starten

Wenn das Terminal im übergeordneten Ordner `Praktikum ` geöffnet ist, zuerst in das Repository wechseln:

```bash
cd advent-of-code-team01&&pixi run visualize
```

Alternativ kann `pixi run visualize` direkt im Ordner `advent-of-code-team01` ausgeführt werden. Pixi findet die `pixi.toml` nicht, wenn der Befehl im übergeordneten `Praktikum `-Ordner gestartet wird.

In der Seitenleiste kann die Karte angepasst werden. Zulässige Zeichen sind `#` für Wände, `.` für Wege, `@` für Roboter und `S` für Shelter. Der Außenrand muss vollständig aus Wänden bestehen. Wie in der C++-Lösung werden höchstens 16 Roboter und 16 Shelter unterstützt. Die Visualisierung nimmt jeweils eine Region; bei mehreren durch Leerzeilen getrennten Regionen bitte jede Region einzeln einsetzen.

Die A*-Suche ist auf die in der Seitenleiste gewählte Zahl expandierter Zustände begrenzt, damit größere Karten die interaktive App nicht unbegrenzt blockieren.

## Tests

```bash
cd advent-of-code-team01&&pixi run test
```
