// SPDX-License-Identifier: LGPL-3.0-or-later
#version 440
layout(location=0) in vec2 qt_TexCoord0;
layout(location=0) out vec4 fragColor;
layout(binding=1) uniform sampler2D baseImage;
layout(binding=2) uniform sampler2D currentImage;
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
vec4 registeredDrawing(sampler2D image,vec4 rect) {
    vec2 uv=(qt_TexCoord0-rect.xy)/rect.zw;
    if (any(lessThan(uv,vec2(0))) || any(greaterThan(uv,vec2(1)))) return vec4(0);
    return texture(image,uv);
}
void main() {
    vec4 base=registeredDrawing(baseImage,ubuf.baseRect);
    vec4 current=registeredDrawing(currentImage,ubuf.currentRect);
    // Spatial registration feather only; solid action drawings never dissolve
    // over time. The original cuff's ink survives each finger replacement.
    float mask=smoothstep(ubuf.replacement.x,ubuf.replacement.y,qt_TexCoord0.x);
    fragColor=mix(base,current,mask)*ubuf.qt_Opacity;
}
