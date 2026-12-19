#version 120
// Phong shading: the normal is interpolated and the illumination computed at every pixel.

uniform vec3 eye_position;
uniform vec3 light_position;
uniform vec3 light_diffuse;
uniform vec3 light_specular;
uniform vec3 ambient_light;
uniform vec3 ka;
uniform vec3 kd;
uniform vec3 ks;
uniform float shininess;

varying vec3 v_position;
varying vec3 v_normal;

void main()
{
    vec3 N = normalize(v_normal);
    vec3 L = normalize(light_position - v_position);
    vec3 R = reflect(-L, N);
    vec3 V = normalize(eye_position - v_position);

    float LN = clamp(dot(L, N), 0.0, 1.0);
    float RV = clamp(dot(R, V), 0.0, 1.0);

    vec3 color = ka * ambient_light
               + kd * LN * light_diffuse
               + ks * pow(RV, shininess) * light_specular;
    gl_FragColor = vec4(color, 1.0);
}
