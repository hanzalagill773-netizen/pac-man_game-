# 🟡 Pac-Man

A classic Pac-Man game written in **C++** using the **raylib** library.

**PF Mini Term Project, Fall 2026** | CS 1002 | FAST-NUCES Lahore | Section BDS-1B | Team 4

## 👥 Team

| Name | Roll No. |
|------|----------|
| M. Rehan Ali | 26L-2561 |
| M. Hanzla Shahid | 26L-2566 |
| Eman | 26L-2563 |

---

## ✨ Features

### 1. Menus and Screens
- Main menu: New Game, Continue Saved Game, Difficulty, Instructions, Exit
- Instructions screen (controls, scoring and ghost behaviour)
- **READY!** countdown before every level and every new life
- **LEVEL COMPLETE!** screen with a flashing maze
- **GAME OVER** screen showing final score, high score and the top 5 table
- Animated menu: Pac-Man being chased by the four ghosts

### 2. Maze and Objects
- Classic 28 × 31 maze with blue walls on a black background
- 240 dots worth 10 points each
- 4 blinking power pellets worth 50 points each
- Ghost house with a door that only ghosts can pass
- Side tunnels: leave one edge of the maze and appear on the other

### 3. Pac-Man (the Player)
- Smooth tile-to-tile movement with an animated opening and closing mouth
- Arrow keys or WASD; the next turn is remembered until it is possible
- Instant U-turn at any time
- Death animation in which Pac-Man shrinks away

### 4. The Four Ghosts

| Ghost | Behaviour |
|-------|-----------|
| 🔴 **Blinky** (red) | Direct chase: heads straight for Pac-Man |
| 🩷 **Pinky** (pink) | Ambush: aims at a point several tiles ahead of Pac-Man |
| 🔵 **Inky** (cyan) | Unpredictable: uses Blinky's position to pick its target |
| 🟠 **Clyde** (orange) | Chases from far away, but runs to his corner when too close |

- Scatter and chase modes switch on a timer
- Ghosts leave the ghost house one after another
- **Frightened mode:** after a power pellet the ghosts turn blue, move randomly and flash near the end
- An eaten ghost becomes a pair of eyes and finds its way home using **breadth-first search (BFS)**

### 5. Scoring

| Event | Points |
|-------|--------|
| Dot | 10 |
| Power pellet | 50 |
| Frightened ghosts | 200, 400, 800, 1600 (doubles for each ghost in the same power-up) |
| Fruit | 100 to 1000, depending on the level |
| Extra life | Awarded the first time the score reaches 10,000 |

- Score pop-ups appear where a ghost or fruit is eaten
- Live high-score display at the top of the screen

### 6. Bonus Fruit
- Appears after 70 dots and again after 170 dots, for 10 seconds in the middle of the maze
- Five kinds, chosen by level: 🍒 cherry (100), 🍓 strawberry (300), 🍊 orange (500), 🍎 apple (700), 🍈 melon (1000)

### 7. Lives, Levels and Difficulty

| Mode | Lives | Effect |
|------|-------|--------|
| Easy | 4 | Slower ghosts, longer frightened time |
| Medium | 3 | Normal speed |
| Hard | 2 | Faster ghosts, shorter frightened time |

- Life icons shown at the bottom; positions reset after Pac-Man is caught; game over at zero lives
- Multiple levels: ghosts get faster and the frightened time gets shorter, while score and lives carry over

### 8. Pause, Controls and Display
- Pause menu: Resume, Restart Level, Save Game, Main Menu
- The window can be resized or maximised; the game scales to fit

### 9. Save Game and High Scores (File Handling)
- **Save Game** stores level, score, lives, difficulty and which dots are already eaten
- **Continue Saved Game** validates the file; a missing or damaged save shows a message instead of crashing
- Top 5 high scores are saved with 3-letter initials and survive closing the game
- A finished game cannot be continued (the save is deleted on game over)

### 10. Sound Effects
Separate sounds for eating a dot, eating a ghost, losing a life, completing a level, collecting fruit and gaining an extra life. If the sound files are missing, the game still runs silently.

---

## 🎮 Controls

| Key | Action |
|-----|--------|
| Arrow keys / WASD | Move Pac-Man; also move through menus |
| P or Esc | Pause and resume |
| Enter / Space | Select a menu item, skip the READY! countdown |
| + / − | Game speed from 0.75× to 1.5× |
| F11 | Toggle full screen |

---

## 🧠 Programming Concepts Used
- Variables and data types, `if` / `else` conditions, `for` and `while` loops
- Functions, including pass by reference
- 1-D and 2-D arrays (the maze is a 2-D array), structs and arrays of structs
- File handling with `ifstream` / `ofstream`, and C-strings (character arrays)
- Libraries: `raylib`, `fstream`, `cmath`, `cstdlib`, `ctime`, `cstring`, `cstdio`
- **Not used** (per the project rules): `vector`, `string` class, dynamic memory, maps

---

## ⚙️ How to Run
1. Install [raylib](https://www.raylib.com/) (the Windows installer is the easiest option).
2. Open the project in Visual Studio and add the raylib include and library paths in **Project → Properties**.
3. Add `raylib.lib;winmm.lib;` to **Linker → Input → Additional Dependencies**.
4. Keep the `assets` folder (sounds and images) next to the executable.
5. Build and run (**Ctrl + F5**).

---

## ⚠️ Known Limitations
- Pac-Man and ghost positions and the fruit state are not stored in a saved game
- Player names are limited to 3 characters (arcade style)
