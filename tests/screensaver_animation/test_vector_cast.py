#!/usr/bin/env python3
"""Production boundaries for vector source compilation and fixed-length motion."""
import copy
import importlib.util
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools'))
import neon_vector_assets as assets
spec=importlib.util.spec_from_file_location('vector_compiler',ROOT/'tools/build-neon-vector-cast.py')
compiler=importlib.util.module_from_spec(spec);spec.loader.exec_module(compiler)


class VectorCastTests(unittest.TestCase):
    def setUp(self):
        self.cast=compiler.CAST
        self.rig,self.motion=assets.validate_cast(self.cast)

    def mutated(self,rig=None,motion=None):
        def load(path):return rig if path.name=='rig.json' else motion
        with patch.object(assets,'load',side_effect=load):assets.validate_cast(self.cast)

    def test_all_limb_lengths_and_world_loop_are_preserved(self):
        self.assertEqual(len(self.motion['frames']),193)
        assets.validate_cast(self.cast)

    def test_a_dislocated_elbow_is_refused(self):
        self.motion['frames'][52][self.motion['names'].index('leftElbow')][1]+=3
        with self.assertRaisesRegex(ValueError,'limb length'):self.mutated(self.rig,self.motion)

    def test_restarting_the_root_at_the_loop_is_refused(self):
        self.motion['frames'][-1]=copy.deepcopy(self.motion['frames'][0])
        with self.assertRaisesRegex(ValueError,'discontinuous'):self.mutated(self.rig,self.motion)

    def test_unknown_joint_and_unconfined_source_are_refused(self):
        for key,value in [('source','../../private.svg'),('to','missingJoint'),('to',['leftWrist',float('nan'),2])]:
            with self.subTest(key=key,value=value),self.assertRaises(ValueError):
                rig=copy.deepcopy(self.rig);rig['parts'][0][key]=value;self.mutated(rig,self.motion)

    def test_invalid_camera_and_unbounded_lens_are_refused(self):
        base={'character':'nao','motion':'walk','camera':[320,185,600],'center':[1480,450],'focal':1200}
        for key,value in [('camera',[0,185,600]),('camera',[320,float('inf'),600]),('focal',5000),('motion','missing')]:
            with self.subTest(key=key,value=value),self.assertRaises(ValueError):
                row=dict(base);row[key]=value;assets.validate_walker(row,self.cast.parent)

    def test_compiled_parts_are_current_and_have_owned_readiness(self):
        for svg in sorted((self.cast/'nao').glob('*.svg')):
            with self.subTest(svg=svg.name):
                qml=compiler.compile_svg(svg)
                self.assertEqual(qml,svg.with_suffix('.qml').read_text())
                self.assertIn('geometry.status===Shape.Ready',qml)
                self.assertIn('asynchronous: true',qml)
                self.assertNotIn('VectorImage',qml)

    def test_external_images_entities_and_infinite_geometry_are_refused(self):
        good=(self.cast/'nao/head.svg').read_text()
        for body in ['<!DOCTYPE svg>'+good,good.replace('<path','<image',1),good.replace('M','M1e999 ',1)]:
            with self.subTest(prefix=body[:30]),tempfile.TemporaryDirectory() as tmp:
                path=Path(tmp)/'source.svg';path.write_text(body)
                with self.assertRaises((ValueError,compiler.ET.ParseError)):compiler.compile_svg(path)


if __name__=='__main__':unittest.main()
