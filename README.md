# TileMasterAI (Skeleton)

This is a minimal, buildable scaffold of the TileMaster game using raylib. It sets up the project structure and compiles a windowed application with stub modules you can extend.

## Build (Windows)

Prerequisites:
- CMake 3.20+
- Visual Studio 2022 (or MSVC toolchain)
- Git (for fetching raylib via FetchContent)

Steps:

```powershell
# From project root
mkdir build
cd build
cmake -G "Visual Studio 17 2022" -A x64 ..
cmake --build . --config Release
# Run
./Release/TileMasterAI.exe
```

Assets are copied next to the built executable automatically.

## Tiles

- Place your PNG icons in `assets/tiles/` (e.g., `cherry.png`, `banana.png`, ...).
- The loader picks up all `.png` files in that folder and maps tile `id` to texture by index order (sorted by filename). For generated boards, ids in range `1..N` will wrap across `N = number of pngs`.
- If the folder is empty, a red-white placeholder tile is used so the game still runs.
- While the game is running, press `R` to reload textures from `assets/tiles` and regenerate the current map.

## Project Layout

- `src/core`: Core logic stubs (tiles, board, solver)
- `src/game`: Raylib layer (game loop, renderer, input)
- `src/ai`: AI stubs
- `src/util`: Utilities (timer, rng, hash)

Extend these modules to implement full gameplay and AI. 
To try custom tiles quickly:

```powershell
# Copy your images
Copy-Item .\my-icons\*.png .\assets\tiles\
# Re-run
cd build
cmake --build .
./TileMasterAI.exe
```