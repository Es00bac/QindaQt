#!/usr/bin/env python3
"""Reject authoring errors that detach joints or break source registration."""
from pathlib import Path
import copy
import importlib.util
import json
import unittest
import sys

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools'))
spec=importlib.util.spec_from_file_location('scene_index',ROOT/'tools/build-neon-scene-index.py')
index=importlib.util.module_from_spec(spec)
spec.loader.exec_module(index)


class CutoutMetadataTests(unittest.TestCase):
    def setUp(self):
        scene=json.loads((index.PACKAGE/'city/scenes.json').read_text())[0]
        layout=next(p for p in scene['layouts'] if p['id']=='acknowledgement')
        self.rig=copy.deepcopy(layout['performances'][0]['cutout'])

    def test_authored_proof_is_valid(self):
        index.cutout(self.rig,6)

    def test_cycles_and_forward_parents_are_refused(self):
        for parent in (0,1,True):
            with self.subTest(parent=parent),self.assertRaises(ValueError):
                self.rig['parts'][0]['parent']=parent
                index.cutout(self.rig,6)

    def test_joint_must_belong_to_the_source(self):
        self.rig['parts'][0]['pivot']=[float('nan'),30]
        with self.assertRaises(ValueError):index.cutout(self.rig,6)

    def test_paths_and_underlaps_are_bounded(self):
        original=copy.deepcopy(self.rig)
        for key,path in [('path','M 0 0 L 1e999 3 Z'),('hole','M 0 0 L nan 3 Z'),('path','x'*4097)]:
            with self.subTest(key=key),self.assertRaises(ValueError):
                self.rig=copy.deepcopy(original)
                self.rig['parts'][0][key]=path
                index.cutout(self.rig,6)

    def test_eye_crop_cannot_leave_its_original_drawing(self):
        self.rig['parts'][0]['patches'][0]['cels'][0]['crop']=[1000,1500,80,48]
        with self.assertRaises(ValueError):index.cutout(self.rig,6)

    def test_eye_exposures_cannot_outlive_the_shot(self):
        self.rig['parts'][0]['patches'][0]['exposures'].append([145,0])
        with self.assertRaises(ValueError):index.cutout(self.rig,6)


class RegisteredJointMetadataTests(unittest.TestCase):
    def setUp(self):
        scene=json.loads((index.PACKAGE/'city/scenes.json').read_text())[0]
        self.actor=copy.deepcopy(next(a for p in scene['layouts'] if p['id']=='hands'
                                    for a in p['performances'] if a['name']=='Cook hand'))

    def test_registered_release_drawings_remain_valid(self):
        index.performance(self.actor,22)

    def test_transition_cannot_have_zero_width(self):
        self.actor['deformation']['transition']=[0,0,-10,10]
        with self.assertRaises(ValueError):index.performance(self.actor,22)

    def test_joint_pivot_must_be_finite(self):
        self.actor['deformation']['pivot']=[float('nan'),0]
        with self.assertRaises(ValueError):index.performance(self.actor,22)

    def test_local_bend_cannot_also_replace_a_face_region(self):
        self.actor['animatedRegion']=[0,0,50,50]
        with self.assertRaises(ValueError):index.performance(self.actor,22)


if __name__=='__main__':unittest.main()
