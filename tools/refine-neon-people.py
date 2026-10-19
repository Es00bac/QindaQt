#!/usr/bin/env python3
"""Suggest a source-coordinate SVG silhouette from an authored people outline.

Uses existing Portage OpenCV/Qt development packages locally. PNGs and scene
metadata are read-only; the result still requires native visual inspection.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shlex
import subprocess
import tempfile
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
from neon_people_assets import validate_people


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--scene', required=True)
    parser.add_argument('--person', required=True)
    parser.add_argument('--margin', type=int, choices=range(13), default=6,
                        help='Edge-search radius;0 preserves the authored silhouette exactly.')
    args = parser.parse_args()
    city = ROOT/'data/screensavers/neon-confluence/city'
    rows = json.loads((city/'scenes.json').read_text())
    row = next((r for r in rows if r['id']==args.scene),None)
    if not row:
        parser.error('Unknown scene')
    person = next((p for p in row.get('people',[]) if p['name']==args.person),None)
    if not person:
        parser.error('Unknown separately authored person')
    import importlib.util
    spec=importlib.util.spec_from_file_location('neon_index',ROOT/'tools/build-neon-scene-index.py')
    index=importlib.util.module_from_spec(spec); spec.loader.exec_module(index)
    validate_people(row,index.image_size)
    width,height=index.image_size(person['source'])
    source=ROOT/'tools/refine-neon-people.cpp'
    cache=ROOT/'build/neon-people-masks'; cache.mkdir(parents=True,exist_ok=True)
    executable=cache/('refine-'+hashlib.sha256(source.read_bytes()).hexdigest()[:16])
    if not executable.exists():
        flags=subprocess.check_output(['pkg-config','--cflags','--libs','Qt6Core','Qt6Gui','Qt6Svg','opencv4'],text=True)
        subprocess.run(['g++','-std=c++20','-fPIC','-O2',str(source),'-o',str(executable)]+shlex.split(flags),check=True)
    with tempfile.TemporaryDirectory(prefix='outline-',dir=cache) as directory:
        seed=Path(directory)/'seed.svg'
        seed.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}"><path fill="white" fill-rule="evenodd" d="{person["path"]}"/></svg>')
        return subprocess.run([str(executable),str(city/person['source']),str(seed),str(args.margin)]).returncode


if __name__=='__main__':
    try:
        raise SystemExit(main())
    except (OSError,ValueError,subprocess.CalledProcessError) as error:
        sys.exit(str(error))
