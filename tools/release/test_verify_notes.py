#!/usr/bin/env python3
"""Tests for verify_notes mojibake gate.

Intentional mojibake examples in code spans must pass; real mojibake
outside code must still fail.
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify_notes


class MojibakeGateTest(unittest.TestCase):
    def test_example_in_code_span_passes(self):
        text = "- Import no longer turns `ko` into `khÃ´ng` instead of `không`."
        self.assertEqual(verify_notes.mojibake_hits(text), [])

    def test_example_in_fenced_block_passes(self):
        text = "Before:\n```\nkhÃ´ng\n```\nAfter: không."
        self.assertEqual(verify_notes.mojibake_hits(text), [])

    def test_real_mojibake_outside_code_fails(self):
        text = "- KiÃªm tra gõ tắt bị lỗi khÃ´ng."
        self.assertTrue(verify_notes.mojibake_hits(text))

    def test_mojibake_beside_code_span_still_fails(self):
        text = "- `ko` thành khÃ´ng."
        self.assertTrue(verify_notes.mojibake_hits(text))

    def test_replacement_char_outside_code_fails(self):
        self.assertTrue(verify_notes.mojibake_hits("- Lỗi \ufffd hiển thị."))

    def test_clean_vietnamese_passes(self):
        self.assertEqual(verify_notes.mojibake_hits("- Kiểm tra gõ tắt: không lỗi."), [])


if __name__ == "__main__":
    unittest.main()
