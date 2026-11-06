// SPDX-License-Identifier: LGPL-3.0-or-later
#version 440
layout(location = 0) in vec2 texCoord;
layout(location = 0) out vec4 fragColor;
layout(binding = 1) uniform sampler2D sourceImage;
layout(binding = 2) uniform sampler2D halfImage;
layout(binding = 3) uniform sampler2D closedImage;
layout(binding = 4) uniform sampler2D expressionImage;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 parameters;
    vec4 neck;
    vec4 faceRect;
    vec4 states;
} ubuf;
void main() {
    vec4 painted = texture(sourceImage,texCoord);
    vec2 f = (texCoord-ubuf.faceRect.xy) / max(ubuf.faceRect.zw,vec2(0.001));
    if (ubuf.states.x > 0.5 && all(greaterThan(f,vec2(0))) && all(lessThan(f,vec2(1)))) {
        float edge = smoothstep(0,0.12,f.x)*smoothstep(0,0.12,1-f.x)
                   * smoothstep(0,0.18,f.y)*smoothstep(0,0.18,1-f.y);
        vec4 drawing = ubuf.states.x < 1.5 ? texture(halfImage,texCoord)
                     : ubuf.states.x < 2.5 ? texture(closedImage,texCoord) : texture(expressionImage,texCoord);
        painted = mix(painted,drawing,edge);
    }
    fragColor = painted * ubuf.qt_Opacity;
}
