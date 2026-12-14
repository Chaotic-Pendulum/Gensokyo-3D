"""Behavior and regression checks, no optional dependencies. Run python -m unittest test_world."""
import unittest
import copy
from math import dist, isclose
import subprocess
import sys
import verify
import worldkit as w
import terrain as t

class MetricChecks(unittest.TestCase):
    def test_anchor_rotation(self):
        for angle in [-181,-90,0,15,90,180,234,360]:
            xyz,anchor=[-.24,2.703,.921],[-2539.66,7021.82,8.4]
            self.assertLess(dist(w.to_local(w.to_world(xyz,anchor,angle),anchor,angle),xyz),1e-8)

    def test_origin(self):
        for i in range(-19,20):
            for j in [-8,-2,-1,0,1,9]:
                x,y,z=w.origin(i,j)
                self.assertEqual(w.tile_of(x,y),(i,j))
                self.assertEqual(w.tile_of(x-.001,y-.001),(i-1,j-1))

    def test_seed_subprocess(self):
        data=subprocess.check_output([sys.executable,"-B","-c","from worldkit import seed;print(seed('杉',-1,4))"],cwd=w.ROOT)
        self.assertEqual(w.seed('杉',-1,4),int(data))

    def test_invalid_manifest(self):
        for target,new in [("root_scale",[100]*3),("unit","cm"),("domain","dream"),
                           ("front_local",[0,0,0]),("anchor_m",[0,0,0]),
                           ("footprint_xy_m",[[0,0],[0,7],[9,0]]),("floor_local_z_m",.611),
                           ("sources",[])]:
            example=w.load("交接样例.json")
            example[target]=new
            with self.subTest(field=target),self.assertRaises(ValueError):
                verify.validate_manifest(example)

    def test_wrong_step(self):
        example=w.load("交接样例.json")
        example["stairs"]["risers"]=3
        with self.assertRaises(ValueError): verify.validate_manifest(example)

    def test_wrong_normal(self):
        example=w.load("交接样例.json")
        example['sockets'][1]['normal']=[0,0,0]
        with self.assertRaises(ValueError): verify.validate_manifest(example)

    def test_new_layout_is_free(self):
        independent=w.load("交接样例.json")
        independent.update(stage="draft",id="hakurei.east",site="research",anchor_m=[0.,0.,0.],yaw_deg=90.,front_local=[1,0,0])
        independent["footprint_xy_m"]=[[-14,0],[15,0],[15,10],[-14,10]]
        independent["foundation_clear_xy_m"]=[[-16,-8],[18,-8],[18,15],[-16,15]]
        independent["sockets"][1]["local_m"][1]=-12.
        self.assertAlmostEqual(verify.validate_manifest(independent)['apron'][0],12.)

    def test_no_overscale(self):
        example=w.load("交接样例.json")
        example["sockets"][0]["clear_m"]=[1.0,1.76]
        with self.assertRaises(ValueError): verify.validate_manifest(example)

    def test_tall_unit(self):
        example=w.load("交接样例.json")
        example['sockets'][0]['clear_m']=[1.0,1.76]
        example['exceptions']=['低矮偏门，侧旁有成人正门']
        self.assertGreater(len(verify.validate_manifest(example)),0)

    def test_lake_and_mountain(self):
        self.assertEqual(verify.check_geography()['minutes']['slow'],50)
        self.assertLess(t.height(t.CX,t.CY),t.WATER-1)
        self.assertAlmostEqual(t.height(t.IX,t.IY),t.IZ)
        self.assertLess(abs(t.height(t.CX,t.CY)-t.height(t.CX+.001,t.CY)),.01)

    def test_cross_tile_route(self):
        path=t.DATA['routes'][0]
        self.assertTrue(all(isclose(x,y,abs_tol=.001) for ss,p in zip(path["chainage_m"],path["points"])
                            for x,y in zip(p,w.locate_on_route(path,ss))))
        self.assertEqual(tuple(path['points'][0]),w.locate_on_route(path,-2))
        self.assertEqual(tuple(path['points'][-1]),w.locate_on_route(path,1e5))

    def test_bad_grid(self):
        with self.assertRaises(ValueError): list(t.edge_vertices(0,0,'S',3,8))
        with self.assertRaises(ValueError): list(t.edge_vertices(0,0,'R',1,1))
        with self.assertRaises(ValueError): list(w.unique_samples(0,0,'oak',0))

    def test_seam(self):
        result=verify.check_edges()
        self.assertEqual(result['max_error_mm'],0)
        self.assertEqual(result['max_normal_deg'],0)
        self.assertEqual(result['strip_tests'],36)

    def test_stable_roots(self):
        self.assertEqual(verify.check_coordinate_convention()['duplicate_roots'],0)

    def test_common_view(self):
        measured=verify.check_study()
        self.assertEqual(measured['front'],[4980,620,262.6])

if __name__=="__main__":unittest.main()
