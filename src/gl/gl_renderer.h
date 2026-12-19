// The same scene drawn on the GPU with GLSL shaders.
#pragma once

#include <string>
#include <vector>

#include "core/camera.h"
#include "core/procedural.h"
#include "core/scene.h"
#include "gl/gl_api.h"

class Shader {
public:
    // Compiles and links the two files; exits with the compiler log on error.
    Shader(const std::string& vertex_file, const std::string& fragment_file);

    void enable() const;
    void set(const char* name, int value) const;
    void set(const char* name, float value) const;
    void set(const char* name, const Vector3& value) const;
    void set(const char* name, const Matrix44& value) const;

private:
    GLuint program_ = 0;
};

// Uploads an RGB image with mipmaps; the red channel of `alpha`, if given, becomes the alpha channel.
GLuint uploadTexture(const Image& rgb, const Image* alpha = nullptr);

enum class GlStage { Gouraud, Phong, MultipleLights, Textured, SpecularMap, NormalMap };
constexpr int kGlStageCount = 6;

struct Object {
    const Mesh* mesh = nullptr;
    Material material;
    Matrix44 model;
};

struct GlScene {
    std::vector<Object> objects;
    std::vector<Light> lights;  // only MultipleLights uses more than the first one
    Vector3 ambient_light{0.1f, 0.2f, 0.3f};
    Vector3 background{0.157f, 0.176f, 0.235f};
    Camera camera;
    GLuint color_texture = 0;   // rgb = colour, alpha = gloss
    GLuint normal_texture = 0;  // object-space normals
};

class GlRenderer {
public:
    explicit GlRenderer(const std::string& shader_directory);
    void render(const GlScene& scene, GlStage stage) const;

private:
    Shader gouraud_, phong_, textured_, specular_map_, normal_map_;
};
