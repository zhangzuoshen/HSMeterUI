#version 440
layout(location = 0) in vec2 a_position;
layout(location = 1) in vec2 a_meta;
layout(location = 2) in vec2 a_edge;

layout(location = 0) out vec2 v_meta;
layout(location = 1) out vec2 v_edge;
out gl_PerVertex { vec4 gl_Position; };

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float pad0;
    float pad1;
    float pad2;
    vec4 u_color;
    vec4 u_params;
} ubuf;

void main()
{
    v_meta = a_meta;
    v_edge = a_edge;
    gl_Position = ubuf.qt_Matrix * vec4(a_position, 0.0, 1.0);
}
