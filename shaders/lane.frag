#version 440
layout(location = 0) in vec2 v_meta;
layout(location = 1) in vec2 v_edge;  // x=±1 across padded ribbon, y=true half width [px]
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float pad0;
    float pad1;
    float pad2;
    vec4 u_color;
    vec4 u_params;   // x=dashOn, y=dashPeriod[m], z=fadeStart, w=confidence
} ubuf;

void main()
{
    // Analytic ~1px edge coverage (independent of MSAA)
    float distPx = abs(v_edge.x) * (v_edge.y + 1.5) - v_edge.y;
    float edgeCov = 1.0 - smoothstep(-0.5, 0.5, distPx);

    // a_meta.y < 0 marks a dashed line, |value| is distance along road [m]
    float dashCov = 1.0;
    if (v_meta.y < 0.0) {
        float period = max(ubuf.u_params.y, 0.001);
        float u = -v_meta.y / period;
        float aa = clamp(fwidth(u), 0.002, 0.25);
        float phase = fract(u);
        dashCov = smoothstep(0.0, aa, phase)
                * (1.0 - smoothstep(ubuf.u_params.x - aa, ubuf.u_params.x + aa, phase));
    }

    float fade = 1.0 - smoothstep(ubuf.u_params.z, 1.0, v_meta.x);
    float alpha = ubuf.u_color.a * fade * ubuf.u_params.w * ubuf.qt_Opacity * edgeCov * dashCov;
    if (alpha <= 0.001)
        discard;

    fragColor = vec4(ubuf.u_color.rgb, alpha);
}
