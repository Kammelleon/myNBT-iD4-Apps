"""Cases for check_rules.py: a clean tree passes and every broken rule is reported.

SPDX-License-Identifier: GPL-3.0-only

  python tools/check/test_check_rules.py
"""
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check_rules  # noqa: E402

CLEAN = {
    "apps/android-auto-and-carplay/core/base/base.h": "// SPDX-License-Identifier: GPL-3.0-only\n// time and logging\nlong now_ms(void);\n",
    "apps/android-auto-and-carplay/core/video/window/window.h": "// SPDX-License-Identifier: GPL-3.0-only\n// the video window\n"
                                  '#include "apps/android-auto-and-carplay/core/base/base.h"\n#include "platform/wal/wal.h"\n',
    "apps/android-auto-and-carplay/core/video/window/policy.c": '#include "apps/android-auto-and-carplay/core/video/window/window.h"\n#include "apps/android-auto-and-carplay/core/video/window/rect.h"\n'
                                  "// QNX printf drops non-ASCII bytes from the format string\n"
                                  "static int paused;  // under lock\nint f(void)\n{\n    return paused;\n}\n",
    "apps/android-auto-and-carplay/carplay/usb/usb.c": '#include "apps/android-auto-and-carplay/core/video/window/window.h"\n#include "apps/android-auto-and-carplay/core/contract/ram3_screen.h"\n'
                                 "struct s {\n    int a;\n};\n",
    "apps/android-auto-and-carplay/core/contract/ram3_x.h": '// SPDX-License-Identifier: GPL-3.0-only\n// state files\n#define RAM3_X "/fs/ram3/x"\n',
    "apps/gauges/ram_files.h": '// SPDX-License-Identifier: GPL-3.0-only\n// the app\'s own files\n#define RAM3_G "/fs/ram3/g"\n',
    "apps/android-auto-and-carplay/core/video/window/flag.c": '#include "apps/android-auto-and-carplay/core/contract/ram3_x.h"\nint y = sizeof(RAM3_X);  // "/fs/ram3/y"\n'
                                '/* and "/fs/ram3/z"\n   over two lines */\nint z;\n',
    "platform/most-dsi/most/client.cpp": "// --- foreign code keeps its shape (2026-11-06) ---\n" * 3,
    "apps/android-auto-and-carplay/runtime/knob/knob.hpp": '#include "platform/most-dsi/most/client.hpp"\n',
    "apps/android-auto-and-carplay/runtime/cluster/part_x.inc": "// SPDX-License-Identifier: GPL-3.0-only\n// part of x.cpp's translation unit\n\n"
                               "namespace {\nint f()\n{\n    return 1;\n}\n}  // namespace\n",
    "apps/android-auto-and-carplay/runtime/reset/system.c": "#include <time.h>\n#include <mbedtls/ssl.h>  // TLS\n#include <stdio.h> /* io */\n",
    "apps/android-auto-and-carplay/runtime/reset/hidden.c": '/* old: \n#include "apps/android-auto-and-carplay/core/base/clock.h" */\nint x;\n',
    "apps/android-auto-and-carplay/carplay/launch/x.c": '#include "apps/android-auto-and-carplay/core/supervisor/child.h"\n',
    "apps/android-auto-and-carplay/carplay/launch/y.c": '#include "apps/android-auto-and-carplay/core/base/clock.h"\n',
    "apps/android-auto-and-carplay/runtime/supervisor/x.c": '#include "apps/android-auto-and-carplay/carplay/launch/carplay_session.h"\n',
    "apps/android-auto-and-carplay/runtime/supervisor/y.c": '#include "apps/android-auto-and-carplay/core/supervisor/status.h"\n',
    "apps/android-auto-and-carplay/runtime/knob/x.cpp": '#include "apps/android-auto-and-carplay/carplay/knob/tel.hpp"\n',
    "apps/android-auto-and-carplay/carplay/knob/x.cpp": '#include "apps/android-auto-and-carplay/core/knob/knob.hpp"\n',
    "apps/android-auto-and-carplay/runtime/knob/y.cpp": '#include "apps/android-auto-and-carplay/core/knob/bluetooth.hpp"\n',
    "apps/android-auto-and-carplay/runtime/reset/file.c":
        '#include "apps/android-auto-and-carplay/platform/small-file/small-file.h"\n',
}

BROKEN = {
    "apps/android-auto-and-carplay/core/base/x.c": ('#include "base.h"\n', "include without the full path"),
    "platform/wal/x.c": ('#include "apps/android-auto-and-carplay/core/base/base.h"\n', "include goes up a layer"),
    "apps/android-auto-and-carplay/carplay/cross_plugin.c": ('#include "apps/boost-and-torque/reader/reader.h"\n',
                                                         "an app includes another app"),
    "apps/boost-and-torque/x.c": ('#include "apps/boost-and-torque/reader/transport.h"\n',
                                  "private header of another module"),
    "apps/boost-and-torque/y.c": ('#include "apps/android-auto-and-carplay/core/base/clock.h"\n', "an app includes another app"),
    "apps/boost-sport/y.c": ('#include "apps/android-auto-and-carplay/platform/small-file/small-file.h"\n',
                             "an app includes another app"),
    "apps/android-auto-and-carplay/core/audio/source/x.c": ('#include "apps/android-auto-and-carplay/core/video/window/window.h"\n', "core module includes another"),
    "apps/android-auto-and-carplay/core/a/long.c": ("int x;\n" * 151, "file of 151 lines"),
    "apps/android-auto-and-carplay/core/a/wide.c": ("int " + "x" * 120 + ";\n", "line of 125 columns"),
    "apps/android-auto-and-carplay/core/a/func.c": ("void f(void)\n{\n" + "    g();\n" * 49 + "}\n", "function of 51 lines"),
    "apps/android-auto-and-carplay/core/a/block.c": ("// one\n// two\n// three\nint x;\n", "comment longer than 2 lines"),
    "apps/android-auto-and-carplay/core/a/date.c": ("int x;  // since 2026-12-08\n", "date in a comment"),
    "apps/android-auto-and-carplay/core/a/car.c": ("// car-tested on the F11\nint x;\n", "test or request record"),
    "apps/android-auto-and-carplay/core/a/model.c": ("// accepted by iOS 27 on the F07\nint x;\n", "car a change was tried on"),
    "apps/android-auto-and-carplay/core/a/user.c": ("int x;  // (user 2026-11-06) wanted\n", "test or request record"),
    "apps/android-auto-and-carplay/core/a/history.c": ("// previously in nbt_knob\nint x;\n", "history in a comment"),
    "apps/android-auto-and-carplay/core/a/banner.c": ("// --- volume ---\nint x;\n", "decoration in a comment"),
    "apps/android-auto-and-carplay/core/a/arrow.c": ("// turn -> rotary\nint x;\n", "decoration in a comment"),
    "apps/android-auto-and-carplay/core/a/filler.c": ("// simply ensure it is closed\nint x;\n", "filler word"),
    "apps/android-auto-and-carplay/core/a/todo.c": ("// TODO split\nint x;\n", "TODO without an issue number"),
    "apps/android-auto-and-carplay/core/a/ram3.c": ('int x = open("/fs/ram3/nbt-aa-hidden", 0);\n', "/fs/ram3 path outside core/contract"),
    "apps/gauges/page/page.cpp": ('const char* f = "/fs/ram3/g";\n', "/fs/ram3 path outside core/contract"),
    "apps/android-auto-and-carplay/core/a/retell.c": ("/* this function opens the pipe */\nint x;\n", "comment retells the code"),
    "apps/android-auto-and-carplay/runtime/reset/x.c": ('#include "apps/android-auto-and-carplay/android-auto/launch/android_usb.h"\n', "private header of another module"),
    "apps/android-auto-and-carplay/runtime/reset/base.c": ('#include "apps/android-auto-and-carplay/core/base/clock.h"\n', "GPL program includes PolyForm apps/android-auto-and-carplay/core/base"),
    "apps/android-auto-and-carplay/runtime/reset/y.c": ('#include "apps/android-auto-and-carplay/core/supervisor/child.h"\n', "GPL program includes PolyForm apps/android-auto-and-carplay/core/supervisor"),
    "apps/android-auto-and-carplay/runtime/reset/z.c": ('#include "apps/android-auto-and-carplay/core/knob/knob.hpp"\n',
                      "GPL program depends on PolyForm nbt_knob code in core/knob: apps/android-auto-and-carplay/core/knob/knob.hpp"),
    "apps/android-auto-and-carplay/runtime/reset/k.c": ('#include "apps/android-auto-and-carplay/core/knob/kombi_list.hpp"\n',
                      "GPL program depends on PolyForm nbt_knob code in core/knob: apps/android-auto-and-carplay/core/knob/kombi_list.hpp"),
    "apps/android-auto-and-carplay/runtime/knob/z.cpp": ('#include "apps/android-auto-and-carplay/core/knob_extra/x.h"\n', "private header of another module"),
    "apps/android-auto-and-carplay/runtime/cluster/x.cpp": ('#include "apps/android-auto-and-carplay/carplay/knob/tel.hpp"\n', "private header of another module"),
    "apps/android-auto-and-carplay/runtime/cluster/y.cpp": ('#include "apps/android-auto-and-carplay/carplay/knob/tel.hpp"\n',
                          "GPL program includes PolyForm apps/android-auto-and-carplay/carplay/knob"),
    "apps/android-auto-and-carplay/carplay/x.c": ('#include "apps/android-auto-and-carplay/core/supervisor/child.h"\n', "GPL program includes PolyForm apps/android-auto-and-carplay/core/supervisor"),
    "apps/android-auto-and-carplay/runtime/reset/angle.c": ("#include <apps/android-auto-and-carplay/core/base/clock.h>\n", "GPL program includes PolyForm apps/android-auto-and-carplay/core/base"),
    "apps/android-auto-and-carplay/runtime/reset/nospace.c": ('#include"apps/android-auto-and-carplay/core/base/clock.h"\n', "write includes as"),
    "apps/android-auto-and-carplay/runtime/reset/dots.c": ('#include "apps/android-auto-and-carplay/core/contract/../base/clock.h"\n', "GPL program includes PolyForm apps/android-auto-and-carplay/core/base"),
    "apps/android-auto-and-carplay/runtime/reset/up.c": ('#include "apps/android-auto-and-carplay/core/base/../contract/ram3_audio.h"\n', "include with a .. in its path"),
    "apps/android-auto-and-carplay/runtime/reset/parent.c": ("#include <../../core/base/clock.h>\n", "include with a .. in its path"),
    "apps/android-auto-and-carplay/runtime/reset/upper.c": ("#include <Core/base/clock.h>\n", "layer paths are written in lower case"),
    "apps/android-auto-and-carplay/runtime/reset/upper2.c": ('#include "Core/base/clock.h"\n', "layer paths are written in lower case"),
    "apps/android-auto-and-carplay/runtime/reset/gap.c": ('#include/**/"apps/android-auto-and-carplay/core/base/clock.h"\n', "write includes as"),
    "apps/android-auto-and-carplay/runtime/reset/cont.c": ('#include \\\n"apps/android-auto-and-carplay/core/base/clock.h"\n', "write includes as"),
    "apps/android-auto-and-carplay/runtime/reset/dot.c": ("#include <./Core/base/clock.h>\n", "layer paths are written in lower case"),
    "apps/android-auto-and-carplay/runtime/reset/junk.c": ("#include <time.h> /* ok */ junk\n", "write includes as"),
    "apps/android-auto-and-carplay/runtime/reset/bom.c": ('\ufeff#include "apps/android-auto-and-carplay/core/base/clock.h"\n', "GPL program includes PolyForm apps/android-auto-and-carplay/core/base"),
    "apps/android-auto-and-carplay/runtime/reset/macro.c": ("#define HEADER <apps/android-auto-and-carplay/core/base/clock.h>\n#include HEADER\n", "write includes as"),
}


def run(files):
    with tempfile.TemporaryDirectory() as root:
        check_rules.ROOT = Path(root).resolve()
        for name, text in files.items():
            path = check_rules.ROOT / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8")
        return {name: check_rules.check_file(check_rules.ROOT / name) for name in files}


def found_by_folder_walk():
    """A .inc part under a scanned folder is checked like any other source."""
    with tempfile.TemporaryDirectory() as root:
        check_rules.ROOT = Path(root).resolve()
        part = check_rules.ROOT / "apps/android-auto-and-carplay/runtime/reset/part.inc"
        part.parent.mkdir(parents=True)
        part.write_text('#include "apps/android-auto-and-carplay/core/base/clock.h"\n')
        problems = [p for f in check_rules.source_files([check_rules.ROOT / "apps/android-auto-and-carplay/runtime"]) for p in check_rules.check_file(f)]
    return any("apps/android-auto-and-carplay/runtime/reset/part.inc:1: GPL program includes PolyForm apps/android-auto-and-carplay/core/base" in p for p in problems)


def main():
    failed = 0
    if not found_by_folder_walk():
        failed += 1
        print("FAIL folder walk: apps/android-auto-and-carplay/runtime/reset/part.inc not checked")
    for name, problems in run(CLEAN).items():
        if problems:
            failed += 1
            print("FAIL clean %s: %s" % (name, problems))
    for name, problems in run({n: t for n, (t, _) in BROKEN.items()}).items():
        wanted = BROKEN[name][1]
        if not any(wanted in p for p in problems):
            failed += 1
            print("FAIL %s: wanted '%s', got %s" % (name, wanted, problems))
    print("%d cases, %d failed" % (len(CLEAN) + len(BROKEN) + 1, failed))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
