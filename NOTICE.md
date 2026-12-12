# Notices

## This project

NBT-iD4-Plugins: custom user interfaces for the BMW NBT head unit (iDrive 4).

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

    Based on NBT-iD4-Plugins by Kamil Bugla (Kammelleon), https://github.com/Kammelleon

It must appear in the documentation that comes with the work (such as its README or NOTICE file) and in the
Appropriate Legal Notices that the work displays, if it displays any.

### Additional permission (GNU GPL version 3 section 7)

If you modify this program, or any covered work, by linking or combining it with (a) the files of this repository
that are under the PolyForm Noncommercial License 1.0.0, NBT-AAD (<https://github.com/Sq00ky/Supra-iDrive6-Android-Auto>)
or NBT-CarPlay (<https://github.com/Kammelleon/NBT-CarPlay>), or (b) the libraries of the BMW NBT head unit (its
operating system, its HMI framework and its multimedia and window libraries, and the libraries they use), containing
parts covered by the terms of their own licenses, the licensors of this program grant you additional permission to
convey the resulting work. Corresponding Source for a non-source form of such a combination shall not include the
source code for the parts of the head unit's libraries. The parts under the PolyForm Noncommercial License keep that
license, so a work that contains them may only be used and conveyed for noncommercial purposes.

## Built programs

`libBoostAndTorque.so` contains `plugins/boost-and-torque/page/framework.hpp` and `nbt_boost` contains the MOST and
DSI client of NBT-AAD; both files are under the PolyForm Noncommercial License 1.0.0. These programs may therefore
only be used and conveyed for noncommercial purposes.

## Files from other projects

### Under the GNU General Public License version 3

- `installer/nbt_aa_installer.py`, the base installer the plugin installers build on, unchanged from NBT-CarPlay.
  Copyright (C) 2026 JayJay3071 and the NBT Android Auto contributors. It carries the additional permission of
  NBT-CarPlay's NOTICE.md (linking or combining with the PolyForm files of NBT-CarPlay, NBT-AAD and the head unit's
  libraries).
- `tools/build/build_qnx.py`, the toolchain part of NBT-CarPlay's `tools/build/build_qnx.py`, unchanged.
  Copyright (C) 2026 Valentin Radu. It carries his additional permission for linking or combining with the libraries
  of the BMW NBT head unit.
- `core/contract/`, the names of the files in `/fs/ram3` shared with NBT-CarPlay, from NBT-CarPlay.

### Under the PolyForm Noncommercial License 1.0.0

The license text is in [LICENSE-PolyForm-Noncommercial-1.0.0.md](LICENSE-PolyForm-Noncommercial-1.0.0.md).

- `platform/most-dsi/`, the MOST and DSI client, from NBT-AAD by nanaisu
  (<https://github.com/Sq00ky/Supra-iDrive6-Android-Auto>) through NBT-CarPlay, unchanged.

  Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)

- `plugins/boost-and-torque/page/framework.hpp`, declarations of the HMI framework classes, based on the iDrive
  plugin of NBT-CarPlay (Valentin Radu's fork of JayJay3071's nbt-android-auto).

  Required Notice: Copyright (c) 2026 the NBT Android Auto contributors

  Required Notice: Copyright (c) 2026 Valentin Radu <valentin.radu@valinet.ro>

  Required Notice: Copyright (c) 2026 JayJay3071 and the NBT Android Auto contributors

## BMW

BMW, iDrive and NBT are trademarks of BMW AG. This project is not affiliated with or endorsed by BMW. It contains no
code or files of the head unit; building it needs the head unit's HMI framework libraries, which are not part of
this repository.
