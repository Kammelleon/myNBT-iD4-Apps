# SPDX-License-Identifier: GPL-3.0-only
"""Generate the Classic iDrive layout for the temperature page."""
from pathlib import Path
import xml.etree.ElementTree as ET

from bar_images import WIDTH, HEIGHT

TITLE = "Engine temperatures"
TICKS = range(0, 161, 20)
TEXTS = [TITLE, "Coolant", "Engine oil", *(str(n) for n in TICKS)]


def write(output):
    root = ET.Element("pluginApps")
    app = ET.SubElement(root, "pluginApp", applicationType="Multimedia", applicationWeight="201", text=TITLE)
    ET.SubElement(app, "entryButton", id="1", action="2", model="3")
    actions = ET.SubElement(app, "actions")
    ET.SubElement(actions, "hmiAction", id="2", target="10", targetModel="5")
    models = ET.SubElement(app, "models")
    ET.SubElement(models, "textIdModel", id="3", textId="1", preinst="false")
    ET.SubElement(models, "raIntModel", id="5", value="10")
    for idx, text in enumerate(TEXTS[1:], 2):
        ET.SubElement(models, "textIdModel", id=str(50 + idx), textId=str(idx))
    ET.SubElement(ET.SubElement(app, "events"), "focusEvent", id="20", target="10")
    states = ET.SubElement(app, "hmiStates")
    state = ET.SubElement(states, "hmiState", id="10", textModel="3", text=TITLE)
    ET.SubElement(ET.SubElement(state, "properties"), "property", id="24", value="3")
    components = ET.SubElement(state, "components")

    def widget(kind, model, x, y, w, h, text=None, enabled=True):
        node = ET.SubElement(components, kind, id=str(100 + len(components)), model=str(model))
        if text:
            node.set("text", text)
        props = ET.SubElement(node, "properties")
        for key, value in ((1, "true" if enabled else "false"), (2, "false"), (3, "true"),
                           (39, 0), (9, w), (10, h), (20, x), (21, y)):
            ET.SubElement(props, "property", id=str(key), value=str(value))

    for row, y in enumerate((22, 211)):
        model = 31 + 2 * row
        base = 56000 + 200 * row
        ET.SubElement(models, "imageIdModel", id=str(model), imageId=str(base))
        ET.SubElement(models, "imageIdModel", id=str(41 + row), imageId=str(base + 162))
        ET.SubElement(models, "raDataModel", id=str(model + 1))
        widget("image", 41 + row, 124, y, 58, 42)
        widget("label", 52 + row, 174, y, 320, 42, TEXTS[1 + row])
        widget("label", model + 1, 802, y, 190, 42, "--")
        widget("image", model, 114, y + 46, WIDTH, HEIGHT)
        for i, n in enumerate(TICKS):
            # Classic insets text by 16 pixels
            widget("label", 54 + i, 124 + n * 5 - 16 - len(str(n)) * 10, y + 116,
                   120, 42, str(n), False)
        status = 70 + 3 * row
        widget("label", status, 174, y + 148, 180, 34, "--")
        widget("label", status + 1, 345, y + 148, 246, 34)
        widget("label", status + 2, 591, y + 148, 400, 34)
    for model in range(70, 77):
        ET.SubElement(models, "raDataModel", id=str(model))
    widget("label", 76, 392, 22, 410, 42)
    ET.indent(root, space="  ")
    body = ET.tostring(root, encoding="unicode").replace(" />", "/>")
    header = '<?xml version="1.0" encoding="UTF-8"?>\n<!-- SPDX-License-Identifier: GPL-3.0-only -->\n'
    output.write_bytes((header + body + "\n").encode("utf-8"))


if __name__ == "__main__":
    write(Path(__file__).with_name("EngineTemperatures.xml"))
