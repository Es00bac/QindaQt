#!/usr/bin/env python3
"""Create SVG drawings from a part atlas; never edit the source raster."""
from pathlib import Path
from PIL import Image
import numpy as np
import subprocess,xml.etree.ElementTree as E,json,hashlib,argparse,shutil

parser=argparse.ArgumentParser(description="Trace a transparent 4x4 anime part sheet to editable SVG sources.")
parser.add_argument('--source',type=Path,required=True)
parser.add_argument('--output',type=Path,required=True,help='New directory; existing output is never replaced.')
args=parser.parse_args()
source=args.source;out=args.output
if not shutil.which('potrace'):parser.error('Portage-provided potrace is required')
if out.exists() or out.is_symlink():parser.error('Output must be a new directory')
out.mkdir()
im=Image.open(source).convert('RGBA');pixels=np.array(im);w,h=im.size
names=['head','torso','tails','hair','human-upper','human-forearm','human-hand','human-grip','mech-upper','mech-forearm','mech-hand','mech-grip','thigh','shin','boot-left','boot-right']
ns='http://www.w3.org/2000/svg';E.register_namespace('',ns)
records={}
for index,name in enumerate(names):
    row,col=divmod(index,4);x0,x1=round(col*w/4),round((col+1)*w/4);y0,y1=round(row*h/4),round((row+1)*h/4)
    rgba=pixels[y0:y1,x0:x1];ch,cw=rgba.shape[:2];opaque=rgba[:,:,3]>=110
    hexes=['120f1a','241a22','39272c','53373b','78544d','ffd1a0','fbb383','dc8a65','ad6656','70414a','e1dfca','b6bbb1','899697','5d6c76','3c4b59','202e40','e7cb89','c29d65','927348','584831','e54a38','bd302c','92292f','66232f','411d2c','26212d','e6e4d7']
    pal=np.array([[int(c[i:i+2],16) for i in (0,2,4)] for c in hexes],dtype=np.int32)
    rgb=rgba[:,:,:3].astype(np.int32)
    distances=(((rgb[:,:,None,:]-pal[None,None,:,:])**2)*np.array([2,3,2])).sum(3)
    ids=distances.argmin(2);palette=pal.reshape(-1).tolist();colors=[]
    for value in np.unique(ids[opaque]):
        count=np.count_nonzero((ids==value)&opaque)
        if count>=5: colors.append((count,int(value)))
    root=E.Element('{'+ns+'}svg',{'width':str(cw),'height':str(ch),'viewBox':f'0 0 {cw} {ch}'})
    total=0
    for count,value in [(int(opaque.sum()),-1)]+sorted(colors,reverse=True):
        mask=opaque if value<0 else (ids==value)&opaque
        pbm=f'P4\n{cw} {ch}\n'.encode()+np.packbits(mask,axis=1).tobytes()
        color='#120f1a' if value<0 else '#'+''.join(f'{v:02x}' for v in palette[value*3:value*3+3])
        p=subprocess.run([shutil.which('potrace'),'--svg','--output','-','--turdsize','2','--opttolerance','.35','--color',color],input=pbm,stdout=subprocess.PIPE,check=True)
        svg=E.fromstring(p.stdout)
        for g in svg.findall('{'+ns+'}g'):
            paths=g.findall('{'+ns+'}path');total+=len(paths)
            if not paths: continue
            merged=[]
            for path in paths:
                d=path.get('d','')
                if not d.startswith('M'): raise ValueError('Relative initial path cannot be concatenated')
                merged.append(d)
            for child in list(g):g.remove(child)
            g.set('stroke',color);g.set('stroke-width','5')
            E.SubElement(g,'{'+ns+'}path',{'d':' '.join(merged)})
            root.append(g)
    rows,cols=np.nonzero(opaque)
    box=[int(cols.min()),int(rows.min()),int(cols.max()+1),int(rows.max()+1)]
    data=E.tostring(root,encoding='utf-8',xml_declaration=True)
    (out/(name+'.svg')).write_bytes(data)
    records[name]={'file':name+'.svg','cell':[x0,y0,cw,ch],'bounds':box,'palette':len(colors),'regions':total,'bytes':len(data)}
    print(name,len(colors),total,len(data),flush=True)
(out/'parts.json').write_text(json.dumps({'sourceHash':hashlib.sha256(source.read_bytes()).hexdigest(),'parts':records},indent=2)+'\n')
