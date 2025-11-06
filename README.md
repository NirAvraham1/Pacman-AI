# Pac-Man AI — C++/OpenGL (FreeGLUT)

A simple Pac‑Man sandbox written in C++ with OpenGL/FreeGLUT that demonstrates classic grid AI:
- **Ghosts** chase Pac‑Man using **A*** pathfinding with a cached path that recomputes when Pac‑Man moves.
- **Pac‑Man** alternates between **seeking coins** and **fleeing** from nearby ghosts using bounded‑depth **BFS** and a smart flee heuristic (see constants in `Definitions.h`: `FLEE_ENTER_DIST`, `FLEE_EXIT_DIST`, `FLEE_BFS_DEPTH`).

The project is a Visual Studio solution and runs out‑of‑the‑box on Windows.

---

## 🗂 Project Structure

```
PACAMAN_AI/
└─ PAcman/
   └─ Graphics/
      ├─ Graphics.sln                # Visual Studio solution
      └─ Graphics/
         ├─ *.cpp / *.h              # Game logic (Pacman, Ghost, AStar, Grid, Node, etc.)
         ├─ freeglut*.h              # FreeGLUT headers (vendored)
         ├─ Libs/                    # freeglut.lib, freeglut_static.lib
         ├─ DLLs/                    # freeglut.dll, glew32.dll (runtime deps)
         └─ x64/{{Debug,Release}}/   # build outputs
```

Key files:
- `Pacman.h/.cpp` — BFS search for coins and nearest ghost; flee/seek mode switching.
- `Ghost.h/.cpp` — A* pathfinding toward Pac‑Man with path caching.
- `AStar.h/.cpp`, `Node.*` — A* implementation details.
- `Definitions.h` — Grid size, tile IDs, and AI tuning constants.
- `main.cpp` — Window setup, board generation, game loop, and keyboard handler.

---

## ▶️ Run & Build (Windows, Visual Studio)

1. **Open** `PACAMAN_AI/PAcman/Graphics/Graphics.sln` in **Visual Studio 2019/2022**.
2. **Set Platform** to `x64` (recommended). Choose `Debug` or `Release`.
3. **Build** the solution (Ctrl+Shift+B) and **Start** (F5).
4. If you prefer running the `.exe` from `x64/Release`:
   - Make sure `freeglut.dll` and `glew32.dll` from the `DLLs/` folder are on your `PATH` **or** copied next to the executable.

> ✅ The project vendors FreeGLUT headers and libs under `Graphics/`. No extra package manager is required.

### Prerequisites
- Windows 10/11
- Visual Studio 2019 or 2022 with C++ Desktop workload
- GPU/driver with basic OpenGL support

---

## 🎮 Controls

- **`+`** — Increase game speed (up to ×8).
- **`-`** — Decrease game speed (down to ×0.2).

The simulation runs autonomously: ghosts chase; Pac‑Man seeks coins and flees when ghosts are too close.

---

## 🧠 AI Overview

- **Grid world** of size `MSZ=100` with walls, coins, Pac‑Man and ghosts (`Definitions.h`).
- **Pac‑Man behaviour**
  - **Seek coins** with bounded‑depth BFS (`COIN_SEARCH_DEPTH`).
  - **Detect nearest ghost** with BFS (`GHOST_SEARCH_DEPTH`).
  - **Flee** when Manhattan distance ≤ `FLEE_ENTER_DIST`; return to seeking when ≥ `FLEE_EXIT_DIST`.
- **Ghost behaviour**
  - **A*** path to Pac‑Man with a **cached deque** of cells; recomputes when the target moves.
- **Heuristics**
  - Manhattan distance; capped depth for responsiveness; simple cooldown (`FLEE_COOLDOWN_STEPS`).

---

## 🔧 Troubleshooting

- **“Cannot find vcxproj”**: open the **solution** from `Graphics/Graphics.sln` (not from a temporary unzip path), or re‑extract the project to a writeable folder without non‑ASCII characters.
- **“freeglut.dll/glew32.dll missing”**: copy DLLs from `DLLs/` next to the built `.exe` or add the folder to `PATH`.
- **Blank window**: ensure the active project is `Graphics` and you’re building for **x64**.

---

## 📄 License

This repository is provided as an educational project for algorithms and graphics coursework. If you publish it, include attribution to the original authors and your modifications.

---

## 🙌 Credits

- FreeGLUT / GLEW (bundled)
- Pathfinding and BFS logic inspired by classic AI coursework patterns
