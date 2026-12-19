#version 120
// As textured.frag, with the strength of the highlight stored in the alpha channel.

uniform sampler2D color_texture;
uniform vec3 eye_position;
uniform vec3 light_position;
uniform vec3 light_diffuse;
uniform vec3 light_specular;
uniform vec3 ambient_light;
uniform float shininess;

varying vec3 v_position;
varying vec3 v_normal;
varying vec2 v_uv;

void main()
{
    vec4 texel = texture2D(color_texture, v_uv);
    vec3 albedo = texel.rgb;
    float gloss = texel.a;

    vec3 N = normalize(v_normal);
    vec3 L = normalize(light_position - v_position);
    vec3 R = reflect(-L, N);
    vec3 V = normalize(eye_position - v_position);

    float LN = clamp(dot(L, N), 0.0, 1.0);
    float RV = clamp(dot(R, V), 0.0, 1.0);

    vec3 color = albedo * ambient_light
               + albedo * LN * light_diffuse
               + albedo * gloss * pow(RV, shininess) * light_specular;
    gl_FragColor = vec4(color, 1.0);
}
