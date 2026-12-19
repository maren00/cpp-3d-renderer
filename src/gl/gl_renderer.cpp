#include "gl/gl_renderer.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace {

GLuint compile(GLenum type, const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        std::fprintf(stderr, "cannot read shader %s\n", path.c_str());
        std::exit(1);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    const std::string source = buffer.str();
    const char* text = source.c_str();

    const GLuint shader = gl.CreateShader(type);
    gl.ShaderSource(shader, 1, &text, nullptr);
    gl.CompileShader(shader);
    GLint ok = 0;
    gl.GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = "";
        gl.GetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::fprintf(stderr, "%s:\n%s\n", path.c_str(), log);
        std::exit(1);
    }
    return shader;
}

void drawMesh(const Mesh& mesh) {
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, mesh.positions.data());
    glNormalPointer(GL_FLOAT, 0, mesh.normals.data());
    glTexCoordPointer(2, GL_FLOAT, 0, mesh.uvs.data());
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(mesh.positions.size()));
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
}

}  // namespace

Shader::Shader(const std::string& vertex_file, const std::string& fragment_file) {
    const GLuint vertex = compile(GL_VERTEX_SHADER, vertex_file);
    const GLuint fragment = compile(GL_FRAGMENT_SHADER, fragment_file);
    program_ = gl.CreateProgram();
    gl.AttachShader(program_, vertex);
    gl.AttachShader(program_, fragment);
    gl.LinkProgram(program_);
    gl.DeleteShader(vertex);
    gl.DeleteShader(fragment);

    GLint ok = 0;
    gl.GetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048] = "";
        gl.GetProgramInfoLog(program_, sizeof(log), nullptr, log);
        std::fprintf(stderr, "%s + %s:\n%s\n", vertex_file.c_str(), fragment_file.c_str(), log);
        std::exit(1);
    }
}

void Shader::enable() const { gl.UseProgram(program_); }

// Uniforms that a shader does not use have location -1, which OpenGL ignores.
void Shader::set(const char* name, int value) const { gl.Uniform1i(gl.GetUniformLocation(program_, name), value); }
void Shader::set(const char* name, float value) const { gl.Uniform1f(gl.GetUniformLocation(program_, name), value); }
void Shader::set(const char* name, const Vector3& v) const {
    gl.Uniform3f(gl.GetUniformLocation(program_, name), v.x, v.y, v.z);
}
void Shader::set(const char* name, const Matrix44& m) const {
    gl.UniformMatrix4fv(gl.GetUniformLocation(program_, name), 1, GL_FALSE, &m.M[0][0]);
}

GLuint uploadTexture(const Image& rgb, const Image* alpha) {
    std::vector<unsigned char> rgba;
    rgba.reserve(std::size_t(rgb.width()) * rgb.height() * 4);
    for (int y = 0; y < rgb.height(); ++y)
        for (int x = 0; x < rgb.width(); ++x) {
            const Color c = rgb.at(x, y);
            rgba.insert(rgba.end(), {c.r, c.g, c.b, alpha ? alpha->at(x, y).r : std::uint8_t(255)});
        }

    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, rgb.width(), rgb.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    gl.GenerateMipmap(GL_TEXTURE_2D);
    return id;
}

GlRenderer::GlRenderer(const std::string& dir)
    : gouraud_(dir + "gouraud.vert", dir + "gouraud.frag"),
      phong_(dir + "surface.vert", dir + "phong.frag"),
      textured_(dir + "surface.vert", dir + "textured.frag"),
      specular_map_(dir + "surface.vert", dir + "specular_map.frag"),
      normal_map_(dir + "surface.vert", dir + "normal_map.frag") {}

void GlRenderer::render(const GlScene& scene, GlStage stage) const {
    glClearColor(scene.background.x, scene.background.y, scene.background.z, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);  // later light passes redraw surfaces at the same depth

    const Shader* shader = &phong_;
    if (stage == GlStage::Gouraud) shader = &gouraud_;
    if (stage == GlStage::Textured) shader = &textured_;
    if (stage == GlStage::SpecularMap) shader = &specular_map_;
    if (stage == GlStage::NormalMap) shader = &normal_map_;
    shader->enable();

    gl.ActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.color_texture);
    gl.ActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, scene.normal_texture);
    shader->set("color_texture", 0);
    shader->set("normal_texture", 1);

    shader->set("viewprojection", scene.camera.viewProjectionMatrix());
    shader->set("eye_position", scene.camera.eye);

    // One additive pass per light. The ambient term belongs to the first pass only.
    const std::size_t passes = stage == GlStage::MultipleLights ? scene.lights.size() : 1;
    for (std::size_t pass = 0; pass < passes; ++pass) {
        if (pass > 0) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE);
        }
        const Light& light = scene.lights[pass];
        shader->set("light_position", light.position);
        shader->set("light_diffuse", light.diffuse);
        shader->set("light_specular", light.specular);
        shader->set("ambient_light", pass == 0 ? scene.ambient_light : Vector3{});

        for (const Object& object : scene.objects) {
            shader->set("model", object.model);
            shader->set("ka", object.material.ambient);
            shader->set("kd", object.material.diffuse);
            shader->set("ks", object.material.specular);
            shader->set("shininess", object.material.shininess);
            drawMesh(*object.mesh);
        }
    }
    glDisable(GL_BLEND);
}
