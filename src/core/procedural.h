// Procedural geometry and textures, so that the renderer needs no external assets.
#pragma once

#include <functional>

#include "core/image.h"
#include "core/scene.h"

// A parametric surface maps (u, v) in [0, 1]^2 to a point, with dS/du x dS/dv pointing outwards.
using Surface = std::function<Vector3(float u, float v)>;

Surface torus(float major_radius, float minor_radius);
Surface torusKnot(float scale, float tube_radius);

Mesh tessellate(const Surface& surface, int u_steps, int v_steps);

// Brick pattern with `columns` x `rows` bricks. `rows` must be even for the pattern to close.
struct BrickTexture {
    Image color;
    Image gloss;   // grey: 0 = matte mortar, 255 = glossy brick
    Image normal;  // object-space normals encoded as rgb = (n + 1) / 2
};
BrickTexture makeBricks(const Surface& surface, int columns, int rows, int width, int height, float depth);
