# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

**Team:** Annas Mehmood Malik (i26-0052) and Muhammad Ahmed (i26-0029)

CS-1002: Programming Fundamentals (AI & DS)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`), configuration (`initial-state.txt`) and input test files.
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Blueprint diagrams (`Project_Diagram.jpg`), `Flowchart.png` and `ConsoleUI.png`.

## Build Instructions (g++ C++17)
Run all commands from the project root folder.

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```

Type `help` in the game for a list of commands.
Commands need a space to work like move 1 2

## Scripted Victory Run
```bash
./last_train < data/winning_run.txt
```
This ends with MISSION COMPLETE and writes `out/savegame.txt` and `out/game_summary.txt`.

## Verify Deterministic Output
Use these commands in the Ubuntu terminal:

```bash
./last_train < data/winning_run.txt > /tmp/console1.txt
cp out/savegame.txt /tmp/save1.txt
cp out/game_summary.txt /tmp/summary1.txt

./last_train < data/winning_run.txt > /tmp/console2.txt

diff /tmp/console1.txt /tmp/console2.txt
diff /tmp/save1.txt out/savegame.txt
diff /tmp/summary1.txt out/game_summary.txt
```

`diff` prints nothing when the files are identical.