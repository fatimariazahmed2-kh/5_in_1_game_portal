# 🎮 Modern 5-in-1 Game Portal

A desktop game portal built with **C/C++ and Raylib**, designed as a
single application that brings multiple mini-games together through a
unified graphical interface.

The project focuses on learning and applying **game programming,
graphical rendering, input handling, application state management, and
modular game design** in a Raylib-based environment.

## 🛠️ Technologies

-   **C / C++**
-   **Raylib**
-   **MinGW / GCC**
-   **VS Code**
-   **CMake** (if configured in the project)
-   **Box2D** (for physics-based game components, where used)

## ✨ Highlights

-   🎮 Multiple mini-games in one application
-   🖥️ Graphical interface powered by Raylib
-   🧭 Central game-selection portal
-   ⌨️ Keyboard and mouse input handling
-   🎨 Custom game rendering
-   ⚙️ Modular game/application architecture
-   🧩 Physics support for components that require it
-   🔄 Menu and gameplay state management
-   💻 Designed for Windows desktop development

## 🎯 Project Concept

Instead of creating every game as a separate executable, the project
provides a **single game portal** where the user can select and launch
different games from a central menu.

Conceptually:

``` text
                    ┌─────────────────────┐
                    │   GAME PORTAL MENU   │
                    └──────────┬──────────┘
                               │
          ┌────────────────────┼────────────────────┐
          │                    │                    │
       Game 1                Game 2              Game 3
          │                    │                    │
          └────────────────────┼────────────────────┘
                               │
                    ┌──────────┴──────────┐
                    │   Game 4 / Game 5   │
                    └─────────────────────┘
```

## 🧠 What This Project Demonstrates

### Raylib Graphics

The project uses Raylib for:

-   Window creation
-   Drawing shapes and textures
-   Rendering text
-   Game loops
-   Keyboard/mouse input
-   Frame-based updates

### Game State Management

The application can separate different states such as:

``` text
Main Menu
   ↓
Game Selection
   ↓
Selected Game
   ↓
Pause / Restart
   ↓
Return to Menu
```

This makes it possible to manage several games inside one application.

### Physics

Where required, physics functionality can be handled using **Box2D**,
allowing game components to interact through concepts such as:

-   Gravity
-   Collision
-   Velocity
-   Forces
-   Rigid bodies

## 📁 Project Configuration

The repository includes VS Code workspace configuration for C/C++
development.

The workspace associates:

-   `raylib.h` → C
-   Standard C headers → C
-   Standard C++ headers → C++

This helps VS Code provide appropriate syntax highlighting and
IntelliSense behavior.

## 🚀 Getting Started

### Requirements

Install:

1.  **VS Code**
2.  **MinGW/GCC**
3.  **Raylib**
4.  **CMake** if the project uses CMake
5.  Required Raylib/physics dependencies used by the source files

### Build

The exact build command depends on the project's source files and Raylib
installation.

For a MinGW-based setup, the general structure is:

``` bash
gcc main.c -o game.exe -lraylib -lopengl32 -lgdi32 -lwinmm
```

For a C++ entry point:

``` bash
g++ main.cpp -o game.exe -lraylib -lopengl32 -lgdi32 -lwinmm
```

If the project contains a `CMakeLists.txt`, use the project's CMake
configuration instead.

> **Note:** Adjust the source filename, Raylib include/library paths,
> and additional libraries according to the local installation.

## 🎮 Controls

Controls depend on the individual mini-game. A typical Raylib setup may
use:

  Input                    Action
  ------------------------ ------------------
  `W A S D` / Arrow Keys   Movement
  `SPACE`                  Action / Jump
  `ENTER`                  Select / Confirm
  `ESC`                    Pause / Return
  Mouse                    Menu interaction

The final controls should be updated here to match each implemented
game.

## 📸 Project Preview

Add screenshots or a gameplay recording to the repository, for example:

``` markdown
![Game Portal](screenshots/game-portal.png)
```

A short gameplay video/GIF can also be added to demonstrate the complete
portal workflow.

## 🔮 Future Improvements

Possible future extensions include:

-   🎵 Background music and sound effects
-   🏆 High-score system
-   💾 Save/load progress
-   🎨 More polished menus and animations
-   🕹️ Controller support
-   👥 Local multiplayer
-   📊 Player statistics
-   🌐 Online leaderboard
-   ⚙️ Dedicated settings menu
-   🧱 More advanced Box2D physics
-   🎮 Additional mini-games

## 📌 Project Status

**Status:** Completed / Development Project

The project is intended as a practical demonstration of **C/C++ game
development with Raylib**, combining multiple gameplay concepts inside
one desktop application.

## 📄 License

This project is intended for **educational and portfolio purposes**.

If third-party libraries or assets are included, their respective
licenses should be retained and credited appropriately.
