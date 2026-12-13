// SPDX-License-Identifier: GPL-3.0-only
// the disclaimer every user accepts once on this PC before the Apps Manager can be used
(function (root) {
  const SECTIONS = [
    ['Unofficial, experimental project', 'myNBT – iDrive 4 Apps is an independent, non-commercial hobby project. It is ' +
      'not affiliated with, authorised by, sponsored by or endorsed by BMW AG, Harman, Apple Inc. or Google LLC. BMW, ' +
      'iDrive, CarPlay and Android Auto are trademarks of their respective owners. References to these names identify ' +
      'the systems with which the project is intended to interact and do not imply official approval.'],
    ['', 'For the purposes of this notice, "Software" includes the project\'s source code, binaries, installers, ' +
      'scripts, configuration files and accompanying documentation.'],
    ['No warranty', 'To the maximum extent permitted by applicable law, the Software is provided "AS IS" and "AS ' +
      'AVAILABLE", without warranties or conditions of any kind, whether express, implied or statutory, including ' +
      'merchantability, fitness for a particular purpose and non-infringement. No assurance is given that the Software ' +
      'is error-free, secure, reliable or compatible with any particular vehicle, head unit, firmware version, phone or ' +
      'other equipment, or that it will remain compatible after updates.'],
    ['Installation and use at your own risk', 'Obtaining root access and installing, updating, configuring or removing ' +
      'the Software may modify the head unit beyond its original configuration. These modifications may cause ' +
      'instability, crashes, loss of functionality, data loss, security vulnerabilities or permanent damage, including ' +
      'an inoperable ("bricked") head unit. They may also interfere with other vehicle functions, including the ' +
      'reversing camera, park distance control, displays and audible alerts.'],
    ['', 'Diagnosis, recovery, reprogramming, repair or replacement may require specialist assistance and involve ' +
      'substantial costs. Modifications may also affect manufacturer warranty coverage or eligibility for ' +
      'manufacturer-supported service, subject to applicable law and the relevant warranty terms.'],
    ['', 'You are responsible for deciding whether to install and use the Software and for taking appropriate ' +
      'precautions for your particular setup, including backups where available. Installation and use are at your own ' +
      'risk to the extent permitted by applicable law.'],
    ['Limitation of liability', 'Subject to the mandatory legal protections below and to the maximum extent permitted ' +
      'by applicable law, the authors, maintainers, contributors and copyright holders of this project and its upstream ' +
      'components shall not be liable to you for any claim, damage, loss or expense arising out of or relating to the ' +
      'Software, its installation, updating, configuration, removal, use or inability to be used, or reliance on its ' +
      'documentation.'],
    ['', 'This limitation includes direct, indirect, incidental, special and consequential losses; damage to a vehicle, ' +
      'head unit, phone or other property; diagnosis, recovery, repair, replacement, reprogramming and towing costs; ' +
      'loss of use; and loss or corruption of data. It applies regardless of the legal basis of the claim, including ' +
      'contract, tort (including negligence) or otherwise, even if the possibility of such damage has been advised.'],
    ['Safety guidance', 'Perform installation, updates, configuration and initial testing only while the vehicle is ' +
      'safely parked. Camera images, displays and parking alerts may be unavailable, delayed or incorrect. Never rely ' +
      'solely on them: check your surroundings directly and use appropriate precautions when manoeuvring. Do not operate ' +
      'your phone or configure the Software while driving. If a modification affects safe vehicle operation, have the ' +
      'problem addressed before driving.'],
    ['Legal compliance and third-party terms', 'You are responsible for ensuring that your installation and use comply ' +
      'with applicable laws and any third-party terms that apply to you. This notice does not grant permission to use ' +
      'third-party proprietary software, services or trademarks beyond the rights otherwise available to you.'],
    ['No commitment to support', 'Unless required by applicable law or expressly agreed in writing, no author, ' +
      'maintainer or contributor undertakes to provide support, maintenance, security fixes, bug fixes, updates or ' +
      'continued compatibility.'],
    ['Mandatory legal protections', 'Nothing in this notice excludes or limits liability for fraud or intentional ' +
      'misconduct, or any other liability that cannot lawfully be excluded or limited. This includes liability for ' +
      'gross negligence or death or personal injury where applicable law prohibits its exclusion or limitation. Nothing ' +
      'in this notice waives any non-waivable statutory rights.'],
    ['Applicable licences', 'The Software and its components remain subject to their respective licences and ' +
      'third-party notices. This notice supplements those licences; it does not replace them or impose additional ' +
      'restrictions on the rights they grant. If there is a conflict, the applicable licence governs the relevant ' +
      'component.'],
  ];

  const CHECKS = [
    'I have read and understood this disclaimer.',
    'I understand that this is unofficial, experimental software that can make my head unit unstable or inoperable ' +
      'and can affect the reversing camera, parking sensors and other vehicle functions.',
    'I install and use it at my own risk and accept the limitation of liability above, to the extent the law allows.',
    'I will install, configure and test it only while the vehicle is safely parked.',
  ];

  function fill(text, checks) {
    for (const [title, body] of SECTIONS) {
      const paragraph = document.createElement('p');
      if (title) {
        const strong = document.createElement('strong');
        strong.textContent = title + '. ';
        paragraph.append(strong);
      }
      paragraph.append(body);
      text.append(paragraph);
    }
    return CHECKS.map(label => {
      const row = document.createElement('label');
      const box = document.createElement('input');
      box.type = 'checkbox';
      row.append(box, ' ' + label);
      checks.append(row);
      return box;
    });
  }

  // resolves once every box is ticked and I agree is pressed; Quit closes the window
  function askOnce(dialog, accept) {
    const boxes = fill(dialog.querySelector('.disclaimer-text'), dialog.querySelector('.disclaimer-checks'));
    const agree = dialog.querySelector('#disclaimer-agree');
    const update = () => { agree.disabled = !boxes.every(box => box.checked); };
    for (const box of boxes) box.addEventListener('change', update);
    dialog.addEventListener('cancel', event => event.preventDefault());
    dialog.querySelector('#disclaimer-quit').addEventListener('click', () => window.close());
    update();
    dialog.showModal();
    dialog.querySelector('.disclaimer-text').focus();
    return new Promise(resolve => agree.addEventListener('click', async () => {
      agree.disabled = true;
      try {
        await accept(boxes.length);
        dialog.close();
        resolve();
      } catch (error) {
        update();
        dialog.querySelector('.disclaimer-error').textContent = error.message;
      }
    }));
  }

  root.disclaimer = { askOnce, CHECK_COUNT: CHECKS.length };
})(this);
