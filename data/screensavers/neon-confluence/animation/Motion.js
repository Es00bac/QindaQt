// SPDX-License-Identifier: GPL-3.0-or-later
.pragma library
function clamp(value, low, high) { return Math.max(low, Math.min(high, value)) }
function smooth(a, b, t) { let u = clamp(t, 0, 1); return a + (b - a) * u * u * (3 - 2 * u) }
function mix(a, b, t) { return a + (b - a) * t }
function point(x,y) { return {x:x,y:y} }
function lerpPoint(a,b,t) { return point(mix(a.x,b.x,t),mix(a.y,b.y,t)) }
// Both segment lengths remain invariant. Clamp unreachable targets to a finite
// closest solution; a prop must be staged inside reach, never stretch the arm.
function solve(origin, target, upper, lower, bend) {
    let dx = target.x-origin.x, dy = target.y-origin.y
    let raw = Math.sqrt(dx*dx+dy*dy)
    let distance = clamp(raw, Math.abs(upper-lower)+0.001, upper+lower-0.001)
    let angle = Math.atan2(dy,dx)
    let spread = Math.acos(clamp((upper*upper+distance*distance-lower*lower)/(2*upper*distance),-1,1))
    let a = angle + (bend < 0 ? -spread : spread)
    let elbow = point(origin.x+Math.cos(a)*upper,origin.y+Math.sin(a)*upper)
    let end = point(origin.x+Math.cos(angle)*distance,origin.y+Math.sin(angle)*distance)
    return {joint:elbow,end:end,upper:a*180/Math.PI-90,lower:Math.atan2(end.y-elbow.y,end.x-elbow.x)*180/Math.PI-90,error:Math.abs(raw-distance)}
}
// Analytic planted stance: for 62% of the stride, foot world velocity is zero.
// The swing accelerates through the passing pose and lands heel-first.
function foot(time, speed, side) {
    let period=1.12, stance=0.62
    let cycle=((time/period+side)%1+1)%1
    let stride=speed*period*stance
    if(cycle<stance) return {x:stride/2-speed*period*cycle,y:700,angle:smooth(-6,9,cycle/stance)}
    let u=(cycle-stance)/(1-stance)
    let lift=4*u*(1-u)
    return {x:smooth(-stride/2,stride/2,u),y:700-42*lift,angle:mix(9,-6,u)}
}
function blink(time, start, duration) {
    let t=(time-start)/duration
    return t<=0 || t>=1 ? 1 : t<0.43 ? 1-t/0.43 : (t-0.43)/0.57
}
function value(pose,key,fallback) { return pose[key]===undefined ? fallback : pose[key] }
