#version 120
// Gouraud shading: Phong illumination at the vertices, colour interpolated over the triangle.

uniform mat4 model;
uniform mat4 viewprojection;

uniform vec3 eye_position;
uniform vec3 light_position;
uniform vec3 light_diffuse;
uniform vec3 light_specular;
uniform vec3 ambient_light;
uniform vec3 ka;
uniform vec3 kd;
uniform vec3 ks;
uniform float shininess;

varying vec3 v_color;

void main()
{
    vec3 position = (model * vec4(gl_Vertex.xyz, 1.0)).xyz;
    vec3 N = normalize((model * vec4(gl_Normal, 0.0)).xyz);

    vec3 L = normalize(light_position - position);
    vec3 R = reflect(-L, N);
    vec3 V = normalize(eye_position - position);

    float LN = clamp(dot(L, N), 0.0, 1.0);
    float RV = clamp(dot(R, V), 0.0, 1.0);

    v_color = ka * ambient_light
            + kd * LN * light_diffuse
            + ks * pow(RV, shininess) * light_specular;

    gl_Position = viewprojection * vec4(position, 1.0);
}
