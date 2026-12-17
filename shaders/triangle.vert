#version 450

layout(push_constant) uniform Push {
    mat4 mvp;
} push;

layout(location = 0) in vec3 inPosition;

vec2 positions[6] = vec2[](
vec2(-0.5f, 0.5f),
vec2(-0.5f, -0.5f),
vec2(0.5f, -0.5f),
vec2( -0.5f,  0.5f),
vec2( 0.5f, -0.5f),
vec2(0.5f, 0.5f)
);

void main() {
    //gl_Position = push.mvp * vec4(positions[gl_VertexIndex], 0.0, 1.0);
    gl_Position = push.mvp * vec4(inPosition, 1.0);
}