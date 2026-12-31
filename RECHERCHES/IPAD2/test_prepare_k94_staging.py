import importlib.util
import os
from pathlib import Path
import struct
import tempfile
import unittest
import zipfile

s=importlib.util.spec_from_file_location('prepare',Path(__file__).with_name('prepare-k94-staging.py'))
m=importlib.util.module_from_spec(s); s.loader.exec_module(m)

@unittest.skipUnless(os.environ.get('K94_RUN001_ZIP'), 'set K94_RUN001_ZIP to the original archive')
class RealArtifact(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.archive=Path(os.environ['K94_RUN001_ZIP'])
        cls.files=m.read_artifact(cls.archive)
    def test_exact_zip(self):
        self.assertEqual(len(self.files),11)
        self.assertEqual(m.layout(self.files)['dtb_phys'],0x80d81200)
    def test_extract_and_check(self):
        with tempfile.TemporaryDirectory() as d:
            with zipfile.ZipFile(self.archive) as z: z.extractall(d)
            self.assertEqual(m.read_artifact(Path(d)),self.files)
            p=Path(d)/'kernel.config'; data=p.read_bytes(); p.write_bytes(bytes([data[0]^1])+data[1:])
            with self.assertRaises(ValueError): m.read_artifact(Path(d))
    def test_wrong_board(self):
        files=dict(self.files); dtb=files['k94-usbtest.dtb'].replace(b'apple,k94ap',b'apple,k93ap')
        files['k94-usbtest.dtb']=dtb
        files['zImage-dtb']=files['zImage']+dtb
        with self.assertRaisesRegex(ValueError,'Mauvais modele'): m.layout(files)
    def test_wrong_append(self):
        files=dict(self.files); files['zImage-dtb']=files['zImage-dtb'][:-1]
        with self.assertRaisesRegex(ValueError,'Assemblage'): m.layout(files)
    def test_bad_zimage(self):
        files=dict(self.files); z=bytearray(files['zImage']); struct.pack_into('<I',z,0x24,0)
        files['zImage']=bytes(z)
        with self.assertRaisesRegex(ValueError,'zImage'): m.layout(files)
    def test_pack_layout(self):
        # Synthetic four bytes test placement, not an actual ARM loader.
        dummy=b'TEST'; b=m.bundle(self.files,dummy)
        self.assertEqual(b[:4],dummy)
        self.assertEqual(b[4:0x8000],bytes(0x7ffc))
        self.assertEqual(b[0x8000:],self.files['zImage-dtb'])
        self.assertEqual(b[m.layout(self.files)['dtb_phys']-m.BASE:][:4],b'\xd0\x0d\xfe\xed')
    def test_bad_loader(self):
        for bad in (b'',b'abc',bytes(m.LOADER_MAX+4)):
            with self.subTest(n=len(bad)),self.assertRaises(ValueError): m.bundle(self.files,bad)
    def test_malformed_dtb(self):
        with self.assertRaises(ValueError): m.root_props(bytes(40))
    def test_zip_corrupted(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/'bad.zip'; data=bytearray(self.archive.read_bytes()); data[-1]^=1; p.write_bytes(data)
            with self.assertRaisesRegex(ValueError,'SHA256 ZIP'): m.read_artifact(p)

if __name__=='__main__': unittest.main()
