# Falling Blocks 3D

![Falling Blocks 3D](docs/media/banner.png)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
![IDE](https://img.shields.io/badge/IDE-Visual%20Studio%202022-5C2D91?logo=visualstudio&logoColor=white)
![Language](https://img.shields.io/badge/Language-C++-blue)
![Graphics](https://img.shields.io/badge/Graphics-Vulkan-8A2BE2)
![ECS](https://img.shields.io/badge/ECS-entt-3b7ddd)
![UI](https://img.shields.io/badge/UI-ImGui-6f42c1)

> **3D Tetris-like game built with Vulkan and ECS (entt).**  

> Academic team project developed in Visual Studio 2022, focused on **Vulkan rendering**, **ECS architecture (entt)**, and **UI with ImGui**.

> *Falling Blocks is inspired by Tetris, but with added complexity: instead of classic 4-block shapes, the game uses 5-block pieces.*

---

## 👾 Gameplay Overview

- Blocks fall into a **3D arena**.
- Score system with **persistent High Score**.
- **Level-based progression** using score thresholds.
- Each level:
  - Increases **falling speed**
  - Changes the **environment color palette** (cold → warm).
- Real-time **HUD with ImGui** displaying **Score**, **High Score**, and **Level**.

---

## 🎥 Gameplay GIFs

### Falling Gameplay
![Falling Gameplay](docs/media/Falling.gif)

### Main Menu
![Main Menu](docs/media/Menu.gif)

---

## ▶️ Build & Run (Windows 10/11)

### Requirements
1. **Visual Studio 2022** (Desktop development with C++)
2. **CMake ≥ 3.16** – https://cmake.org
3. **Vulkan SDK (LunarG)** – https://www.lunarg.com/vulkan-sdk  
   - Restart your system to ensure `VULKAN_SDK` is available.

### Steps

1. git clone https://github.com/ValencoSilva/Falling-Blocks-3D.git
2. cd Falling-Blocks-3D/ProjectTemplate
3. cmake -S . -B ./build
4. cmake --build ./build --config Release
5. ./build/Release/PPIV.exe

---


---

## FEATURES ✅

## 🧩 Features

| Feature | Description |
|------|------------|
| 3D Tetris-like Gameplay | Five-block pieces fall into a 3D grid-based arena. |
| ECS Architecture (entt) | Modular Entity-Component-System using `entt`. |
| Vulkan Rendering | Custom Vulkan pipeline (swapchain, command buffers, shaders). |
| ImGui UI | HUD, menus, score, level, credits, and game states. |
| Difficulty Levels | Three levels with visual feedback (blue → orange → red). |
| Score-Based Progression | Level up at **5,000** and **10,000** points. |
| Persistent High Score | High score saved to disk and loaded on startup. |
| Dynamic Falling Speed | Falling speed increases every level. |
| Collision & Grid System | Collision with walls, floor, and placed blocks. |
| Line Clearing System | Completed lines are removed and blocks above fall. |
| Game State System | MAIN_MENU, PLAYING, PAUSED, OPTIONS, CREDITS, GAME_OVER. |

---

## 🎮 Controls

| Action | Key |
|------|----|
| Start Game | Enter |
| Move Left | A |
| Move Right | D |
| Fast Drop | S |
| Rotate / Flip Block | Space |
| Pause / Menu | Esc |

---

## 👤 Role in the Project

**My responsibilities included**:
- Implementing the **level progression system**.
- Managing **score thresholds**, resets, and total score tracking.
- Creating **HUD and menus using ImGui**.
- Adding **visual feedback per level** (clear color and tint).
- Synchronizing **falling speed increases** with level transitions.

---

## 👥 Team Credits

Jack     - Audio  
Jamauri  - UI  
Mitchell - Gameplay  
Valenco  - Level & Progression  
Victor   - Design


