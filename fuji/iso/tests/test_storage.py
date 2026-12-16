"""Exercise the live planner without root, host inventory, mounts or block devices."""
from pathlib import Path
import json
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "live"))
import storage


class StorageTests(unittest.TestCase):
    def test_exclude_unavailable_storage(self):
        disk = dict(path="/dev/vda", size=24*storage.GIB, tran=None, rm=False, ro=False,
                    fstype=None, pttype=None, mountpoints=[], **{"log-sec": 512, "disk-seq": 1})
        self.assertFalse(storage.reason(disk))
        for change in (dict(rm=True), dict(ro=True), dict(tran="usb"), dict(fstype="iso9660"),
                       dict(size=1), dict(path="/dev/vda1"), dict(mountpoints=["/"]),
                       dict(children=[dict(mountpoints=["[SWAP]"])]),
                       dict(children=[dict(mountpoints=[], type="crypt")])):
            with self.subTest(change=change):
                self.assertTrue(storage.reason(disk | change))
        with patch.object(storage, "inventory", return_value=[disk | {"disk-seq": 2}]):
            with self.assertRaisesRegex(ValueError, "changed"):
                storage.lookup(storage.identity(disk))

    def test_capacity_and_encryption(self):
        for sector in (512, 4096):
            disk = {"size": 16*storage.GIB, "log-sec": sector}
            p = storage.plan(disk, "whole:btrfs:zram:luks:0:0:")
            self.assertTrue(p.erase)
            self.assertEqual(p.roles, {"boot": 1, "root": 2})
            self.assertLess(sum(x[2] for x in p.additions)*sector, disk["size"])
            with self.assertRaises(ValueError):
                storage.plan(disk, "whole:ext4:file:plain:0:0:")
        for spec in ("whole:ext4:partition:luks:0:0:", "whole:ext4:none:luks:0:4:",
                     "alongside:ext4:none:plain:330:0:", "alongside:ext4:none:plain:0:0:2=delete",
                     "manual:ext4:none:plain:0:0:2=boot", "manual:ext4:none:plain:0:0:1=boot,1=delete",
                     "manual:ext4:none:plain:0:0:2=home", "manual:ext4:none:plain:0:0:3=delete"):
            with self.subTest(spec=spec), self.assertRaises(ValueError):
                storage.plan(storage.preview(), spec)

    def test_manual_reuse_does_not_allocate_over_retained_data(self):
        disk = storage.preview()
        disk["children"][1]["fstype"] = "ext4"
        disk["children"][1]["guid"] = storage.LINUX
        p = storage.plan(disk, "manual:btrfs:partition:plain:32:0:1=boot,2=home")
        self.assertFalse(p.erase)
        self.assertEqual(p.roles, {"boot": 1, "home": 2, "swap": 3, "root": 4})
        self.assertGreater(p.additions[0][1]*512, 611*storage.GIB)
        p = storage.plan(disk, "manual:ext4:none:plain:0:0:1=boot,2=root")
        self.assertTrue(p.erase)
        self.assertFalse(p.additions)

    def test_apply_rejects_unconfirmed_wipe_and_last_second_change(self):
        disk = storage.preview()
        spec = "whole:ext4:zram:plain:0:0:"
        with patch.object(storage.os, "geteuid", return_value=0), \
             patch.object(Path, "is_dir", return_value=True), \
             patch.object(storage, "lookup", return_value=disk) as lookup, \
             patch.object(storage.subprocess, "run") as run:
            with self.assertRaisesRegex(ValueError, "Unconfirmed"):
                storage.apply("test", spec, "install", "sample")
            run.assert_not_called()
            lookup.side_effect = [disk, ValueError("Drive changed")]
            with self.assertRaisesRegex(ValueError, "Drive changed"):
                storage.apply("test", spec, "ERASE", "sample")
            run.assert_called_once()
            self.assertIn("--no-act", run.call_args.args[0])

    def test_free_space_must_be_contiguous(self):
        disk = storage.preview()
        disk["children"][1].update(size=600*storage.GIB, start=160*storage.GIB//512)
        with self.assertRaisesRegex(ValueError, "Largest free extent"):
            storage.plan(disk, "alongside:ext4:none:plain:200:0:")
        p = storage.plan(disk, "alongside:ext4:none:plain:100:0:")
        self.assertEqual(p.additions[0][1]*512, 760*storage.GIB)
        self.assertFalse(p.erase)

    def test_real_gpt_round_trip(self):
        with tempfile.NamedTemporaryFile() as image:
            image.truncate(64*storage.GIB)
            def write(data):
                subprocess.run(["sfdisk", "--quiet", "--wipe", "never", "--wipe-partitions",
                                "never", image.name], input=data, text=True, check=True)

            def table():
                return json.loads(storage.output("sfdisk", "--json", image.name))["partitiontable"]

            write('label:gpt\n1: size=1GiB,type=U\n3: size=8GiB,type=L,name="Keep me"\n')
            before = table()
            pos = before["partitions"][1]["start"]*512
            image.seek(pos)
            image.write(b"untouched data")
            image.flush()
            for spec in ("alongside:ext4:zram:plain:20:0:", "manual:btrfs:file:plain:32:4:2=delete,4=delete"):
                t = table()
                disk = {"table": t, "size": 64*storage.GIB, "log-sec": 512, "children": [
                    dict(partn=int(p["node"][len(image.name):]), size=p["size"]*512, path=p["node"],
                         start=p["start"], guid=p["type"], fstype=None) for p in t["partitions"]]}
                p = storage.plan(disk, spec)
                write(storage.script(disk, p, storage.output("sfdisk", "--dump", image.name)))
                after = table()
                self.assertEqual(before["id"], after["id"])
                for part in before["partitions"]:
                    self.assertIn(part, after["partitions"])
                image.seek(pos)
                self.assertEqual(image.read(14), b"untouched data")
                for n, start, size, guid in p.additions:
                    part = next(x for x in after["partitions"] if x["node"] == image.name + str(n))
                    self.assertEqual((part["start"], part["size"], part["type"]), (start, size, guid))
