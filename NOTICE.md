# Notices

## This project

NBT-iD4-Apps: custom user interfaces for the BMW NBT head unit (iDrive 4).

Copyright (C) 2026 Kamil Bugla (Kammelleon, <https://github.com/Kammelleon>)

Every file of this repository is licensed under the GNU General Public License version 3 (see
[LICENSE-GPL-3.0.txt](LICENSE-GPL-3.0.txt), `SPDX-License-Identifier: GPL-3.0-only`) with the additional terms
below, except the files listed under [Files from other projects](#files-from-other-projects). A file that carries an
`SPDX-License-Identifier` line is under the license named there.

    This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
    License as published by the Free Software Foundation, version 3.

    This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
    warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
    details.

### Author attribution (GNU GPL version 3 section 7(b))

Any conveyed copy of this program or of a work based on it, in source or object form, must preserve this attribution:

    Based on NBT-iD4-Apps by Kamil Bugla (Kammelleon), https://github.com/Kammelleon

It must appear in the documentation that comes with the work (such as its README or NOTICE file) and in the
Appropriate Legal Notices that the work displays, if it displays any.

### Additional permission (GNU GPL version 3 section 7)

If you modify this program, or any covered work, by linking or combining it with (a) the files of this repository
that are under the PolyForm Noncommercial License 1.0.0, or (b) the libraries of the BMW NBT head unit (its operating
system, its HMI framework and its multimedia and window libraries, and the libraries they use), containing parts
covered by the terms of their own licenses, the licensors of this program grant you additional permission to convey
the resulting work. Corresponding Source for a non-source form of such a combination shall not include the source
code for the parts of the head unit's libraries. The parts under the PolyForm Noncommercial License keep that
license, so a work that contains them may only be used and conveyed for noncommercial purposes.

## Built programs

Engine temperatures (`libEngineTemperatures.so`), its artwork and its installer are GPL-3.0-only.
The page uses CDS directly. It does not link `platform/most-dsi` or ship a reader. Programs linking that
client are subject to the PolyForm Noncommercial 1.0.0 restrictions described below.

The boost reader is built with the MOST and DSI client of NBT-AAD, which is under the PolyForm Noncommercial License
1.0.0, so the reader may only be used and conveyed for noncommercial purposes. The page library
(`libBoostAndTorque.so`) contains only files under the GNU GPL version 3.

The Windows installer app is under the GNU GPL version 3. It carries the app files it installs, the boost reader
among them, as separate programs that keep their own terms, and it bundles Electron and ssh2, both under the MIT
License. A release of the app therefore may only be conveyed for noncommercial purposes as long as it carries the
reader. Its `resources/licenses` folder holds this file and the license texts; the Electron and ssh2 license texts
ship next to them in the app.

## Files from other projects

The license text is in [LICENSE-PolyForm-Noncommercial-1.0.0.md](LICENSE-PolyForm-Noncommercial-1.0.0.md).

- `platform/most-dsi/`, the MOST and DSI client, from NBT-AAD by nanaisu
  (<https://github.com/Sq00ky/Supra-iDrive6-Android-Auto>), unchanged.

  Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)

## BMW

BMW, iDrive and NBT are trademarks of BMW AG. This project is not affiliated with or endorsed by BMW. It contains no
code or files of the head unit; building it needs the head unit's HMI framework libraries, which are not part of
this repository.
