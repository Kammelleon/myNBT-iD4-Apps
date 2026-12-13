# SPDX-License-Identifier: GPL-3.0-only
# generate native iDrive fault memory screens
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

TITLE = "Fault memory"
HOME, UNIT, CONFIRM, RESULT, DETAIL = 100, 110, 130, 132, 200
DETAIL_ACTION, DETAIL_COMBINED, CLEAR_ACTION = 400, 420, 480
LIMIT, PAGE_SIZE, PAGES = 64, 15, 5
NAMES = ("Engine electronics", "Head unit")
TEXTS = [TITLE, *NAMES, "Read fault memory", "Read again", "Clear fault memory ...",
         "Clear fault memory and freeze-frame data?", "This cannot be undone.", "A fault still present comes back.",
         "Cancel", "Clear now", "Back to unit"]
BOOL_PROPERTIES = {"enabled": "1", "selectable": "2", "visible": "3"}


def element(parent, tag, **attrs):
    return ET.SubElement(parent, tag, {key: str(value) for key, value in attrs.items()})


def properties(node, **values):
    props = element(node, "properties")
    for name, value in values.items():
        element(props, "property", id=BOOL_PROPERTIES[name], value=str(value).lower())


def target(state):
    return 500 + state


class Layout:
    def __init__(self):
        self.root = ET.Element("pluginApps")
        app = element(self.root, "pluginApp", applicationType="Multimedia", applicationWeight=203, text=TITLE)
        element(app, "entryButton", id=1, action=target(HOME), model=3)
        self.actions = element(app, "actions")
        self.models = element(app, "models")
        for index in range(len(TEXTS)):
            element(self.models, "textIdModel", id=index + 3, textId=index + 1, preinst="false")
        element(self.actions, "raAction", id=475)
        again = element(element(self.actions, "combinedAction", id=477), "actions")
        element(again, "raAction", id=476)
        element(again, "hmiAction", id=478, target=HOME)
        for slot in range(PAGE_SIZE):
            actions = element(element(self.actions, "combinedAction", id=DETAIL_COMBINED + slot), "actions")
            element(actions, "raAction", id=DETAIL_ACTION + slot)
            element(actions, "hmiAction", id=440 + slot, target=DETAIL)
        self.events = element(app, "events")
        self.states = element(app, "hmiStates")

    def state(self, state, title, parent=None):
        element(self.actions, "hmiAction", id=target(state), target=state)
        element(self.events, "focusEvent", id=9000 + state, target=state)
        node = element(self.states, "hmiState", id=state, textModel=TEXTS.index(title) + 3, text=title)
        if parent is not None:
            node.set("parentId", str(parent))
        return state, element(node, "components")

    def row(self, screen, slot, text="", action=None, hidden=False):
        state, rows = screen
        component = 1000 + state * 24 + slot
        model = TEXTS.index(text) + 3 if text else component + 10000
        if not text:
            element(self.models, "raDataModel", id=model)
        tag = "button" if action is not None else "label"
        widget = element(rows, tag, id=component, model=model, text=text)
        if action is not None:
            widget.set("action", str(action))
        if hidden:
            properties(widget, enabled=False, visible=False, **({"selectable": False} if action is None else {}))
        elif action is None:
            properties(widget, selectable=False)

    def home(self):
        screen = self.state(HOME, TITLE)
        self.row(screen, 0, "Read fault memory", 475)
        self.row(screen, 3, hidden=True)
        for unit in range(len(NAMES)):
            self.row(screen, unit + 1, action=target(UNIT + unit * PAGES), hidden=True)

    def unit(self, unit, page):
        base = UNIT + unit * PAGES
        state = base + page
        screen = self.state(state, NAMES[unit], state - 1 if page else HOME)
        self.row(screen, 19)
        for index in range(page * PAGE_SIZE, min((page + 1) * PAGE_SIZE, LIMIT)):
            slot = index % PAGE_SIZE
            self.row(screen, slot, action=DETAIL_COMBINED + slot, hidden=True)
        self.row(screen, 15, hidden=True)
        if page + 1 < PAGES:
            self.row(screen, 16, action=target(state + 1), hidden=True)
        self.row(screen, 17, "Read again", 477)
        self.row(screen, 18, "Clear fault memory ...", target(CONFIRM + unit))

    def detail(self):
        # leave the parent unset so Back follows iDrive history to the originating list
        screen = self.state(DETAIL, TITLE)
        for slot in range(10):
            self.row(screen, slot, hidden=slot >= 2)

    def clear(self, unit, title):
        state = CONFIRM + unit
        unit_page = UNIT + unit * PAGES
        screen = self.state(state, title, unit_page)
        self.row(screen, 0, "Clear fault memory and freeze-frame data?")
        self.row(screen, 1, title)
        self.row(screen, 2, "This cannot be undone.")
        self.row(screen, 3, "A fault still present comes back.")
        self.row(screen, 4, "Cancel", target(unit_page))
        combined = 490 + unit
        action = element(self.actions, "combinedAction", id=combined)
        actions = element(action, "actions")
        element(actions, "raAction", id=CLEAR_ACTION + unit)
        element(actions, "hmiAction", id=495 + unit, target=RESULT + unit)
        self.row(screen, 5, "Clear now", combined)
        result = self.state(RESULT + unit, title, unit_page)
        self.row(result, 0)
        self.row(result, 1, hidden=True)
        self.row(result, 2, "Back to unit", target(unit_page))


def write(output):
    layout = Layout()
    layout.home()
    for unit, name in enumerate(NAMES):
        for page in range(PAGES):
            layout.unit(unit, page)
        layout.clear(unit, name)
    layout.detail()
    ET.indent(layout.root, space="  ")
    header = '<?xml version="1.0" encoding="UTF-8"?>\n<!-- SPDX-License-Identifier: GPL-3.0-only -->\n'
    header += "<!-- native fault memory screens -->\n"
    body = ET.tostring(layout.root, encoding="unicode").replace(" />", "/>")
    output.write_bytes((header + body + "\n").encode("utf-8"))


if __name__ == "__main__":
    write(Path(sys.argv[1]))
