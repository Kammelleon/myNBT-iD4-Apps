// SPDX-License-Identifier: GPL-3.0-only
// offers to save the record of the original SSH state outside the app, and adds a saved one again
function phoneRecords({ api, invoke, screens }) {
  async function save() {
    const { error } = await invoke('record-save');
    if (error) screens.say(error);
  }

  async function add(files) {
    const lines = [];
    for (const file of files) {
      const { value, error } = await invoke('record-add', await file.text());
      lines.push(file.name + ': ' + (error ?? 'added for the car with the VIN ending in ' + value.vinEnd + '.'));
    }
    if (lines.length) screens.say(lines.join('\n'));
  }

  async function unlockSsh(options) {
    const result = await api.unlockSsh(options);
    if (!result.alreadyOpen) screens.offer().then(yes => yes && save());
    return result;
  }
  return { add, api: { ...api, unlockSsh }, save };
}

globalThis.phoneRecords = phoneRecords;

if (globalThis.phoneDialog) {
  const { dialog, element } = window.phoneDialog;
  const PRIVATE = 'The file holds the full VIN of your car. Keep it to yourself.';
  const WHY = 'Close SSH needs the record to bring back the original state. It is deleted together with the app.';
  const screens = {
    offer: () => dialog('record-offer', 'Save the SSH record', [element('p', WHY),
      element('p', PRIVATE, 'ssh-note-warning')], [['Later', false], ['Save record', true, 'primary']]).answer,
    say: text => dialog('record-result', 'SSH record', [element('p', text)], [['OK', true, 'primary']]),
  };
  const { ipcRenderer } = window.phoneBridge.require();
  const records = phoneRecords({ api: window.installer, screens,
    invoke: (name, args) => ipcRenderer.invoke('phone:' + name, args) });
  window.installer = records.api;

  function button(text, action) {
    const made = element('button', text);
    made.type = 'button';
    made.addEventListener('click', action);
    return made;
  }

  const chooser = element('input', '');
  Object.assign(chooser, { type: 'file', accept: '.json,application/json', multiple: true, hidden: true });
  chooser.addEventListener('change', async () => {
    await records.add([...chooser.files]);
    chooser.value = '';
  });
  const drawer = element('details', '', 'drawer');
  drawer.id = 'records';
  drawer.append(element('summary', 'SSH record'), element('p', WHY + ' ' + PRIVATE),
    button('Save record', records.save), button('Add a saved record', () => chooser.click()), chooser);
  document.getElementById('log-panel').after(drawer);
}
