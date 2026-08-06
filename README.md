# OpenGL Pyramid

My introduction to modern OpenGL: an interactive 3D pyramid rendered with **OpenGL 3.3 core profile**, written in a single C++ file. Each face of the pyramid gets its own color, and you can move, rotate, and stretch it in real time with the keyboard.

<p align="center">
  <img src="screenshots/04-rotated-90.png" width="400" alt="Pyramid rotated 90 degrees, showing the red front face and green base">
  <img src="screenshots/05-z-scaled.png" width="400" alt="Pyramid stretched along the z-axis, showing the red front and dark blue side face">
</p>

## What it does

- Renders a square-base pyramid (5 vertices, 6 triangles) using indexed drawing with a **VBO / VAO / EBO**
- Compiles and links **GLSL vertex + fragment shaders** at runtime
- Colors each face individually by updating a `shapeColor` uniform between draw calls
- Builds the classic **model → view → projection** matrix chain with [GLM](https://github.com/g-truc/glm) (translate, rotate, scale, `lookAt`, `perspective`)
- Uses **depth testing** so the faces occlude each other correctly
- Handles live keyboard input through GLFW

## Controls

| Key | Action |
|-----|--------|
| `W` / `S` | Move up / down |
| `A` / `D` | Move left / right |
| `Q` / `E` | Rotate ±30° around the z-axis |
| `R` / `F` | Stretch / shrink along the z-axis (×1.1 per press) |
| `Esc` | Quit |

## Screenshots

| | |
|---|---|
| ![Front three-quarter view](screenshots/01-three-quarter.png) *Moved up-left: red front face and green base* | ![Mirrored three-quarter view](screenshots/02-three-quarter-r.png) *Moved up-right: the same view from the other side* |
| ![Rotated 30 degrees](screenshots/03-rotated-30.png) *One `Q` press: tilted 30° with the base peeking out* | ![Rotated 90 degrees](screenshots/04-rotated-90.png) *Rotated 90°: the green base swings into view* |

## Building (macOS)

Install the dependencies with [Homebrew](https://brew.sh):

```sh
brew install glfw glew glm pkg-config
```

Then compile and run:

```sh
clang++ -std=c++17 main.cpp -o app $(pkg-config --cflags --libs glfw3 glew glm) -framework OpenGL
./app
```

> The `GLFW_OPENGL_FORWARD_COMPAT` window hint in `main.cpp` is required on macOS to get a core-profile context. On Linux you can drop it and swap `-framework OpenGL` for `-lGL`.

## How it works

The whole pipeline lives in [`main.cpp`](main.cpp):

1. **Window + context** — GLFW creates an 800×800 window with an OpenGL 3.3 core-profile context, then GLEW loads the function pointers.
2. **Shaders** — the vertex shader multiplies each vertex by a `transform` uniform; the fragment shader paints with a flat `shapeColor` uniform.
3. **Geometry** — 5 vertices shared across 6 triangles through an element buffer, so no vertex is duplicated.
4. **Render loop** — every frame the key states are polled, the model matrix is rebuilt from the current position/angle/scale, combined with the view and projection matrices, and the pyramid is drawn face by face with its color uniform swapped in between.
