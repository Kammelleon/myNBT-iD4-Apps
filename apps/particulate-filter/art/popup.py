# SPDX-License-Identifier: GPL-3.0-only
# adds the regeneration popup of notify/popup.hpp to the page's iDrive description
import xml.etree.ElementTree as ET

# ids as in notify/popup.hpp, then the button and the two lines' components
TITLE, FIRST, SECOND, BUTTON_TEXT, STATE, EVENT, DISMISS, BUTTON, LABELS = 801, 802, 803, 804, 805, 806, 807, 808, 809


def add_popup(root):
    app = root.find("pluginApp")
    models = app.find("models")
    for model in (TITLE, FIRST, SECOND, BUTTON_TEXT):
        ET.SubElement(models, "raDataModel", id=str(model))
    ET.SubElement(app.find("actions"), "raAction", id=str(DISMISS))
    ET.SubElement(app.find("events"), "popupEvent", id=str(EVENT), priority="3", target=str(STATE))
    popup = ET.SubElement(app.find("hmiStates"), "popupHmiState", id=str(STATE), textModel=str(TITLE))
    components = ET.SubElement(popup, "components")
    for label, model in enumerate((FIRST, SECOND), LABELS):
        line = ET.SubElement(components, "label", id=str(label), model=str(model))
        ET.SubElement(ET.SubElement(line, "properties"), "property", id="2", value="false")
    ET.SubElement(components, "button", id=str(BUTTON), action=str(DISMISS), model=str(BUTTON_TEXT))
