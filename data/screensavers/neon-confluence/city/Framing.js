// SPDX-License-Identifier: GPL-3.0-or-later
.pragma library
function clamp(value,low,high) { return Math.max(low,Math.min(high,value)) }
function frame(width,height,zoom,x,y,corners) {
    width=Math.max(1,width); height=Math.max(1,height)
    let minX=1672,maxX=0,minY=941,maxY=0
    for (let i=0;i<corners.length;++i) {
        minX=Math.min(minX,corners[i][0]); maxX=Math.max(maxX,corners[i][0])
        minY=Math.min(minY,corners[i][1]); maxY=Math.max(maxY,corners[i][1])
    }
    // AGENT-GUARD: required readings stay inside the camera. A portrait output
    // may letterbox the cinema frame instead of cropping its physical display.
    const scale=Math.min(Math.max(width/1672,height/941)*clamp(zoom,1,4),
        width/(maxX-minX+90),height/(maxY-minY+70))
    const vw=width/scale,vh=height/scale
    let fx=vw>=1672 ? 836 : clamp(x,vw/2,1672-vw/2)
    let fy=vh>=941 ? 470.5 : clamp(y,vh/2,941-vh/2)
    if (vw<1672) fx=clamp(fx,maxX-vw/2+25,minX+vw/2-25)
    if (vh<941) fy=clamp(fy,maxY-vh/2+20,minY+vh/2-20)
    return {scale:scale,x:width/2-fx*scale,y:height/2-fy*scale,focusX:fx,focusY:fy}
}
