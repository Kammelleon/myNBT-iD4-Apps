# SPDX-License-Identifier: GPL-3.0-only
# the looks an app comes in. Each is a folder of the app with its layout.py and models, and each build holds one of them.
import sys

STYLES = ("basic", "gauges", "bars", "classic")


def add_argument(parser, app):
    found = [style for style in STYLES if (app / style / "layout.py").exists()]
    parser.add_argument("--style", choices=found, default=found[0])


# the first style of an app is built into page, another one into page-<style>
def folder(app, style):
    first = next(found for found in STYLES if (app / found / "layout.py").exists())
    return "page" if style == first else "page-" + style


# the Panel of that style and the flag that gives the page its models
def panel(app, style):
    sys.path.insert(0, str(app / style))
    from layout import Panel
    return Panel(), "-DSTYLE_" + style.upper()
