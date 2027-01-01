// SPDX-License-Identifier: GPL-3.0-only
// builds the phone's own dialogs in the look of the Manager's
{
  function element(name, text, className = '') {
    const made = document.createElement(name);
    made.textContent = text;
    made.className = className;
    return made;
  }

  // buttons: [text, answer, class]; the first one is also the answer of a closed dialog
  function dialog(id, title, parts, buttons) {
    const box = element('dialog', '', 'disclaimer ssh-note');
    box.id = id;
    const heading = element('h2', title);
    heading.id = id + '-title';
    box.setAttribute('aria-labelledby', heading.id);
    const row = element('div', '', 'disclaimer-buttons');
    const { promise, resolve } = Promise.withResolvers();
    for (const [text, answer, className] of buttons) {
      const button = element('button', text, className);
      button.type = 'button';
      button.addEventListener('click', () => typeof answer === 'function' ? answer() : close(answer));
      row.append(button);
    }
    function close(answer) {
      box.close();
      box.remove();
      resolve(answer);
    }
    box.addEventListener('cancel', event => {
      event.preventDefault();
      if (typeof buttons[0][1] !== 'function') close(buttons[0][1]);
    });
    box.append(heading, ...parts, row);
    document.body.append(box);
    box.showModal();
    return { answer: promise, close };
  }

  function list(steps) {
    const made = document.createElement('ol');
    made.append(...steps.map(text => element('li', text)));
    return made;
  }

  window.phoneDialog = { dialog, element, list };
}
