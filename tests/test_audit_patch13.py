import sys
import tempfile
from pathlib import Path
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from audit_patch13 import snapshot, audit, compare

class AuditTests(unittest.TestCase):
    def test_comparison(self):
        with tempfile.TemporaryDirectory() as tmp:
            a=Path(tmp)/"a"; b=Path(tmp)/"b"
            a.mkdir(); b.mkdir()
            (a/"sample.pkg").write_bytes(b"abc")
            (b/"SAMPLE.PKG").write_bytes(b"abcd")
            (a/"removed").write_bytes(b"x")
            (b/"added").write_bytes(b"y")
            before, after = snapshot(a), snapshot(b)
            old,new=before["sample.pkg"],after["sample.pkg"]
            row=dict(path="sample.pkg",kind="differential",
                     second_size=old["bytes"],second_crc32=old["crc32"],
                     first_size=new["bytes"],first_crc32=new["crc32"])
            self.assertEqual(audit(before,[row],"original")[0]["status"],"ok")
            self.assertEqual(audit(after,[row],"patched")[0]["status"],"ok")
            self.assertEqual(audit(before,[row],"patched")[0]["status"],"mismatch")
            self.assertEqual(audit({},[row],"original")[0]["status"],"missing")
            self.assertEqual({r["status"] for r in compare(before,after,{"sample.pkg"})},{"modified","added","removed"})
    def test_unexpected_changes(self):
        a={"f":dict(path="f",sha256="a",bytes=1)}
        b={"f":dict(path="F",sha256="a",bytes=1)}
        self.assertEqual(compare(a,b,set()),[])
        self.assertEqual(compare(a,b,{"f"})[0]["status"],"unchanged")

if __name__=="__main__":
    unittest.main()
