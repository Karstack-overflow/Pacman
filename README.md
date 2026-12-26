# Pacman

Ein Pacman-Spiel in C++ mit Qt 6: drei Labyrinthe, vier Geister mit eigenem Charakter, Früchte, Teleporter und Highscore.

## Spielen unter Windows (ARM64 und x64)

- [Pacman-ARM64.exe](https://github.com/Karstack-overflow/Pacman/releases/latest/download/Pacman-ARM64.exe)
  für ARM-Geräte (Snapdragon, Surface Pro X, Windows in einer VM auf Apple-Rechnern)
- [Pacman-x64.exe](https://github.com/Karstack-overflow/Pacman/releases/latest/download/Pacman-x64.exe)
  für Intel und AMD

Herunterladen und starten, installieren muss man nichts. Die Dateien sind nicht signiert, deshalb warnt Windows beim
ersten Start: *Weitere Informationen* → *Trotzdem ausführen*.

## Steuerung

| Taste | Wirkung |
| --- | --- |
| Pfeiltasten, WASD oder Wischen | Pacman lenken (die Richtung wird bis zur nächsten Abzweigung gemerkt) |
| P, Leertaste oder Esc | Pause |
| M | Ton an/aus |
| F11 | Vollbild |

## Punkte

| | |
| --- | --- |
| Punkt | 10 |
| Geisterpunkt | 50 |
| Geister nacheinander | 200, 400, 800, 1600 |
| Frucht | 100 × Level |
| Extra-Leben | bei 10.000 |

Der Highscore liegt in `%APPDATA%\Pacman\Highscore.txt`.

## Eigene Level

Level sind Textdateien in `Pacman/level`, benannt `Level1.txt`, `Level2.txt` und so weiter. Die Größe ist beliebig.
Beim Start wird jede Karte geprüft und ein Fehler gemeldet.

| Zahl | Feld |
| --- | --- |
| 1 | Gehweg mit Punkt |
| 2 | Gehweg ohne Punkt |
| 3 | Hier erscheint die Frucht |
| 4 | Geisterpunkt |
| 5 | Wand |
| 6 | Teleporter (nur am Rand, führt zur gegenüberliegenden Seite) |
| 7 | Start von Pacman |
| 8 | Start eines Geistes |

## Selbst bauen

Benötigt werden CMake ab 3.21, ein C++20-Compiler und Qt ab 6.4. Visual Studio und Qt Creator öffnen den Ordner direkt.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Ton gibt es nur unter Windows.

Bei jedem Push baut und testet [GitHub Actions](https://github.com/Karstack-overflow/Pacman/actions/workflows/windows.yml)
die EXE-Dateien. Ein Tag wie `v1.0.1` veröffentlicht sie als neues Release.

## Aufbau

| | |
| --- | --- |
| `Spielfeld` | Labyrinth aus der Textdatei |
| `Figur`, `Pacman`, `Geist` | Bewegung von Feld zu Feld und Verhalten der Geister |
| `Spiel` | Spielregeln, ohne Oberfläche |
| `Highscore`, `Ton` | Bestenliste, berechnete Töne |
| `Game`, `Button`, `Darstellung` | Fenster, Menü und Zeichnen |

Die fertigen EXE-Dateien enthalten [Qt](https://www.qt.io) unter der LGPL v3 und weitere freie Bibliotheken. Die
Lizenztexte liegen jedem Release als `Lizenzen.zip` bei.
