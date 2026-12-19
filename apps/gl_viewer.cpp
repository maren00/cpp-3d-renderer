// OpenGL viewer.
//   gl_viewer                  interactive window
//   gl_viewer --capture DIR    renders every stage off screen to PPM files in DIR and exits
#include <algorithm>
#include <cstdio>
#include <string>

#include "gl/gl_renderer.h"

static const char* const kStageNames[kGlStageCount] = {"gouraud",  "phong",        "multiple_lights",
                                                       "textured", "specular_map", "normal_map"};

// Owns the meshes and textures and builds the scene of each stage.
struct Demo {
    Surface surface = torusKnot(2.6f, 1.5f);
    Mesh coarse = tessellate(surface, 72, 10);  // few triangles, to compare Gouraud with Phong
    Mesh fine = tessellate(surface, 256, 32);
    Material materials[3];
    GlScene scene;

    Demo() {
        const BrickTexture bricks = makeBricks(surface, 64, 10, 4096, 512, 0.12f);
        scene.color_texture = uploadTexture(bricks.color, &bricks.gloss);
        scene.normal_texture = uploadTexture(bricks.normal);
        scene.camera.eye = {0, 6, 24};

        Light second;
        second.position = {-25, 15, 10};
        second.diffuse = {0.7f, 0.8f, 0.1f};
        second.specular = {0.2f, 0.6f, 0.8f};
        scene.lights = {Light(), second};

        materials[1] = {{0.345f, 0.127f, 0.756f}, {0.453f, 0.632f, 0.125f}, {0.546f, 0.786f, 0.123f}, 100};
        materials[2] = {{0.125f, 0.278f, 0.145f}, {0.363f, 0.334f, 0.385f}, {0.568f, 0.854f, 0.653f}, 150};
    }

    void build(GlStage stage, int count, float angle) {
        const bool textured = stage >= GlStage::Textured;
        const bool compare = stage == GlStage::Gouraud || stage == GlStage::Phong;
        scene.ambient_light = textured ? Vector3{0.5f, 0.5f, 0.5f} : Vector3{0.1f, 0.2f, 0.3f};
        scene.objects.clear();
        for (int i = 0; i < count; ++i) {
            const Matrix44 model =
                Matrix44::rotation(angle, {0, 1, 0}) * Matrix44::translation({13.0f * i, 0, -13.0f * i});
            scene.objects.push_back({compare ? &coarse : &fine, materials[i % 3], model});
        }
    }
};

static int capture(Demo& demo, const GlRenderer& renderer, const std::string& directory) {
    const int size = 800;
    GLuint framebuffer = 0, buffers[2] = {};
    gl.GenFramebuffers(1, &framebuffer);
    gl.BindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    gl.GenRenderbuffers(2, buffers);
    gl.BindRenderbuffer(GL_RENDERBUFFER, buffers[0]);
    gl.RenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, size, size);
    gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, buffers[0]);
    gl.BindRenderbuffer(GL_RENDERBUFFER, buffers[1]);
    gl.RenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, size, size);
    gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, buffers[1]);
    if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::fprintf(stderr, "cannot create the off-screen framebuffer\n");
        return 1;
    }
    glViewport(0, 0, size, size);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);

    const auto save = [&](GlStage stage, int count, const std::string& name) {
        demo.build(stage, count, 0);
        renderer.render(demo.scene, stage);
        Image image(size, size);
        glReadPixels(0, 0, size, size, GL_RGB, GL_UNSIGNED_BYTE, &image.at(0, 0));
        return glGetError() == GL_NO_ERROR && savePPM(image, directory + "/gl_" + name + ".ppm");
    };

    demo.scene.camera.aspect = 1;
    bool ok = true;
    for (int i = 0; i < kGlStageCount; ++i) ok = save(GlStage(i), 1, kStageNames[i]) && ok;

    demo.scene.camera.eye = {-2, 14, 34};
    demo.scene.camera.center = {7, 0, -7};
    ok = save(GlStage::NormalMap, 3, "materials") && ok;

    if (!ok) std::fprintf(stderr, "could not render or write to '%s'\n", directory.c_str());
    return ok ? 0 : 1;
}

static void interact(Demo& demo, const GlRenderer& renderer, SDL_Window* window) {
    Camera& camera = demo.scene.camera;
    GlStage stage = GlStage::NormalMap;
    int count = 1;
    float angle = 0;
    Uint32 last = SDL_GetTicks();

    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) return;
            if (event.type != SDL_KEYDOWN) continue;
            const SDL_Keycode key = event.key.keysym.sym;
            if (key == SDLK_ESCAPE) return;
            if (key >= SDLK_1 && key < SDLK_1 + kGlStageCount) stage = GlStage(key - SDLK_1);
            if (key == SDLK_x) ++count;
            if (key == SDLK_z) count = std::max(0, count - 1);
        }

        const Uint32 now = SDL_GetTicks();
        const float dt = (now - last) / 1000.0f;
        last = now;

        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        const auto axis = [&](SDL_Scancode positive, SDL_Scancode negative) {
            return float(keys[positive] - keys[negative]);
        };
        camera.eye = camera.eye + Vector3{axis(SDL_SCANCODE_RIGHT, SDL_SCANCODE_LEFT),
                                          axis(SDL_SCANCODE_UP, SDL_SCANCODE_DOWN), 0} * (10 * dt);
        camera.center = camera.center + Vector3{axis(SDL_SCANCODE_D, SDL_SCANCODE_A),
                                                axis(SDL_SCANCODE_W, SDL_SCANCODE_S), 0} * (10 * dt);
        camera.orbit(axis(SDL_SCANCODE_J, SDL_SCANCODE_L) * dt, camera.up);
        camera.orbit(axis(SDL_SCANCODE_I, SDL_SCANCODE_K) * dt, {1, 0, 0});
        const Vector3 light_step{axis(SDL_SCANCODE_H, SDL_SCANCODE_F), axis(SDL_SCANCODE_T, SDL_SCANCODE_G),
                                 axis(SDL_SCANCODE_Y, SDL_SCANCODE_R)};
        for (Light& light : demo.scene.lights) light.position = light.position + light_step * (60 * dt);
        angle += keys[SDL_SCANCODE_SPACE] * dt;

        int width = 1, height = 1;
        SDL_GL_GetDrawableSize(window, &width, &height);
        glViewport(0, 0, width, height);
        camera.aspect = float(width) / std::max(1, height);

        demo.build(stage, count, angle);
        renderer.render(demo.scene, stage);
        SDL_GL_SwapWindow(window);
    }
}

int main(int argc, char** argv) {
    const bool capturing = argc == 3 && std::string(argv[1]) == "--capture";
    if (argc > 1 && !capturing) {
        std::fprintf(stderr, "usage: gl_viewer [--capture DIR]\n");
        return 2;
    }

    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    const Uint32 flags = SDL_WINDOW_OPENGL | (capturing ? SDL_WINDOW_HIDDEN : SDL_WINDOW_RESIZABLE);
    SDL_Window* window =
        SDL_CreateWindow("3D renderer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 800, flags);
    if (!window || !SDL_GL_CreateContext(window)) {
        std::fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetSwapInterval(1);
    if (!loadGlApi()) return 1;
    std::printf("OpenGL %s, %s\n", reinterpret_cast<const char*>(glGetString(GL_VERSION)),
                reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

    int status = 0;
    {
        Demo demo;
        const GlRenderer renderer(SHADER_DIR);
        if (capturing) status = capture(demo, renderer, argv[2]);
        else interact(demo, renderer, window);
    }
    SDL_Quit();
    return status;
}
