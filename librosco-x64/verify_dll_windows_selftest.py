import contextlib, io, sys, tempfile, types, unittest
from pathlib import Path
from unittest.mock import patch, Mock
sys.modules['audit_historical_dll_compat'] = types.SimpleNamespace(PE=Mock())
import verify_dll_windows as v
import validate_session264_binaries as pe

class Verify(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.temp_root = Path(self.tmp.name).resolve()
        self.build = self.temp_root/'build'
        self.root = self.temp_root/'repo'/'librosco-x64'
        self.root.mkdir(parents=True)
        self.manager=self.temp_root/'manager.exe'
        self.manager.write_bytes(b'fixture only')
        self.digest=v.sha256(self.manager)
        self.addCleanup(patch.stopall)
        patch.object(v,'ROOT',self.root).start()
        patch.object(v.sys,'platform','win32').start()
        patch.object(pe,'check_dll').start()
        patch.object(pe,'check').start()
        self.commands=[]
        def fake_run(*args):
            self.commands.append(args)
            if args[:2]==('cmake','--build'):
                (self.build/'Release').mkdir(parents=True)
                arch='x86' if self.commands[1][-1]=='Win32' else 'x64'
                (self.build/'Release'/f'mems_manager_{arch}.dll').write_bytes(b'fixture only')
        patch.object(v,'run',side_effect=fake_run).start()
        patch('sys.stdout',new=io.StringIO()).start()
    def test_dll_only(self):
        self.assertTrue(v.verify(self.build).is_file())
        self.assertEqual(len(self.commands),4)
        self.assertIn('--no-tests=error',self.commands[-1])
        pe.check_dll.assert_called_once_with(self.build/'Release'/'mems_manager_x64.dll','x64');pe.check.assert_not_called()
    def test_x86_dll_only(self):
        dll=v.verify(self.build,arch='x86')
        self.assertEqual(dll.name,'mems_manager_x86.dll')
        self.assertEqual(self.commands[1][-1],'Win32')
        pe.check_dll.assert_called_once_with(dll,'x86')
        pe.check.assert_not_called()
    def test_x86_rejects_x64_manager_check(self):
        with self.assertRaises(RuntimeError):v.verify(self.build,self.manager,self.digest,arch='x86')
        self.assertEqual(self.commands,[])
    def test_unknown_arch(self):
        with self.assertRaises(RuntimeError):v.verify(self.build,arch='arm64')
        self.assertEqual(self.commands,[])
    def test_manager_hash(self):
        v.verify(self.build,self.manager,self.digest)
        pe.check.assert_called_once_with(self.build/'Release'/'mems_manager_x64.dll',self.manager)
    def test_wrong_hash(self):
        with self.assertRaises(RuntimeError):v.verify(self.build,self.manager,'bad')
        self.assertEqual(self.commands,[])
    def test_missing_hash(self):
        with self.assertRaises(RuntimeError):v.verify(self.build,self.manager)
        self.assertEqual(self.commands,[])
    def test_existing_directory(self):
        self.build.mkdir()
        with self.assertRaises(RuntimeError):v.verify(self.build)
        self.assertEqual(self.commands,[])
    def test_repository_directory(self):
        with self.assertRaises(RuntimeError):v.verify(self.root/'build')
        self.assertEqual(self.commands,[])
    def test_wrong_platform(self):
        with patch.object(v.sys,'platform','linux'):
            with self.assertRaises(RuntimeError):v.verify(self.build)
        self.assertEqual(self.commands,[])
    def test_failed_ctest(self):
        def fail(*args):
            if args[0]=='ctest':raise v.subprocess.CalledProcessError(1,args)
        v.run.side_effect=fail
        with self.assertRaises(v.subprocess.CalledProcessError):v.verify(self.build)
        pe.check_dll.assert_not_called()
    def test_missing_dll(self):
        v.run.side_effect=None
        with self.assertRaises(RuntimeError):v.verify(self.build)
        pe.check_dll.assert_not_called()
    def test_manager_changed(self):
        original=v.run.side_effect
        def changed(*args):
            original(*args)
            if args[0]=='ctest':self.manager.write_bytes(b'changed')
        v.run.side_effect=changed
        with self.assertRaises(RuntimeError):v.verify(self.build,self.manager,self.digest)
        pe.check.assert_not_called()

if __name__=='__main__':unittest.main(verbosity=2)
