import QtQuick
import "RigMath.js" as Rig

Item {
    function near(a,b,message) {
        if(!Number.isFinite(a)||Math.abs(a-b)>.002) { console.error(message+": "+a+" vs "+b);Qt.exit(1);throw new Error(message); }
    }
    Component.onCompleted: {
        let checks=0;
        for(let action=0;action<3;++action) for(let frame=0;frame<192;++frame) {
            const t=frame/24;
            const lean=action<2 ? (Rig.phase(t,.8,2.5)-Rig.phase(t,6.5,7.7))*3 : 0;
            const anticipation=action<2 ? Rig.phase(t,0,.7)-Rig.phase(t,1,1.8) : 0;
            for(const side of [-1,1]) {
                const shoulder=Rig.v(side*20,145-anticipation,lean), wrist=Rig.wrist(t,side,action);
                const elbow=Rig.elbow(shoulder,wrist,action===2 ? Rig.v(side*25,110,35) : Rig.v(side*60,112,8),32,28);
                near(Rig.length(Rig.sub(elbow,shoulder)),32,"upper arm length");
                near(Rig.length(Rig.sub(wrist,elbow)),28,"forearm length");
                checks+=2;
                if(action===0 && t>=2.5 && t<=6.5) {
                    near(Rig.length(Rig.sub(wrist,Rig.add(Rig.bowl(t),Rig.v(side*13,1,-1)))),0,"bowl contact");
                    ++checks;
                }
                if(action===2) {
                    const cycles=t/(4/3)+(side<0?.5:0), f=cycles-Math.floor(cycles);
                    if(f<.60) {
                        const foot=Rig.foot(t,side), next=Rig.foot(t+.001,side);
                        const pivot=f<.12 ? -7 : 19;
                        const sole=Rig.add(foot,Rig.rotateX(Rig.v(0,-8,pivot),Rig.footPitch(t,side)));
                        const nextSole=Rig.add(next,Rig.rotateX(Rig.v(0,-8,pivot),Rig.footPitch(t+.001,side)));
                        near(sole.z+t*64.5,nextSole.z+(t+.001)*64.5,"planted sole world Z");
                        near(sole.y,0,"planted sole height"); checks+=2;
                    }
                }
            }
        }
        console.log("RIG_CHECKS_PASSED "+checks);Qt.quit();
    }
}
