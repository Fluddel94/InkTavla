"""Flash used by each widget, from the linker's map file of a firmware build.

    python tools/widget_sizes.py [.pio/build/xiao_esp32s3_plus/firmware.map]

Prints a Markdown table (CI adds it to the summary of the run). Counted is
what the linker took from the object files of a widget's folder: its code and
constant data. Not counted is what it only uses from elsewhere (core, ui,
symbols in ui/icons_data.cpp), and a template used by several files counts
for one of them. So the numbers are a guide, not the exact price of a widget.
"""

import collections
import glob
import os
import re
import sys

MAP = os.path.join(".pio", "build", "xiao_esp32s3_plus", "firmware.map")
# " .text._ZN...  0x42001234  0x56 path/widgets/<id>/file.cpp.o", the name of
# a long section on the line before.
SECTION = re.compile(r"^ (\.\S+)(.*)$")
PLACED = re.compile(r"^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+\S*widgets/([a-z0-9_]+)/[^/]+\.o\)?$")
# Parts of the image in flash; the others (debug, comments, RAM that starts
# empty) take no flash.
IN_FLASH = (".text", ".literal", ".rodata", ".data", ".iram", ".dram", ".eh_frame",
            ".gcc_except_table")


def sizes(lines, widgets):
    """Bytes per widget ID from the lines of a map file."""
    total = collections.Counter({w: 0 for w in widgets})
    section, started = "", False
    for line in lines:
        # Before this line the map lists what the linker left out.
        started = started or line.startswith("Linker script and memory map")
        if not started:
            continue
        match = SECTION.match(line)
        if match:
            section, line = match.group(1), match.group(2)
        match = PLACED.match(line.rstrip())
        if match and match.group(3) in total and section.startswith(IN_FLASH) \
                and int(match.group(1), 16) != 0:
            total[match.group(3)] += int(match.group(2), 16)
    return total


def table(total):
    rows = ["| Widget | Flash (KB) |", "| --- | ---: |"]
    rows += ["| %s | %.1f |" % (w, n / 1024) for w, n in sorted(total.items(), key=lambda i: -i[1])]
    rows.append("| **all widgets** | **%.1f** |" % (sum(total.values()) / 1024))
    return "\n".join(rows)


def main(argv):
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    path = argv[0] if argv else os.path.join(root, MAP)
    widgets = [os.path.basename(os.path.dirname(p)) for p in
               glob.glob(os.path.join(root, "lib", "widgets", "src", "widgets", "*", "widget.json"))]
    with open(path, encoding="utf-8", errors="replace") as f:
        total = sizes(f, [w for w in widgets if not w.startswith("_")])
    if not all(total.values()):
        raise SystemExit("widget_sizes.py: nothing found for "
                         + ", ".join(sorted(w for w, n in total.items() if not n)))
    print(table(total))


if __name__ == "__main__":
    main(sys.argv[1:])
