#!/usr/bin/env python3
"""People stay separate, bounded and registered to their original source art."""
import copy
import importlib.util
import json
from pathlib import Path
import sys
import unittest

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools'))
from neon_people_assets import validate_people
spec=importlib.util.spec_from_file_location('neon_index',ROOT/'tools/build-neon-scene-index.py')
index=importlib.util.module_from_spec(spec);spec.loader.exec_module(index)


class PeopleMetadataTests(unittest.TestCase):
    def setUp(self):
        self.rows=json.loads((index.PACKAGE/'city/scenes.json').read_text())
        self.row=copy.deepcopy(self.rows[6])

    def test_authored_people_sources_are_registered(self):
        for row in self.rows:
            with self.subTest(scene=row['id']):validate_people(row,index.image_size)

    def test_people_cannot_also_be_the_environment(self):
        self.row['clean']=self.row['people'][0]['source']
        with self.assertRaisesRegex(ValueError,'environment'):validate_people(self.row,index.image_size)

    def test_independent_person_scaling_or_camera_is_refused(self):
        for key,value in [('scale',.5),('x',100),('camera',[0,0,100])]:
            with self.subTest(key=key),self.assertRaisesRegex(ValueError,'independently'):
                row=copy.deepcopy(self.row);row['people'][0][key]=value;validate_people(row,index.image_size)

    def test_unbounded_duplicate_or_unregistered_people_are_refused(self):
        for mutation in ['duplicate','count','dimensions','depth','path']:
            with self.subTest(mutation=mutation),self.assertRaises(ValueError):
                row=copy.deepcopy(self.row)
                if mutation=='duplicate':row['people'].append(copy.deepcopy(row['people'][0]))
                elif mutation=='count':row['people']*=12
                elif mutation=='dimensions':row['people'][0]['source']='cast/nao/source.png'
                elif mutation=='depth':row['people'][0]['depth']=float('nan')
                else:row['people'][0]['path']='M 1e999 3 L 3 5 Z'
                validate_people(row,index.image_size)

    def test_driver_body_is_not_part_of_visible_environment_foreground(self):
        row=self.rows[19]
        self.assertEqual(row['people'][0]['name'],'driver-body')
        self.assertIn(row['people'][0]['path'],row['foregroundMask'])
        self.assertNotEqual(row['clean'],row['people'][0]['source'])
        validate_people(row,index.image_size)

    def test_rejected_walk_is_only_an_explicit_authoring_layout(self):
        self.assertNotIn('walker',self.rows[6])
        self.assertTrue(any(p.get('walker') for p in self.rows[6]['layouts']))
        score=json.loads((index.PACKAGE/'score.json').read_text())
        self.assertFalse(any(p.get('layout')=='walk-reference' for p in score['shots']))


if __name__=='__main__':unittest.main()
