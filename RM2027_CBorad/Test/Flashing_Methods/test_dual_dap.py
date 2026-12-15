"""双探针角色、镜像地址、顺序和失败边界的离线回归。"""
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

METHODS = Path(__file__).resolve().parents[2] / "Flashing_Methods"
sys.path.insert(0, str(METHODS / "Dual_DAP"))
import flash_pair as dual


class DualDAP(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.directory = Path(tmp.name)
        self.images = {}
        for role in dual.ENVIRONMENTS:
            image = self.directory / role / "firmware.elf"
            image.parent.mkdir()
            image.write_bytes(b"test")
            self.images[role] = image

    def test_duplicate_serial_before_usb(self):
        with patch.object(dual, "swd") as swd, self.assertRaises(ValueError):
            dual.program_pair("123", "123")
        swd.assert_not_called()

    def test_wrong_role_prevents_both_writes(self):
        with patch.object(dual, "swd") as swd:
            # 使用下板 BLO2 的实际小端整数。
            swd.side_effect = ["CBOARD_LAYOUT 00000000 1024",
                               "CBOARD_LAYOUT %08x 1024" % int.from_bytes(b"BLO2", "little")]
            with self.assertRaises(ValueError):
                dual.program_pair("lower", "upper")
            self.assertEqual(swd.call_count, 2)
            self.assertTrue(all(c.kwargs.get("capture") for c in swd.call_args_list))

    def test_bare_elf_order_and_verify(self):
        with patch.object(dual, "installed_layout", return_value=None), \
             patch.object(dual, "build_pair", return_value=self.images), patch.object(dual, "swd") as swd:
            dual.program_pair("lower", "upper")
        self.assertEqual([c.args[0] for c in swd.call_args_list], ["lower", "upper"])
        for c in swd.call_args_list:
            self.assertIn("program firmware.elf verify reset", c.args[1])
            self.assertEqual(c.args[2], self.images[c.args[0]].parent)

    def test_bootloader_does_not_switch_upload_method(self):
        for layouts in ([b"BLO2"], [None, b"BUP4"]):
            with self.subTest(layouts=layouts), patch.object(dual, "installed_layout", side_effect=layouts), \
                 patch.object(dual, "build_pair") as build, patch.object(dual, "swd") as swd:
                with self.assertRaisesRegex(ValueError, "单 DAP 引导"):
                    dual.program_pair("lower", "upper")
                build.assert_not_called()
                swd.assert_not_called()

    def test_lower_failure_stops_before_upper(self):
        with patch.object(dual, "installed_layout", return_value=None), \
             patch.object(dual, "build_pair", return_value=self.images), \
             patch.object(dual, "swd", side_effect=OSError("verification failed")) as swd:
            with self.assertRaises(OSError):
                dual.program_pair("lower", "upper")
        swd.assert_called_once()


if __name__ == "__main__":
    unittest.main()
