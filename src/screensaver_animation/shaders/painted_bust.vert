// SPDX-License-Identifier: LGPL-3.0-or-later
#version 440
layout(location = 0) in vec4 qt_Vertex;
layout(location = 1) in vec2 qt_MultiTexCoord0;
layout(location = 0) out vec2 texCoord;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 parameters;
    vec4 neck;
    vec4 faceRect;
    vec4 states;
} ubuf;
void main() {
    texCoord = qt_MultiTexCoord0;
    vec2 p = qt_Vertex.xy;
    vec2 pivot = ubuf.neck.xy * ubuf.parameters.xy;
    float weight = 1.0 - smoothstep(ubuf.neck.z, ubuf.neck.w, texCoord.y);
    float angle = clamp(ubuf.parameters.z, -3.0, 3.0) * 0.01745329252;
    float c = cos(angle), s = sin(angle);
    vec2 d = p - pivot;
    vec2 rotated = vec2(c*d.x - s*d.y, s*d.x + c*d.y) + pivot;
    p = mix(p, rotated, weight);
    gl_Position = ubuf.qt_Matrix * vec4(p,qt_Vertex.zw);
}
