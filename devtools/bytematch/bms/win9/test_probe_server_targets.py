import struct
import unittest
from unittest.mock import patch

import probe_server_targets as targets
from test_probe_layout import text


class ServerTargetTest(unittest.TestCase):
    def test_saved_fields_distinguish_changed_and_repeated_callees(self):
        # Both operands first select different code, then a second copy of the callee.
        start = 0x401000

        def caller(offset):
            return b"\x68" + struct.pack("<I", start + offset) + b"\xe8" + struct.pack("<i", offset - 10)

        build = text(caller(10) + b"\xc3", [1])
        retail = text(caller(11) + b"\xc3\xcc\xc3", [1])
        row = dict(va=start, retail=start, size=10, status="wrong_target",
                   targets=["+0x1 callback", "+0x6 call"])
        callee = dict(va=start+10, retail=start+10, size=1, status="exact", found=True)
        result = targets.conflicts([row, callee], build, retail)
        self.assertEqual(result["fields"], {"abs_different": 1, "rel_different": 1})
        retail.data = caller(12) + b"\xc3\xcc\xc3"
        result = targets.conflicts([row, callee], build, retail)
        self.assertEqual(result["callers"], {"other_masked": 1})
        self.assertEqual(targets.conflicts([row], build, retail)["callers"], {"unknown": 1})
        row["targets"] = ["+0x7 invalid"]
        with self.assertRaises(ValueError):
            targets.conflicts([row], build, retail)

    def test_registration_requires_same_object_in_destructor(self):
        data = bytearray.fromhex(
            "6a006800400000680000000068000000006800000000b900000000"
            "e8000000006800000000e80000000059c3"
            "b900000000e900000000")
        struct.pack_into("<I", data, 33, 0x401000 + 44)
        img = text(bytes(data), [8, 13, 18, 23, 33, 45])
        with patch.object(targets, "string_at", return_value=b"cmd"):
            targets.registration(img, None, img.start)
            data[45] = 1
            img.data = bytes(data)
            with self.assertRaises(ValueError):
                targets.registration(img, None, img.start)
