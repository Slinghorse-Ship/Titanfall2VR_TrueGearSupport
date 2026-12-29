from pathlib import Path
import hashlib,importlib.util,json,sys,zipfile,tempfile,shutil
import unittest

root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('catalog', root/'installer'/'catalog_patch.py')
catalog=importlib.util.module_from_spec(spec)
spec.loader.exec_module(catalog)
package=root/'build'/'TrueGear'/'Titanfall2VR_truegear.zip'
entry=catalog.entry_for(package)


class ProfileTest(unittest.TestCase):
    def test_extract(self):
        with tempfile.TemporaryDirectory() as work:
            folder=Path(work)/'TF2VR'
            sentinel=folder/'mods'/'AnotherMod'/'mod.json'
            sentinel.parent.mkdir(parents=True)
            sentinel.write_bytes(b'unchanged')
            with zipfile.ZipFile(package) as z:
                z.extractall(folder)
                z.extractall(folder)
                self.assertEqual({'mods','plugins'}, {f.name for f in folder.iterdir()})
                for f in z.namelist():
                    self.assertEqual((folder/f).read_bytes(),z.read(f))
            self.assertEqual(sentinel.read_bytes(),b'unchanged')

    def test_catalog(self):
        self.assertEqual(entry['repository'],'https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport')
        self.assertTrue(entry['url'].startswith(entry['repository']+'/releases/download/'))
        self.assertEqual(entry['sha256'],hashlib.sha256(package.read_bytes()).hexdigest())
        self.assertEqual(entry['size'],package.stat().st_size)
        self.assertTrue(entry['url'].endswith('/v'+entry['version']+'/'+package.name))
        for entries in [[],[{'id':'Titanfall2VR_bhaptics'}]]:
            base=dict(schemaVersion=4,titanfall2addons=entries,extra=[1])
            source=json.dumps(base,indent=2)+'\n'
            diff=catalog.make_patch(source,entry)
            self.assertIn('TrueGear Support',diff)
            base['titanfall2addons'].append(entry)
            with self.assertRaises(ValueError):
                catalog.make_patch(json.dumps(base),entry)
        with self.assertRaises(ValueError):
            catalog.make_patch('{"schemaVersion":3}',entry)

    def test_wrong_package(self):
        with tempfile.TemporaryDirectory() as work:
            path=Path(work)/package.name
            shutil.copyfile(package,path)
            with zipfile.ZipFile(path,'a') as z:
                z.writestr('../outside','no')
            with self.assertRaises(ValueError):
                catalog.entry_for(path)
        with self.assertRaises(ValueError):
            catalog.entry_for(root/'build'/'TrueGear-Support.zip')


if __name__=='__main__':
    unittest.main()
