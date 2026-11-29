# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

CS-1002: Programming Fundamentals (AI & DS)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`) and configuration (`initial-state.txt`).
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Blueprint diagrams (`Project_Diagram.jpg`) and documentation.

## Build Instructions (g++ C++17)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```
## Project Overview:
The Last Train is a console-based simulation game developed in C++ as part of the Programming Fundamentals course. The game involves exploring a multi-floor building, collecting items, solving puzzles, rescuing a passenger, securing a cat and eventually boarding the last train.
The player must complete the required objectives before running out of energy or time.

## How the game works:
When the program starts, it reads the building map and initial player state from the input files.
The player starts with 100 energy, 50 time units and a score of 0. The player can move between rooms and floors, inspect surroundings, collect items, use objects and complete different objectives.
The simulation updates the player's position, energy, time, inventory and score according to the actions performed.
The player must:
Collect the master key.
Find the three clue digits.
Unlock the cabinet and obtain the train key.
Rescue the passenger.
Secure the cat.
Install the fuse to restore power.
Obtain the lift pass.
Prepare and board the last train.
The maximum achievable score is 520 points.
The simulation ends when the player successfully completes the mission or runs out of the required resources.

## Programming Concepts Used
Functions and modular programming
One-dimensional and multidimensional arrays
Pointers and references
Structures
Conditional statements and loops
File handling
Input validation

## Running instructions
Once the simulation starts:
Start a new game.
Follow the available console commands.
Explore rooms and collect the required items.
Complete the objectives while managing energy and time.
Save the game when required.
Complete the simulation and check the output files in the out directory.

## Commands:
Commands are case-sensitive.
| Command | What it does |
| `Move 4 1` | Attempts to move to Floor 4, Room 1. The destination must be directly connected. |
| `Inspect` | Shows the items in the current room and discovers any clue there. |
| `Collect %` | Picks up the medical kit if it is in the room. Other items use their own symbols. |
| `Use %` | Uses the medical kit to rescue the passenger in F4-R1. |
| `Unlock 427` | Opens the cabinet in F5-R1 after all three clues have been found. |
| `Map` | Displays the building and marks the player's location with `[ P ]`. |
| `Objectives` | Shows which objectives have been completed. |
| `Save` | Writes the current game state to `out/savegame.txt`. |
| `Load` | Restores the game from `out/savegame.txt`. |
| `Quit` | Exits the game. Use `Save` first to keep your progress. |

## Directory structure
Directory Structure

The_Last_Train/
├── include/
├── src/
│   └── core/
├── data/
│   ├── building.txt
│   └── initial-state.txt
├── out/
│   ├── savegame.txt
│   └── game_summary.txt
├── docs/
│   ├── Project_Diagram.jpg
│   ├── Flowchart.png
│   └── ConsoleUI.png
└── README.md