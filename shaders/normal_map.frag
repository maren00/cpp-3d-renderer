#version 120
// As specular_map.frag, with the normal read from an object-space normal map and a material per object.

uniform mat4 model;
uniform sampler2D color_texture;
uniform sampler2D normal_texture;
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
varying vec2 v_uv;

void main()
{
    vec4 texel = texture2D(color_texture, v_uv);
    vec3 albedo = texel.rgb;
    float gloss = texel.a;

    vec3 encoded = texture2D(normal_texture, v_uv).xyz;
    vec3 N = normalize((model * vec4(encoded * 2.0 - 1.0, 0.0)).xyz);

    vec3 L = normalize(light_position - v_position);
    vec3 R = reflect(-L, N);
    vec3 V = normalize(eye_position - v_position);

    float LN = clamp(dot(L, N), 0.0, 1.0);
    float RV = clamp(dot(R, V), 0.0, 1.0);

    vec3 color = ka * albedo * ambient_light
               + kd * albedo * LN * light_diffuse
               + ks * albedo * gloss * pow(RV, shininess) * light_specular;
    gl_FragColor = vec4(color, 1.0);
}
