.pragma library

function v(x,y,z) { return Qt.vector3d(x,y,z); }
function add(a,b) { return v(a.x+b.x,a.y+b.y,a.z+b.z); }
function sub(a,b) { return v(a.x-b.x,a.y-b.y,a.z-b.z); }
function mul(a,s) { return v(a.x*s,a.y*s,a.z*s); }
function dot(a,b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
function length(a) { return Math.sqrt(dot(a,a)); }
function normal(a) { return mul(a,1/Math.max(.000001,length(a))); }
function cross(a,b) { return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x); }
function mix(a,b,t) { return add(mul(a,1-t),mul(b,t)); }
function ease(t) { t=Math.max(0,Math.min(1,t));return t*t*t*(t*(t*6-15)+10); }
function phase(t,a,b) { return ease((t-a)/(b-a)); }

// The pole sets the elbow's plane; unreachable targets clamp without changing bone lengths.
function elbow(shoulder,target,pole,upper,lower) {
    var delta=sub(target,shoulder), d=Math.max(.00001,Math.min(upper+lower-.001,length(delta)));
    var axis=normal(delta), side=sub(pole,shoulder);
    side=normal(sub(side,mul(axis,dot(side,axis))));
    if (length(side)<.1) side=normal(cross(axis,v(0,0,1)));
    var along=(upper*upper-lower*lower+d*d)/(2*d);
    return add(add(shoulder,mul(axis,along)),mul(side,Math.sqrt(Math.max(0,upper*upper-along*along))));
}
function cylinderRotation(a,b) {
    var d=normal(sub(b,a)), w=1+d.y;
    if(w<.00001) return Qt.quaternion(0,1,0,0);
    var n=Math.sqrt(w*w+d.z*d.z+d.x*d.x);
    return Qt.quaternion(w/n,d.z/n,0,-d.x/n);
}
function bowl(t) {
    var lift=phase(t,3.1,4.4)-phase(t,5.2,6.4);
    return v(0,105.25+lift*13,44-lift*9);
}
function wrist(t,side,action) {
    var rest=v(side*28,94,6);
    if(action===2) return v(side*24,88,-Math.sin(t*Math.PI*1.5+side*Math.PI*.5)*18);
    if(action===1) {
        var reach=phase(t,.7,2)-phase(t,6.3,7.5);
        var press=phase(t,2.35,2.55)-phase(t,2.65,3.05);
        var turn=phase(t,3.8,4.3)-phase(t,4.7,5.3);
        var target=v(side*19,123-press*1.8,39+turn*4);
        return mix(rest,target,reach);
    }
    var reach=phase(t,.8,2.5)-phase(t,6.5,7.7);
    var contact=add(bowl(t),v(side*13,1,-1));
    var result=mix(rest,contact,reach);
    // A curved approach clears the counter before the wrist settles on the rim.
    return add(result,v(0,Math.sin(Math.PI*reach)*9,0));
}

function foot(t,side) {
    var period=4/3, stride=86, cycles=t/period+(side<0?.5:0);
    var step=Math.floor(cycles), f=cycles-step, body=t*stride/period;
    var anchor=step*stride+(side<0?-stride*.5:0)+stride*.31;
    if(f<=.62) {
        var pitch=footPitch(t,side)*Math.PI/180, pivot=f<.12 ? -7 : 19;
        return v(side*10,8*Math.cos(pitch)+pivot*Math.sin(pitch),anchor-body+pivot+8*Math.sin(pitch)-pivot*Math.cos(pitch));
    }
    var swing=(f-.62)/.38;
    return v(side*10,8+Math.sin(swing*Math.PI)*9,anchor+stride*ease(swing)-body);
}
function footPitch(t,side) {
    var c=t/(4/3)+(side<0?.5:0), f=c-Math.floor(c);
    if(f<.12) return -12*(1-ease(f/.12));
    if(f<.5) return 0;
    if(f<.62) return 22*ease((f-.5)/.12);
    return 22-34*ease((f-.62)/.38);
}
function rotateX(p,angle) {
    var a=angle*Math.PI/180,c=Math.cos(a),s=Math.sin(a);
    return v(p.x,p.y*c-p.z*s,p.y*s+p.z*c);
}
