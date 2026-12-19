# 3D Renderer in C++

A 3D renderer built twice: first on the CPU, from drawing a line to a z-buffered Phong-shaded mesh, and then on the GPU with OpenGL and GLSL shaders.

![The same knot as wireframe, with a depth buffer, with Phong shading on the CPU, and with normal mapping on the GPU](assets/hero.png)

*From left to right: wireframe, depth buffer and Phong shading from the software renderer; normal mapping in OpenGL.*

## Overview

A graphics card hides most of the work between a list of triangles and a picture. This project first does that work by hand on an array of pixels, and then moves the same scene to shaders, so each OpenGL stage has a counterpart in plain C++.

The difficulties are in the details: lines that must work in all eight octants, interpolation weights that stay valid on the border of a triangle, surfaces that hide each other, and coordinate systems that have to agree between camera, light and normals.

Built in a team of two.

## Approach

```mermaid
flowchart LR
    A[Triangle mesh] --> B[Model, view and<br/>projection matrices]
    B --> C[Perspective divide<br/>and viewport]
    C --> D[Scan conversion and<br/>barycentric weights]
    D --> E[Depth test]
    E --> F[Texture lookup<br/>or Phong shading]
    F --> G[Framebuffer]
```

### 1. Drawing on a framebuffer

![Bresenham lines in all octants, circles and triangles](assets/rasterisation.png)

- **Lines** use the DDA and Bresenham algorithms, and **circles** the midpoint algorithm with eight-way symmetry.
- **Triangles** are filled by walking the three edges and storing the leftmost and rightmost pixel of every row. Barycentric weights then blend the values of the three vertices.

### 2. A 3D pipeline on the CPU

![Software renderer: wireframe, no depth test, depth test, texture and Phong shading](assets/software_pipeline.png)

*Wireframe, interpolated colours without and with the z-buffer, nearest-texel texturing, and Phong shading computed at every pixel.*

The view matrix is built from the eye, centre and up vectors, and the perspective matrix from the field of view and the clipping planes. Depth, texture coordinates, world positions and normals are all interpolated with the same barycentric weights.

### 3. The same scene in OpenGL

![Gouraud shading, Phong shading and two lights](assets/gl_lighting.png)

*Gouraud and Phong shading on the same coarse mesh of 1,440 triangles, then two lights.* Gouraud shading computes the light at the vertices, so highlights smaller than a triangle are smeared. Phong shading computes it at every pixel. Each additional light is a new pass added with blending.

![Colour texture, specular map and normal map](assets/gl_textures.png)

*Colour texture, specular map and normal map.* The specular map is stored in the alpha channel and keeps the mortar matte. The normal map changes the direction of the surface at every pixel, so the bricks stand out without extra geometry.

![Three objects with the same textures and different materials](assets/gl_materials.png)

*One mesh and one set of textures, drawn with three materials.*

## Results

All images above are direct output of the two programs in `apps/`. The knot and the brick textures are generated in code, so no model or image files are needed.

The tests check lines in every direction, circle radii, triangle coverage, drawing outside the image, the camera matrices and the depth buffer. For the last one, a mesh of 2,304 triangles is drawn at 200 x 200 pixels in two opposite orders:

| Software renderer | Pixels that change with the triangle order |
|---|---:|
| No z-buffer, one colour per vertex | 23,153 |
| z-buffer, one colour per vertex | 1,774 |
| z-buffer, Phong shading (differences above 8 of 255) | 0 |

The 1,774 remaining pixels disappear with smooth shading, because they are ties between neighbouring triangles that both draw their common edge.

### Limitations

- Texture coordinates are interpolated linearly on the screen in the software renderer, without perspective correction. The error is small here because the triangles are small.
- Triangles that cross the near plane are skipped instead of clipped.
- There are no shadows: light reaches surfaces that other parts of the object should block.
- The shaders target GLSL 1.20 and client-side vertex arrays, not the modern core profile.

## Repository structure

```
src/core/       vectors, matrices, camera, images, procedural mesh and textures
src/software/   rasteriser and CPU pipeline
src/gl/         OpenGL function loading, shader programs and render passes
shaders/        GLSL shaders, one per stage
apps/           software_gallery (no window needed) and gl_viewer
tests/          checks of the software renderer
scripts/        joins the rendered images into the figures above
assets/         figures used in this README
```

## Getting started

The software renderer needs only CMake and a C++17 compiler. The viewer is added when SDL2 and OpenGL are found.

```bash
cmake -B build
cmake --build build --config Release
ctest --test-dir build -C Release

mkdir out
./build/software_gallery out      # writes PPM images
./build/gl_viewer                 # interactive
./build/gl_viewer --capture out   # renders every stage off screen
```

Keys in the viewer:

| Keys | Action |
|---|---|
| `1` to `6` | Gouraud, Phong, two lights, texture, specular map, normal map |
| arrows, `W A S D` | move the eye, move the point of interest |
| `I J K L`, space | orbit the camera, rotate the objects |
| `T F G H R Y` | move the lights |
| `X`, `Z` | add or remove an object |

## Tech stack

C++17, OpenGL, GLSL, SDL2, CMake.

## Acknowledgements

The original version was written on top of a supplied C++ and SDL framework with basic maths, image and window code. This repository is a later restructuring into one code base, which replaces that framework and adds the procedural assets and the tests.

## References

- J. E. Bresenham. *Algorithm for computer control of a digital plotter.* IBM Systems Journal, 1965.
- H. Gouraud. *Continuous shading of curved surfaces.* IEEE Transactions on Computers, 1971.
- B. T. Phong. *Illumination for computer generated pictures.* Communications of the ACM, 1975.
