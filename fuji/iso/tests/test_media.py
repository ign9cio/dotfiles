"""Exercise media decisions with fake inventories and file-backed stand-ins only."""
from argparse import Namespace
from contextlib import redirect_stdout
from copy import deepcopy
import hashlib
from importlib.machinery import SourceFileLoader
from importlib.util import module_from_spec, spec_from_loader
import io
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch


SCRIPT = Path(__file__).resolve().parents[1] / "media"
loader = SourceFileLoader("media", str(SCRIPT))
media = module_from_spec(spec_from_loader(loader.name, loader))
loader.exec_module(media)
open_disk = media.open_disk


class MediaTests(unittest.TestCase):
    def setUp(self):
        self.enterContext(redirect_stdout(io.StringIO()))
        self.disk = {
            "path": "/dev/sdz", "type": "disk", "tran": "usb", "disk-seq": 77,
            "size": 2**30, "ro": False, "serial": "example", "model": "Test",
            "mountpoints": [], "maj:min": "8:240", "log-sec": 512, "fstype": None,
            "children": [{"path": "/dev/sdz1", "type": "part", "mountpoints": [],
                          "maj:min": "8:241", "fstype": "vfat"}],
        }
        self.enterContext(patch.object(media, "inventory", side_effect=lambda: [deepcopy(self.disk)]))
        self.open_disk = self.enterContext(patch.object(media, "open_disk"))
        self.command = self.enterContext(patch.object(media.subprocess, "run"))
        self.enterContext(patch.object(media.sys.stdin, "isatty", return_value=True))
        self.answer = self.enterContext(patch("builtins.input", return_value="prepare /dev/sdz:77"))
        # Stand-in for the ISO volume, boot record and EFI boot catalog.
        self.iso = self.enterContext(tempfile.NamedTemporaryFile())
        self.iso.seek(16 * 2048)
        self.iso.write(b"\x01CD001")
        self.iso.seek(16 * 2048 + 40)
        self.iso.write(b"FUJI_20261215".ljust(32))
        self.iso.seek(16 * 2048 + 80)
        self.iso.write((20).to_bytes(4, "little"))
        self.iso.seek(17 * 2048)
        self.iso.write(b"\x00CD001\x01EL TORITO SPECIFICATION")
        self.iso.seek(17 * 2048 + 71)
        self.iso.write((19).to_bytes(4, "little"))
        self.iso.seek(19 * 2048)
        self.iso.write(b"\x01\xef" + bytes(30) + b"\x88")
        self.iso.truncate(20 * 2048)
        self.iso.flush()
        self.raw = Path(self.iso.name).read_bytes()
        self.args = Namespace(action="prepare", drive="/dev/sdz:77",
                              sha256=hashlib.sha256(self.raw).hexdigest())

    def test_plan_is_read_only(self):
        self.args.action = "plan"
        media.run(self.args, self.iso)
        self.open_disk.assert_not_called()
        self.command.assert_not_called()
        self.answer.assert_not_called()

    def test_reject_protected_mounts_and_dependencies(self):
        part = self.disk["children"][0]
        for mount in ("/", "/boot", "/home", "[SWAP]", "/var/lib", "/media-other"):
            with self.subTest(mount=mount), self.assertRaises(ValueError):
                part["mountpoints"] = [mount]
                media.run(self.args, self.iso)
        part["mountpoints"] = []
        part["children"] = [{"type": "crypt"}]
        with self.assertRaisesRegex(ValueError, "dependent"):
            media.run(self.args, self.iso)
        self.answer.assert_not_called()
        self.open_disk.assert_not_called()

    def test_reject_disk_holding_iso(self):
        dev = os.fstat(self.iso.fileno()).st_dev
        self.disk["children"][0]["maj:min"] = f"{os.major(dev)}:{os.minor(dev)}"
        with self.assertRaisesRegex(ValueError, "resides"):
            media.run(self.args, self.iso)

    def test_reject_unsuitable_disk(self):
        for key, value in (("ro", True), ("tran", "sata"), ("size", 100),
                           ("disk-seq", 78), ("type", "part")):
            with self.subTest(key=key), patch.dict(self.disk, {key: value}), self.assertRaises(ValueError):
                media.run(self.args, self.iso)
        self.answer.assert_not_called()

    def test_cancel_precedes_unmount_and_write(self):
        self.disk["children"][0]["mountpoints"] = ["/run/media/user/data"]
        self.answer.return_value = "yes"
        with self.assertRaisesRegex(ValueError, "Cancelled"):
            media.run(self.args, self.iso)
        self.command.assert_not_called()
        self.open_disk.assert_not_called()

    def test_restore_requires_its_own_confirmation(self):
        self.args.action = "restore"
        with self.assertRaisesRegex(ValueError, "Cancelled"):
            media.run(self.args, None)
        self.open_disk.assert_not_called()

    def test_reconnected_device_invalidates_confirmation(self):
        def replace(_):
            self.disk["disk-seq"] += 1
            return "prepare /dev/sdz:77"
        self.answer.side_effect = replace
        with self.assertRaisesRegex(ValueError, "changed"):
            media.run(self.args, self.iso)
        self.open_disk.assert_not_called()

    def test_replacement_between_inventory_and_open_is_rejected(self):
        with patch.object(media.os, "open", return_value=1234), \
             patch.object(media.os, "close") as close, \
             patch.object(media.os, "fstat", return_value=Namespace(st_mode=media.stat.S_IFBLK)), \
             patch.object(media.fcntl, "ioctl", return_value=(78).to_bytes(8, "little")), \
             self.assertRaisesRegex(ValueError, "replaced"):
            open_disk(self.disk, True)
        close.assert_called_once_with(1234)

    def test_truncated_iso_cannot_be_planned(self):
        self.args.action = "plan"
        self.iso.truncate(len(self.raw) - 1)
        with self.assertRaisesRegex(ValueError, "truncated"):
            media.run(self.args, self.iso)

    def test_reject_wrong_hash_or_invalid_boot_entry(self):
        for value in ("", "0" * 64):
            self.args.sha256 = value
            with self.assertRaisesRegex(ValueError, "SHA-256"):
                media.run(self.args, self.iso)
        self.iso.seek(19 * 2048 + 32)
        self.iso.write(b"\x00")
        with self.assertRaisesRegex(ValueError, "UEFI"):
            media.run(self.args, self.iso)
        self.answer.assert_not_called()

    def test_prepare_then_read_only_verify_and_detect_corruption(self):
        path = Path(self.enterContext(tempfile.TemporaryDirectory())) / "drive"
        path.write_bytes(bytes(len(self.raw)) + b"trailing")
        self.open_disk.side_effect = lambda disk, write: path.open("r+b" if write else "rb")
        with patch.object(media.fcntl, "ioctl"):
            media.run(self.args, self.iso)
        self.assertEqual(path.read_bytes(), self.raw + b"trailing")
        self.args.action = "verify"
        media.run(self.args, self.iso)
        self.assertFalse(self.open_disk.call_args.args[1])
        path.write_bytes(b"x" + self.raw[1:])
        with self.assertRaisesRegex(ValueError, "readback"):
            media.run(self.args, self.iso)
        self.answer.assert_called_once()


class RestoreTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which("mkfs.fat") and shutil.which("fsck.fat"), "dosfstools needed")
    def test_empty_filesystem_replaces_iso_and_backup_partition_table(self):
        with tempfile.NamedTemporaryFile() as drive:
            drive.truncate(2**29)
            drive.write(b"x" * 65536)
            drive.seek(-512, os.SEEK_END)
            drive.write(b"EFI PART")
            media.restore(drive, 2**29)
            drive.flush()
            drive.seek(-512, os.SEEK_END)
            self.assertEqual(drive.read(8), bytes(8))
            subprocess.run(["fsck.fat", "-n", drive.name], check=True, capture_output=True)
