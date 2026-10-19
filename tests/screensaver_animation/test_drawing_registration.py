#!/usr/bin/env python3
"""Numerical registration tests; no art is generated, edited or written."""
import importlib.util
from pathlib import Path
import unittest

import numpy as np

spec = importlib.util.spec_from_file_location('registration', Path(__file__).resolve().parents[2]
                                              / 'tools/register-animation-drawing.py')
registration = importlib.util.module_from_spec(spec)
spec.loader.exec_module(registration)


def fixture(scale=1., dx=0., dy=0.):
    y, x = np.mgrid[:96, :96].astype(np.float64)
    x, y = 48+scale*(x-48-dx), 48+scale*(y-48-dy)
    image = np.stack([.5+.3*np.sin(x*.22)*np.cos(y*.11),
                      .5+.3*np.cos(x*.09+y*.17),
                      .5+.25*np.sin(x*.15-y*.13),
                      ((x>12)&(x<84)&(y>12)&(y<84)).astype(float)], axis=2)
    return image.astype(np.float32)


class DrawingRegistrationTests(unittest.TestCase):
    def test_translation_preserves_the_chosen_reference_pin(self):
        result = registration.fit(fixture(), fixture(dx=7, dy=-5), [20,20,48,48], [48,48], 12, 0)
        self.assertEqual(result['measurement']['drawingPin'], [55.,43.])
        self.assertEqual(result['cel']['scale'], 1.)
        self.assertLess(result['measurement']['error'], 1e-6)

    def test_uniform_scale_is_measured_without_shear_or_axis_stretch(self):
        result = registration.fit(fixture(), fixture(1.04, 3.5, -2), [20,20,48,48], [48,48], 12, .08)
        self.assertAlmostEqual(result['cel']['scale'], 1.04, delta=.003)
        for actual, expected in zip(result['measurement']['drawingPin'], [51.5,46.]):
            self.assertAlmostEqual(actual, expected, delta=.3)
        self.assertFalse(result['measurement']['translationAtLimit'])

    def test_transparent_rgb_cannot_masquerade_as_a_matching_patch(self):
        reference = fixture()
        drawing = fixture(dx=8)
        drawing[:,:,:3] = reference[:,:,:3]
        drawing[:,:,3] = 0
        drawing[:,8:] = reference[:,:-8]
        result = registration.fit(reference, drawing, [14,14,20,60], [48,48], 12, 0)
        self.assertEqual(result['measurement']['drawingPin'], [56.,48.])

    def test_known_half_resolution_cell_keeps_metadata_in_raw_pixels(self):
        reference=fixture()
        result=registration.fit(reference,reference[::2,::2],[20,20,48,48],[48,48],8,.02,2.)
        self.assertAlmostEqual(result['cel']['scale'],2.,delta=.003)
        for actual in result['measurement']['drawingPin']:
            self.assertAlmostEqual(actual,24.,delta=.15)

    def test_empty_patch_invalid_pin_and_unbounded_search_are_refused(self):
        image = fixture()
        for region,pin,radius in [([0,0,8,8],[48,48],12),
                                  ([20,20,48,48],[float('nan'),48],12),
                                  ([20,20,48,48],[48,48],65)]:
            with self.assertRaises(ValueError):
                registration.fit(image, image, region, pin, radius)


if __name__ == '__main__':
    unittest.main()
