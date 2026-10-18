// SPDX-License-Identifier: GPL-3.0-or-later
.pragma library
// Artist-registered pelvis/floor pins in source pixels. Do not normalize each
// drawing's bounding box: that would erase the authored down/up weight change.
function ren(source) {
    const hips=[197,207,210,200,210,215,213,210]
    const floors=[507,507,507,506,491,492,492,492]
    let result=[]
    for(let i=0;i<8;++i) result.push({source:source,crop:[(i%4)*384,Math.floor(i/4)*512,384,512],pin:[hips[i],floors[i]]})
    return result
}
function commuter(keys,breakdowns) {
    const widths=[322,323,323,323], x=[0,322,645,968]
    const bx=[0,350,701,1051],bw=[350,351,350,351]
    const hips=[180,180,190,185],bh=[220,220,225,225]
    const floors=[575,574,576,576],bf=[571,572,573,573]
    let result=[]
    for(let i=0;i<4;++i) {
        result.push({source:keys,crop:[x[i],0,widths[i],609],pin:[hips[i],floors[i]]})
        // The generator's actual row division is 578px, not half its canvas.
        // Manual crop includes complete shoes and excludes the rejected worker.
        result.push({source:breakdowns,crop:[bx[i],0,bw[i],578],pin:[bh[i],bf[i]]})
    }
    return result
}
function walk(seconds,period,advance,cycleDistance) {
    const t=(Math.floor(Math.max(0,seconds)*24+1e-8)/24)/Math.max(1/24,period)
    const cycle=Math.floor(t)
    const drawing=Math.min(7,Math.floor((t-cycle)*8+1e-8))
    return {drawing:drawing,x:cycle*cycleDistance+advance[drawing]}
}
// These are measured supporting-foot positions relative to the pelvis pin.
// A drawing is held together with its root; camera motion stays continuous.
const renSupport=[82,38,-4,-41,82,37,-7,-59]
const renAdvance=[0,44,86,123,150,195,239,291]
const commuterSupport=[58,40,-2,-33,75,25,-2,-42]
const commuterAdvance=[0,18,60,91,120,170,197,237]
