# SPDX-License-Identifier: GPL-3.0-only
# iDrive's own popups around a change: the question before Off, the wait and the reason when nothing came of it
from sport_panel import ET

# popupEvents, and from STATES on their states, in the order of the page's Popup
EVENTS, STATES, TO_CANCEL, COMPONENTS = 50, 53, 56, 600
CANCEL, SWITCH, OK = 42, 43, 44
# models the page fills
WAIT_TITLE, REASON_TITLE, REASON = 223, 224, 225
TEXTS = ("Switch xDrive off?", "Stability control may be", "reduced and a warning", "may appear.",
         "Cancel", "Switch off", "Please wait.", "OK")


def element(parent, tag, **attrs):
    return ET.SubElement(parent, tag, {key: str(value) for key, value in attrs.items()})


# text: the model of each entry of TEXTS
def add_popups(tree, text):
    app = tree.find("pluginApp")
    for model in (WAIT_TITLE, REASON_TITLE, REASON):
        element(app.find("models"), "raDataModel", id=model)
    for action in (CANCEL, SWITCH, OK):
        element(app.find("actions"), "raAction", id=action)
    question, first, second, third, cancel, switch, wait, ok = (text(entry) for entry in TEXTS)
    # title, lines and buttons; the knob starts on the first button
    popups = ((question, (first, second, third), ((CANCEL, cancel), (SWITCH, switch))),
              (WAIT_TITLE, (wait,), ()),
              (REASON_TITLE, (REASON,), ((OK, ok),)))
    component = COMPONENTS
    for i, (title, lines, buttons) in enumerate(popups):
        element(app.find("events"), "popupEvent", id=EVENTS + i, priority=3, target=STATES + i)
        state = element(app.find("hmiStates"), "popupHmiState", id=STATES + i, textModel=title)
        components = element(state, "components")
        for line in lines:
            label = element(components, "label", id=component, model=line)
            # a disabled label is grey, so only what can be chosen is white; the knob passes over it
            props = element(label, "properties")
            for key in (1, 2):
                element(props, "property", id=key, value="false")
            component += 1
        for action, model in buttons:
            if action == CANCEL:
                element(app.find("events"), "focusEvent", id=TO_CANCEL, target=component)
            element(components, "button", id=component, action=action, model=model)
            component += 1
