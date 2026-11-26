# Batcave Simulation

**Batcave Simulation** is an interactive 3D graphics sandbox written in C++17 with OpenGL. Explore a Batman-inspired underground environment, manipulate scene objects, and observe real-time lighting and rendering.

The simulation focuses on real-time rendering, spatial queries, camera collision, and interactive scene manipulation.

## Features

- First-person camera navigation with collision detection.
- Procedurally generated cave environment and hierarchical scene props.
- Wavefront OBJ/MTL model loading and textured materials.
- Directional, point and spot lighting, shadow mapping and material maps.
- Octree spatial queries and mouse-based object picking.
- Console-based object selection, movement controls and performance profiling.

## Controls

| Action | Default |
| --- | --- |
| Move camera | WASD |
| Look around | Mouse movement |
| Pick an object | Left mouse button |
| Move camera up / down | Space / Left Ctrl |
| Select a root object | 1–9 |
| Deselect | 0 |
| Move selected root object on X/Z | Arrow keys |
| Move selected root object vertically | Page Up / Page Down |
| Toggle console help | H |
| Exit | Esc |


## Requirements

- 64-bit Windows and an OpenGL-capable GPU
- Visual Studio with Desktop development with C++ and Windows SDK
- CMake 3.20 or later
- GLFW, GLEW, GLM and stb_image (bundled dependencies)
- GLSL shaders and local runtime models (see [asset setup](docs/local-assets.md))

## Build and run

From the **`Batcave_Simulation` project root** in a Visual Studio Developer PowerShell:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\build\Release\BatcaveSimulation.exe
```

Run from the project root so relative asset and shader paths resolve. The existing CMake configuration requires Windows x64 and MSVC and copies the required runtime DLLs.
Alternatively, open `BatcaveSimulation.sln` in Visual Studio and select `Release` / `x64`. The solution requires the v143 toolset and outputs to `bin/x64/Release/`.

## Project structure

```text
Batcave_Simulation/
├── assets/                     # Environment textures and local models
│   ├── models/                 # External models (local only)
│   └── textures/               # CC0 environment textures
├── docs/                       # Asset setup and manifest
├── include/libs/               # Graphics dependencies
├── shaders/                    # GLSL rendering and shadow shaders
├── src/
│   ├── app/                    # Application startup and scene construction
│   ├── assets/                 # Model and texture loading
│   ├── gameplay/               # Camera collision, octree and picking
│   ├── render/                 # Geometry, shaders, skybox and UI
│   └── main.cpp                # Application entry point
├── CMakeLists.txt              # CMake build configuration
├── COPYRIGHT.txt               # Copyright and asset-license information
├── .gitignore                  # Excludes local and generated files
└── README.md
```

## Required assets

The environment uses rock wall, metal floor, tabletop, punching bag, crate and water textures, including available material maps. These are included in `assets/textures/`. External OBJ/MTL models and their accompanying images must be supplied locally. The Batman OBJ is required at startup. See [asset manifest](docs/asset-manifest.md) for exact paths and [local assets](docs/local-assets.md) for known missing material images.

## Asset credits and licensing

- **Original work:** Original source and scene work belong to their respective contributors. No open-source license is granted by this repository.
- **Environment textures:** All textures in `assets/textures/` are declared by the project contributor to be sourced under [Creative Commons CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/). Individual source provenance has not been independently verified.
- **External models:** Batman, Batmobile and other imported models, including bundled material images, retain their respective rights. Redistribution permissions have not been verified; these files are excluded from Git.
- **Third-party software:** Bundled dependency notices are in `include/libs/licenses/`; stb_image includes its license in its header.

See [COPYRIGHT.txt](COPYRIGHT.txt) for details.