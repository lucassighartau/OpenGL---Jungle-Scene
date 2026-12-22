# 3D Jungle Scene Renderer

Interactive real-time 3D scene written in C++ and OpenGL.

## Features
- Shadow mapping
- Directional, point and spot lights
- First-person camera with collision detection
- Rain particles and fog

## Controls
| Key | Action |
|---|---|
| W A S D | Move |
| Mouse / arrow keys | Look around |
| Scroll, Q / E, + / - | Zoom in / out |
| 1 / 2 / 3 | Toggle directional / point / spot light |
| [ / ] | Rotate directional light |
| F | Toggle fog |
| B | Toggle rain |
| T | Toggle animations |
| P | Toggle camera tour |
| J / L | Rotate scene |
| I / K | Move scene along Z |
| U / O | Move scene along X |
| N / M | Scale scene down / up |
| Z | Solid view |
| X | Wireframe view |
| C | Point view |
| V | Toggle flat shading |
| R | Reset scene and camera |
| Esc | Exit |

## Build
Windows, CMake 3.16+, C++17 and GLM. Update the GLM include path in `CMakeLists.txt`.
The temple model is stored with Git LFS: use `git clone`, not the ZIP download.

## Credits
`Shader`, `Mesh` and `Model3D` are based on university lab code.
