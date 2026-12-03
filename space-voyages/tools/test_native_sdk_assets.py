"""Synthetic GLB/atlas/WAV contracts; no game resources are used."""
import io
import json
from pathlib import Path
import struct
import tempfile
import unittest
import wave

from PIL import Image
from asset_formats import glb_read, values
import native_sdk_assets as native


class NativeResources(unittest.TestCase):
    def test_atlas_unwrap_preserves_repeated_uv_geometry_and_power_two_color_gain(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            rows = []
            for base, rect in ((0, (.25, .5, .125, .25)), (3, (.25, .5, .625, .25))):
                for p, uv in (((0, 0, 0), (-.25, 1.25)), ((1, 0, 0), (2.5, 0)), ((0, 1, 0), (0, 3))):
                    rows.append((*p, 0, 0, 1, *uv, 2, 1.5, .25, 1, *rect))
            raw = b''.join(struct.pack('<16f', *row) for row in rows)
            (root/'v.bin').write_bytes(raw)
            (root/'i.bin').write_bytes(struct.pack('<6I', 0, 1, 2, 3, 4, 5))
            atlas = Image.new('RGBA', (8, 4), (0, 0, 0, 255))
            atlas.paste((255, 0, 0, 255), (1, 1, 3, 3)); atlas.paste((0, 255, 0, 255), (5, 1, 7, 3))
            (root/'rgba.bin').write_bytes(atlas.tobytes())
            entry = {'id': 'station_blarg', 'vertices': 'v.bin', 'indices': 'i.bin', 'rgba': 'rgba.bin', 'width': 8, 'height': 4,
                     'vertex_stride': 64, 'vertex_count': 6, 'index_count': 6,
                     'sources': [{'vertex_base': n*3, 'vertex_count': 3, 'index_base': n*3, 'index_count': 3,
                                  'rect': rows[n*3][12:16]} for n in range(2)]}
            gain = native.group_gain(root, [entry])
            self.assertEqual(gain, 2)
            parts = list(native.entry_parts(root, entry, gain))
            self.assertEqual([p[1] for p in parts], [[0, 1, 2], [0, 1, 2]])
            self.assertEqual([p[2].getpixel((0, 0)) for p in parts], [(255,0,0,255), (0,255,0,255)])
            writer = native.Glb('station_blarg')
            for part in parts:
                uri = native.png_texture(root, part[2])
                writer.primitive(part[0], part[1], uri, entry)
            path = root/'models/station_blarg.glb'
            writer.finish(path, gain)
            doc, binary = glb_read(path)
            for n, primitive in enumerate(doc['meshes'][0]['primitives']):
                attrs = primitive['attributes']
                self.assertEqual(values(doc, binary, attrs['POSITION']), [row[:3] for row in rows[n*3:n*3+3]])
                self.assertEqual(values(doc, binary, attrs['TEXCOORD_0']), [row[6:8] for row in rows[n*3:n*3+3]])
                color = values(doc, binary, attrs['COLOR_0'])[0]
                self.assertEqual(tuple(c*gain for c in color[:3]), rows[0][8:11])
                self.assertTrue(all(0 <= c <= 1 for c in color))
            self.assertEqual((root/'v.bin').read_bytes(), raw)

    def test_bad_material_partition_or_rect_is_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            root=Path(temporary)
            (root/'v').write_bytes(struct.pack('<16f', 0,0,0,0,0,1,0,0,1,1,1,1,.5,.5,0,0))
            (root/'i').write_bytes(struct.pack('<3I',0,0,0)); (root/'rgba').write_bytes(b'\xff'*16)
            entry={'vertices':'v','indices':'i','rgba':'rgba','width':2,'height':2,'vertex_stride':64,'vertex_count':1,'index_count':3,
                   'sources':[{'vertex_base':0,'vertex_count':1,'index_base':0,'index_count':3,'rect':[.25,.25,0,0]}]}
            with self.assertRaisesRegex(ValueError, 'Atlas rectangle'):
                list(native.entry_parts(root,entry,1))

    def test_wav_preserves_pcm_and_explicit_intro_loop_slices_and_markers(self):
        pcm=struct.pack('<8h', -32768,-1,0,1,12,100,32767,500)
        raw=native.wav_bytes(pcm,48000,1,2,8)
        with wave.open(io.BytesIO(raw),'rb') as wav:
            self.assertEqual((wav.getframerate(),wav.getnchannels(),wav.getnframes()),(48000,1,8))
            self.assertEqual(wav.readframes(8),pcm)
        at=raw.index(b'smpl')+8
        self.assertEqual(struct.unpack_from('<6I',raw,at+36),(0,0,2,7,0,0))
        with tempfile.TemporaryDirectory() as temporary:
            root=Path(temporary); (root/'audio').mkdir(); (root/'pcm').write_bytes(pcm)
            (root/'audio.tsv').write_text('format 1\nclip engine_531 pcm 48000 1 8 2 8\n')
            rows=[]; clips=native.export_audio(root,root,rows)
            for key, expected in (('intro_file',pcm[:4]),('loop_file',pcm[4:])):
                with wave.open(str(root/clips['engine_531'][key]),'rb') as wav:
                    self.assertEqual(wav.readframes(wav.getnframes()),expected)

    def test_plume_keeps_existing_three_ring_geometry(self):
        vertices,indices=native.plume_mesh()
        rows=list(struct.iter_unpack('<12f',vertices))
        self.assertEqual((len(rows),len(indices)//3),(27,32))
        self.assertEqual(rows[0][:3],(0,1,0))
        self.assertAlmostEqual(rows[9][0],.35)
        self.assertAlmostEqual(rows[18][0],1)
        self.assertAlmostEqual(rows[18][1],.02)

    def test_native_music_sectors_require_matching_verified_identity_and_disc_bounds(self):
        with tempfile.TemporaryDirectory() as temporary:
            root=Path(temporary); identity={'region':'pal','iso_bytes':4214784000}
            parts=[{'native_level':13,'track_index':track,'sample_rate':44100,'sector':sector,'vag_bytes':2048,'vag_sha256':'a'*64}
                   for track,sector in ((2,1598841),(3,1598960))]
            extension={'disc_identity':identity,'clips':{'music':{'parts':parts}}}
            (root/'audio-extension.json').write_text(json.dumps(extension))
            actual=native.music_source(root,identity)
            self.assertEqual((actual['intro_sector'],actual['loop_sector']),(1598841,1598960))
            with self.assertRaisesRegex(ValueError,'identity'):
                native.music_source(root,{'region':'ntsc','iso_bytes':4214095872})
            parts[0]['sector']=identity['iso_bytes']//2048+1
            (root/'audio-extension.json').write_text(json.dumps(extension))
            with self.assertRaisesRegex(ValueError,'range/hash'):
                native.music_source(root,identity)

    def test_output_must_be_new_even_before_source_is_opened(self):
        with tempfile.TemporaryDirectory() as temporary:
            root=Path(temporary)
            with self.assertRaisesRegex(ValueError,'NEW folder'):
                native.export(root/'missing-source',root)


if __name__ == '__main__':
    unittest.main()
