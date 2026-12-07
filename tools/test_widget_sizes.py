"""Tests for widget_sizes.py: python -m unittest discover -s tools -p 'test_*.py'"""

import unittest

import widget_sizes

MAP = """Discarded input sections
 .text.gone     0x00000000       0x99 lib1/widgets/widgets/demo/widget.cpp.o
Linker script and memory map
 .text.a        0x42000100       0x10 lib1/widgets/widgets/demo/widget.cpp.o
 .rodata.a_very_long_name
                0x3c000100       0x20 lib1/libwidgets.a(widgets/demo/texts.cpp.o)
                0x3c000100                a_symbol
 .bss.b         0x3fc00000       0x40 lib1/widgets/widgets/demo/widget.cpp.o
 .debug_info    0x00000000       0x80 lib1/widgets/widgets/demo/widget.cpp.o
 .text.c        0x42000200       0x08 lib1/widgets/widgets/screen.cpp.o
"""


class WidgetSizesTest(unittest.TestCase):
    def test_counts_what_is_in_flash(self):
        total = widget_sizes.sizes(MAP.splitlines(), ["demo", "other"])
        self.assertEqual({"demo": 0x30, "other": 0}, dict(total))
        self.assertIn("| demo | 0.0 |", widget_sizes.table(total))


if __name__ == "__main__":
    unittest.main()
