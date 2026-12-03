"""Original SDef metadata transfer only; no ISO, audio device or game."""
import copy,json,tempfile,unittest
from pathlib import Path
from unittest.mock import patch
import audio_assets as a

def original():
    return {'definition':{'near':0.0,'far':100.0,'volume_near':1843,'volume_far':0,'flags':2},
            'sound_volume':127,'grains':[{'tone':{'volume':127}}]}

class NativeDistanceMetadata(unittest.TestCase):
    def test_original280_record_is_exact_and_input_is_unchanged(self):
        source=original();before=copy.deepcopy(source);profile=a.distance_profile(source)
        self.assertEqual(a.distance_record('rock_destroyed',profile),'distance rock_destroyed 0 100 1843 0 2 127 127')
        self.assertEqual(source,before)
    def test_same_format_can_represent_native186_without_inventing_its_gain(self):
        source=original();source['definition'].update(far=128,volume_near=2048,volume_far=1638)
        self.assertEqual(a.distance_record('rock_hit',a.distance_profile(source)),'distance rock_hit 0 128 2048 1638 2 127 127')
    def test_metadata_cannot_silently_attach_to_music_or_engine_loops(self):
        for role in ('music','engine_531','turbo_531','unknown'):
            with self.subTest(role=role),self.assertRaises(ValueError):a.distance_record(role,a.distance_profile(original()))
    def test_invalid_bounds_requests_flags_and_near_reference_fail(self):
        base=a.distance_profile(original())
        for field,value in [('near_distance',-1),('far_distance',0),('far_distance',float('inf')),
                            ('far_distance',float('nan')),('near_request',31),('near_request',65536),
                            ('far_request',-1),('far_request',1844),('flags',256),('bank_volume',128),('tone_volume',0)]:
            bad=copy.deepcopy(base);bad[field]=value
            with self.subTest(field=field,value=value),self.assertRaises(ValueError):a.validate_distance(bad)
        bad=copy.deepcopy(base);bad.update(flags=1,far_distance=1e-30)
        with self.assertRaises(ValueError):a.validate_distance(bad)
    def test_generated_record_keeps_native_values_as_metadata(self):
        profile=a.distance_profile(original());record=a.distance_record('rock_destroyed',profile).split()
        self.assertEqual(len(record),9);self.assertEqual(record[2:4],['0','100'])
        self.assertEqual(record[4:],['1843','0','2','127','127'])
    def test_derivation_preserves_parent_manifest_bytes_on_windows(self):
        for newline in (b'\n',b'\r\n'):
            with self.subTest(newline=newline),tempfile.TemporaryDirectory() as temp:
                base=Path(temp)/'base';out=Path(temp)/'derived';base.mkdir()
                clip=original();clip.update(native_level=13,native_class=1412,local_sound_slot=0,bank_sound_id=280)
                manifest=newline.join((b'format 1',b'clip preserved parent bytes',b''))
                (base/'audio.tsv').write_bytes(manifest)
                (base/'audio-extension.json').write_text(json.dumps({'clips':{'rock_destroyed':clip}}))
                (base/'provenance.json').write_text('{}');(base/'sample.pcm').write_bytes(b'\x01\x00')
                (base/'inventory.json').write_text(json.dumps(a.file_inventory(base)))
                parent_before={p.name:p.read_bytes() for p in base.iterdir()}
                # Full source/PCM validation is covered by real pack verification;
                # isolate the filesystem derivation and exact newline contract here.
                with patch.object(a,'verify',return_value={'verified':True}):a.add_native_distance(base,out)
                self.assertEqual((out/'audio.tsv').read_bytes(),manifest+b'distance rock_destroyed 0 100 1843 0 2 127 127\n')
                self.assertEqual((out/'sample.pcm').read_bytes(),b'\x01\x00')
                self.assertEqual({p.name:p.read_bytes() for p in base.iterdir()},parent_before)

class AdditiveManifestVerification(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.addCleanup(self.temp.cleanup)
        self.base=Path(self.temp.name)/'base';self.root=Path(self.temp.name)/'root'
        self.base.mkdir();self.root.mkdir()
        self.before={'format':1,'region':'pal','assets':[{'id':'planet','vertex_count':8}]}
        self.part={'id':'ship_original','vertices':'body.v','indices':'body.i','rgba':'body.t',
                   'width':8,'height':8,'vertex_stride':48,'wrap_s':'REPEAT','wrap_t':'REPEAT','alpha_mode':'OPAQUE'}
        self.after=copy.deepcopy(self.before);self.after['assets'].append(self.part)
        self.after['original_ship']={'manifest':'original-ship.tsv','asset_group':'ship_original',
            'identity':{'garage_id':0,'physical_class':2047,'source_class':530,'controller_class':531,'travel_variant':0,'joints':31}}
        self.base_tsv=b'format 1\nplanet existing row\n'
        (self.base/'assets.tsv').write_bytes(self.base_tsv)
        self.root_tsv=self.base_tsv+b'ship_original body.v body.i body.t 8 8 48 REPEAT REPEAT OPAQUE\n'
        self.write()
    def write(self):
        (self.base/'assets.json').write_text(json.dumps(self.before))
        (self.root/'assets.json').write_text(json.dumps(self.after))
        (self.root/'assets.tsv').write_bytes(self.root_tsv)
        (self.root/'original-ship-extension.json').write_text(json.dumps({'meshes':[self.part]}))
    def test_later_original_is_additive_with_exact_old_assets(self):
        a.verify_additive_original_manifests(self.root,self.base)
    def test_existing_asset_change_is_rejected_even_with_matching_new_inventory(self):
        self.after['assets'][0]['vertex_count']=9;self.write()
        with self.assertRaises(ValueError):a.verify_additive_original_manifests(self.root,self.base)
    def test_existing_tsv_change_is_rejected(self):
        self.root_tsv=self.root_tsv.replace(b'existing',b'altered');self.write()
        with self.assertRaises(ValueError):a.verify_additive_original_manifests(self.root,self.base)
    def test_unrelated_manifest_setting_is_rejected(self):
        self.after['region']='ntsc';self.write()
        with self.assertRaises(ValueError):a.verify_additive_original_manifests(self.root,self.base)
    def test_unmatched_append_cannot_hide_behind_original_metadata(self):
        self.root_tsv+=b'unowned unexpected append\n';self.write()
        with self.assertRaises(ValueError):a.verify_additive_original_manifests(self.root,self.base)

if __name__=='__main__':unittest.main(verbosity=2)
