// SPDX-License-Identifier: GPL-3.0-only
// draws an example of the question that iOS asks about the local network, so that people know it when it comes
{
  const { element } = window.phoneDialog;
  const TITLE = 'Allow “myNBT Apps” to find devices on local networks?';
  const REASON = 'Finds the head unit of your car on the ENET adapter and connects to it.';

  window.iosQuestion = () => {
    const box = element('div', '', 'ios-question');
    const answers = element('div', '', 'ios-answers');
    answers.append(element('span', 'Don’t Allow'), element('span', 'Allow', 'ios-allow'));
    box.append(element('strong', TITLE), element('p', REASON), answers);
    const figure = element('figure', '', 'ios-example');
    figure.append(element('figcaption', 'Example: iOS asks you this next. Choose Allow.'), box);
    return figure;
  };
}
