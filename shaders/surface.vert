#version 120
// Shared by all per-pixel shaders: passes world position, world normal and texture coordinates.

uniform mat4 model;
uniform mat4 viewprojection;

varying vec3 v_position;
varying vec3 v_normal;
varying vec2 v_uv;

void main()
{
    v_position = (model * vec4(gl_Vertex.xyz, 1.0)).xyz;
    v_normal = (model * vec4(gl_Normal, 0.0)).xyz;
    v_uv = gl_MultiTexCoord0.xy;
    gl_Position = viewprojection * vec4(v_position, 1.0);
}
