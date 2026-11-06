// SPDX-License-Identifier: LGPL-3.0-or-later
#version 440
layout(location=0) in vec4 qt_Vertex;
layout(location=1) in vec2 qt_MultiTexCoord0;
layout(location=0) out vec2 qt_TexCoord0;
layout(std140,binding=0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 joint;
    vec4 transition;
    vec4 baseRect;
    vec4 currentRect;
    vec4 canvas;
    vec2 replacement;
} ubuf;
void main() {
    // AGENT-CONTRACT: geometry, texture lookup, weights and pivot share the
    // registered pin space. Cropping/scaling must not move a joint or its ink.
    vec2 p=qt_Vertex.xy+ubuf.canvas.xy;
    qt_TexCoord0=p;
    float weight=smoothstep(ubuf.transition.x,ubuf.transition.y,p.x)
               * smoothstep(ubuf.transition.z,ubuf.transition.w,p.y);
    float angle=clamp(ubuf.joint.z,-10.0,10.0)*0.01745329252*weight;
    vec2 d=p-ubuf.joint.xy;
    p=ubuf.joint.xy+vec2(cos(angle)*d.x-sin(angle)*d.y,
                        sin(angle)*d.x+cos(angle)*d.y);
    p-=ubuf.canvas.xy;
    gl_Position=ubuf.qt_Matrix*vec4(p,qt_Vertex.zw);
}
