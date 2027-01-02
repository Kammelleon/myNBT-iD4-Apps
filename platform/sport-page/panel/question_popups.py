# SPDX-License-Identifier: GPL-3.0-only
# iDrive's own popups around one request: the question, the wait and the reason when it came to something
from sport_panel import ET

# popupEvents, and from STATES on their states, in the order of the page's Popup
EVENTS, STATES, TO_CANCEL, COMPONENTS = 50, 53, 56, 600
CANCEL, CONFIRM, OK = 42, 43, 44


def element(parent, tag, **attrs):
    return ET.SubElement(parent, tag, {key: str(value) for key, value in attrs.items()})


# text: the model of the title, three lines, Cancel, confirm, wait and OK; filled: the models the page fills with the
# wait's title, the reason's title and the reason. base: added to all ids above, clear of the page's own
def add_popups(tree, text, filled, base=0):
    app = tree.find("pluginApp")
    for model in filled:
        element(app.find("models"), "raDataModel", id=model)
    for action in (CANCEL, CONFIRM, OK):
        element(app.find("actions"), "raAction", id=base + action)
    question, first, second, third, cancel, confirm, wait, ok = text
    wait_title, reason_title, reason = filled
    # title, lines and buttons; the knob starts on the first button
    popups = ((question, (first, second, third), ((CANCEL, cancel), (CONFIRM, confirm))),
              (wait_title, (wait,), ()),
              (reason_title, (reason,), ((OK, ok),)))
    component = base + COMPONENTS
    for i, (title, lines, buttons) in enumerate(popups):
        element(app.find("events"), "popupEvent", id=base + EVENTS + i, priority=3, target=base + STATES + i)
        state = element(app.find("hmiStates"), "popupHmiState", id=base + STATES + i, textModel=title)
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
                element(app.find("events"), "focusEvent", id=base + TO_CANCEL, target=component)
            element(components, "button", id=component, action=base + action, model=model)
            component += 1
