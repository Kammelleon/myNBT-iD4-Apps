"""Finds the include lines of a source file and checks their spelling, direction and licence.

SPDX-License-Identifier: GPL-3.0-only
"""
import posixpath
import re
from pathlib import Path

LAYERS = ["runtime", "apps", "core", "platform"]
FOREIGN = ["platform/most-dsi/", "apps/android-auto-and-carplay/android-auto/session/", "third_party/"]
# GPL-3.0-only programs may not include core's PolyForm-Noncommercial-1.0.0 folders (see their README.md);
# apps/android-auto-and-carplay/carplay/launch/ and apps/android-auto-and-carplay/carplay/knob/ are PolyForm parts inside the GPL app folder
SHARED_CORE = ["core/base", "core/contract", "core/knob", "core/supervisor"]
# shared by every iDrive page app: the framework declarations, the startup guard and the page log
SHARED_PLATFORM = ["platform/idrive"]
POLYFORM_CORE = ["core/base/", "core/knob/", "core/supervisor/"]
POLYFORM_IN_GPL = ["apps/android-auto-and-carplay/carplay/knob/", "apps/android-auto-and-carplay/carplay/launch/"]
GPL_PROGRAMS = ["runtime/decoder/", "apps/android-auto-and-carplay/carplay/", "runtime/reset/", "runtime/hmi-loader/", "runtime/cluster/",
                "apps/boost-and-torque/reader/"]
INCLUDE = re.compile(r'^\s*#\s*include\s+(?:"([^"]+)"|<([^>]+)>)')
DIRECTIVE = re.compile(r"^\s*#\s*include\b")


def layer_of(rel):
    parts = rel.split("/")
    return parts[0] if parts[0] in LAYERS else None


def module_of(rel):
    parts = rel.split("/")
    return "/".join(parts[:-1])


def without_comments(line, in_block):
    """The line with its comments blanked, and whether a block comment is still open at its end."""
    code, at, quote = [], 0, None
    while at < len(line):
        two = line[at:at + 2]
        if in_block:
            in_block, at = (False, at + 2) if two == "*/" else (True, at + 1)
            code.append(" ")
            continue
        if quote:
            code.append(line[at:at + 2] if two[0] == "\\" else line[at])
            quote = None if line[at] == quote else quote
            at += 2 if two[0] == "\\" else 1
        elif two == "//":
            break
        elif two == "/*":
            in_block, at = True, at + 2
            code.append(" ")
        else:
            quote = line[at] if line[at] in "\"'" else None
            code.append(line[at])
            at += 1
    return "".join(code), in_block


def include_lines(lines):
    """Yields (line number, target or None) for every include directive outside a comment; None = a spelling the
    check cannot classify."""
    in_block, continued = False, False
    for n, line in enumerate(lines, 1):
        code, in_block_after = without_comments(line, in_block)
        if DIRECTIVE.match(code) or (continued and DIRECTIVE.match(line)):
            match = None if in_block or continued else INCLUDE.match(line)
            if match and without_comments(line[match.end():], False)[0].strip():
                match = None
            yield n, (match.group(1) or match.group(2), bool(match.group(1))) if match else None
        in_block, continued = in_block_after, line.endswith("\\")


def check_include_spelling(rel, found, report):
    if found is None:
        return report('write includes as #include "path" or #include <path>')
    target, quoted = found
    if ".." in target.split("/"):
        report("include with a .. in its path: %s" % target)
    first = posixpath.normpath(target).split("/")[0]
    if first.lower() in LAYERS and first not in LAYERS:
        report("layer paths are written in lower case: %s" % target)
    target = posixpath.normpath(target)
    if layer_of(rel) and (quoted or layer_of(target)):
        check_include(rel, target, report)


def check_include(rel, target, report):
    if "/" not in target:
        return report("include without the full path: %s" % target)
    own, other = layer_of(rel), layer_of(target)
    if other is None:
        return None if target.startswith("third_party/") else report("include outside the layers: %s" % target)
    if LAYERS.index(other) < LAYERS.index(own):
        report("include goes up a layer: %s" % target)
    if any(rel.startswith(g) for g in GPL_PROGRAMS) and not any(rel.startswith(p) for p in POLYFORM_IN_GPL):
        for prefix in POLYFORM_CORE + POLYFORM_IN_GPL:
            if target.startswith(prefix):
                if prefix == "core/knob/":
                    report("GPL program depends on PolyForm nbt_knob code in core/knob: %s" % target)
                else:
                    report("GPL program includes PolyForm %s: %s" % (prefix.rstrip("/"), target))
    if own == other == "apps" and rel.split("/")[1] != target.split("/")[1]:
        report("an app includes another app: %s" % target)
    folder = module_of(target)
    outside = not module_of(rel).startswith(folder)
    shared = (any(folder == s or folder.startswith(s + "/") for s in SHARED_CORE + SHARED_PLATFORM)
              or any(target.startswith(f) for f in FOREIGN))
    app_parts = module_of(rel).split("/")
    # a phone app sits one folder deeper, under apps/android-auto-and-carplay
    plugin_part = folder.split("/")[3 if folder.startswith("apps/android-auto-and-carplay/") else 2:]
    app_interface = (
        own == "runtime" and other == "apps" and len(app_parts) > 1
        and (plugin_part == [app_parts[1]] or (app_parts[1] == "supervisor" and plugin_part == ["launch"]))
    )
    if outside and not shared and not app_interface and Path(target).stem != folder.split("/")[-1]:
        report("private header of another module: %s" % target)
    if own == other == "core" and outside and not shared:
        if folder.split("/")[1] != rel.split("/")[1]:
            report("core module includes another core module: %s" % target)
