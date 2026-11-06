// SPDX-License-Identifier: LGPL-3.0-or-later
#version 440
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(binding = 1) uniform sampler2D sourceImage;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 clock;
    vec4 water;
    vec4 breathing;
    vec4 strengths;
    vec4 scan;
    vec4 drifting;
    vec4 drift;
} ubuf;
float region(vec2 uv,vec4 r) {
    if (r.z<=0 || r.w<=0) return 0;
    vec2 p=(uv-r.xy)/r.zw;
    vec2 edge=smoothstep(vec2(0),vec2(0.15),p)*smoothstep(vec2(0),vec2(0.15),1-p);
    return edge.x*edge.y;
}
void main() {
    vec2 uv=qt_TexCoord0;
    float t=ubuf.clock.x;
    uv+=region(uv,ubuf.drifting)*ubuf.drift.xy*sin(t*0.13);
    float w=region(uv,ubuf.water);
    float wave=sin(uv.y*215-t*1.9)+0.43*sin(uv.y*390+t*2.7+uv.x*19);
    uv.x+=w*wave*ubuf.strengths.x*1.8/ubuf.clock.y;
    uv.y+=w*sin(uv.x*74+t*1.2)*ubuf.strengths.x*0.65/ubuf.clock.z;
    vec2 d=(uv-(ubuf.breathing.xy+ubuf.breathing.zw*0.5))/max(ubuf.breathing.zw,vec2(0.001));
    float b=pow(max(0,1-dot(d*2,d*2)),2)*region(uv,ubuf.breathing);
    uv.y+=b*sin(t*1.42)*ubuf.strengths.y*0.85/ubuf.clock.z;
    vec4 painting=texture(sourceImage,uv);
    float scan=region(qt_TexCoord0,ubuf.scan);
    float line=1-smoothstep(0.0004,0.0025,abs(qt_TexCoord0.y-(ubuf.scan.y+ubuf.scan.w*(0.5+0.46*sin(t*1.3)))));
    painting.rgb+=vec3(0.035,0.075,0.058)*scan*line;
    fragColor=painting*ubuf.qt_Opacity;
}
