<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the Fault codes app has and what it still needs -->

# Fault codes

Read-only fault memory of the car's control units on the NBT Classic head unit, in the spirit of
[nbtevo-diag](https://github.com/FreZZZeR/nbtevo-diag) for the NBT Evo. It never clears a fault and never writes to a
control unit.

**Status: installable from the Apps Manager, never run on a head unit.** Treat it as untested software on the car.

## How it reads

The reader sends UDS ReadDTCInformation, sub-function 0x02 with status mask 0xFF (`19 02 FF`), to one control unit at
a time through the MOST diagnostic tunnel (FBlock 06, instance F0, function 050), the same path Boost and torque
uses for ReadDataByIdentifier. A reply is `59 02 <availability mask>` and then four bytes per fault: three code bytes
and a status byte. BMW control units use their own 3-byte codes, shown as six hex digits.

| Status bit | Meaning |
|---|---|
| 0x01 | test failed |
| 0x04 | pending |
| 0x08 | confirmed |
| 0x80 | warning lamp requested |

## What is here

| File | What it is |
|---|---|
| `reader/fault_codes.hpp` | the request and the reply decoding |
| `reader/test_fault_codes_host.cpp` | host test of both; runs in `tools/test/run_host_tests.sh` |
| `page/faults.hpp` | the reader's record |
| `page/models.hpp` | the glyph image of each character cell of the fault on show |
| `page/texts.hpp`, `marquee.hpp` | the title of a code from the installed file, and the window of a long title that shows |
| `page/test_faults_host.cpp`, `test_texts_host.cpp` | host tests of those |
| `tools/make_fault_texts.py` | makes the titles file from a local copy of nf-diagnostics' text data |
| `page/record.hpp` | the record's header and the polling of the file |
| `page/fault_codes.hpp` | the screen the Sport page shows |
| `page/test_screen_host.cpp` | host test of the screen reading a record |
| `page/entry.cpp`, `FaultCodes.manifest`, `template.xml` | the plugin, Etch connector 225, the Vehicle information entry |
| `panel/layout.py`, `panel/test_panel.py` | the glyph images, the cell positions and their checks |
| `reader/files.cpp`, `build.py` | the packaged standard reader's files and the build of the page |
| `reader/flight.hpp` | the one outstanding read, its deadline and the wait for a slow control unit |
| `reader/tunnel.cpp` | MOST registration, the tunnel's address, the request and the reply of one read |
| `reader/sweep.hpp`, `record.hpp` | one read per control unit, and the record the page reads |
| `reader/nbt_faults.cpp` | the program: connect, sweep, write the record, exit |
| `installer/` | the Manager's descriptor, file checks and offline tests, as in the other Sport apps |
| `panel/preview.py` | draws `docs/images/fault-codes.png` from the page's own images and sample faults |
| `ram_files.h` | the files in `/fs/ram3` the page and the reader will share |

## Page design

A Sport page draws no text. It places image models and swaps the image of each one, which is how the digits of
the other apps are drawn. The fault list does the same with a grid of character cells:

- **Two screens, one set of cells.** The page starts on an **overview** and a press of the knob opens a unit's
  faults. Both screens use the same 57 models (31 to 87), and the page swaps the two backdrops, so every cell of the
  screen not on show is a blank. iDrive draws the first 60 images of a page: the 57 cells and the 3 toolbar icons.
- **Overview:** one row per control unit, its name and what it answered: `READING...`, `NO ANSWER`, `NO FAULTS` or
  `3 FAULTS` (up to 64). Under the rows one line of text says what is next:

  | Line | When |
  |---|---|
  | Reading the fault memory | a unit has not been heard from and 30 s have not passed |
  | Press to open, turn to change unit | the knob is on a unit that holds faults |
  | Turn the knob to choose a unit | at least one fault, and the knob is on no unit or on one without faults |
  | No faults stored | all three units answered with nothing |
  | No faults in units that answered | some answered with nothing, the others did not answer |
  | No answer from the control units | none answered |

  A unit the record does not mention after 30 s counts as not answering; the reader needs about 25 s at most.
- **Choosing a unit:** the toolbar has one button per unit, DME, EGS and DSC (components 101 to 103, actions 21 to
  23). Turning the knob moves the cursor along them, and the unit under the cursor is lit on the overview (its name
  turns blue with a marker). A press opens that unit's faults; a unit with none stays on the overview. Faults of an
  address with no name cannot be chosen.
- **Fault view:** the faults of the chosen unit only. Each press shows the next one, and after the last the overview
  comes back with the unit still lit. Turning to another unit's button goes back to the overview with that unit lit.
  A unit that loses its faults in a later record also goes back to the overview. The view shows the number out of
  the unit's count (two digits, up to 64), the unit name, the code, the status byte and the title.
- **Cursor reports:** the page learns where the cursor is from the focus event (event 1) of each toolbar button.
  A press tells the page its button by its action, so a press opens the right unit even if no focus event arrives.
- **Glyphs:** one image set, ids from 55001: `0` to `9`, a dash, a blank and `A` to `F`, 30 by 44 pixels.
- **Unit names:** one image per control unit from 55019: `DME`, `EGS` and `DSC`, then `ECU` for an address with no
  name, a blank and the three names lit (55024 to 55026). The names are in `page/units.hpp`, and `panel/layout.py` draws them from it.
- **Status words:** images from 55130 for the rows of the overview: reading, no answer, no faults, a blank, then
  "1 FAULT" to "64 FAULTS".
- **Title:** 36 cells of 16 by 28 pixels, models 45 to 80; the overview's line uses them too, with one image per printable ASCII character from 55030
  (blank first). Anything else shows as `?`. A title longer than the 36 cells waits 2 seconds, moves one
  character every 250 ms and waits 2 seconds at its end.
- **Toolbar icons:** 48 by 48 pixels, images 56010 to 56012, models 28 to 30, one per unit with its name. The
  page passes the knob to `Screen::point()` and `Screen::press()` (`platform/sport-page/visit.cpp`).
- **Data:** the reader writes `RAM3_FAULTS_RECORD` after each unit: a header `T2 <ms>`, a line `U 12 A` (answered) or
  `U 12 N` (did not) per unit it asked, and one line per fault: control unit, code and status byte, in hex. The screen's `expire()` reads it, as Trip and Fuel reads its trip distance, and `select()` fills the cell
  ids. A record that does not parse as a whole leaves the list as it was.
- **Titles:** the installed file `fault_texts` has one line per code, sorted: unit in hex, code in hex and the
  title. The page finds the line by bisection in the file, never loading it, and reads 64 bytes at a time to find
  where a line starts. A title is cut at 399 characters, and a line longer than 512 bytes is not found. A code with no line shows "No
  description for this code".
## Titles

The titles are not in this repository. BMW's diagnostic data is the source, through the text data of
[nf-diagnostics](https://github.com/NBTFoundry/nf-diagnostics) (`data/fault_text/en.sqlite`, about 22 MB), which you
download yourself. `tools/make_fault_texts.py` reads it and writes `build/fault-codes/fault_texts.txt`, which
`build.py` installs. The folder `build/` is not committed.

- **Only agreed titles:** the data has one title per control unit variant and about 40% of the engine codes are
  worded differently on different variants, so a code is kept only when every variant words it the same. The
  engines do not share their codes. About 15,700 of the 35,000 codes of the three units remain.
- **Run:** `python3 apps/fault-codes/tools/make_fault_texts.py en.sqlite`, then `build.py`. Without the file the
  build installs a single placeholder line and every code shows "No description for this code".
- **The previews** in `docs/images/fault-codes*.png` show every screen, from the page's own code, with made-up
  faults and titles. `panel/preview.py` makes them.

## Reader

`nbt_faults` runs once per visit, started by the page. It registers as a MOST client, takes the tunnel's address from
the registry, asks each control unit once and writes the record after every unit that answers. A single read waits
2 seconds, or 5 when the unit answers "response pending" (NRC 0x78). The whole run ends after 60 seconds.

- **Units:** engine (DME, 0x12), transmission (EGS, 0x18) and DSC (0x29). `--ecu HEX`, repeated, replaces them;
  the page shows an address with no name as `ECU`.
- **Skipped, not fatal:** a unit that stays silent, refuses or answers with something else. It is logged to
  `RAM3_FAULTS_READER_LOG`. Only a lost MOST link ends the sweep.
- **When no unit can be asked** (no link, no tunnel) it writes a record in which every unit did not answer. A unit
  that stays silent is marked the same way.
- **Long replies** reach the program already joined: the MOST client puts segments together up to 4096 bytes. The
  record holds 64 faults; further ones are dropped and logged.
- **Exit codes:** 0 done, 2 usage, 3 no link, 4 tunnel 06F0 not in the registry, 5 another reader holds the lock, 6
  record not written. The lock is the one Boost and torque's reader takes, so only one program uses the tunnel.
- **No fault is ever cleared.** The only UDS request it sends is `19 02 FF`.

## What is missing

0. **The knob on the toolbar.** No page in this project has used more than one toolbar button or the focus event of
   a button. That turning the knob moves along the three buttons, that each button reports its focus, and how big
   the head unit draws a toolbar icon are all untried. A press works either way, because each button has its own
   action.

1. **The control units.** Only DME 0x12 is known to answer through this tunnel. EGS 0x18 and DSC 0x29 are the usual
   BMW diagnostic addresses and have not been tried.
2. **Whether the tunnel passes `19 02 FF` at all** and how a long reply looks on it. Run `nbt_faults` on a car and
   read `RAM3_FAULTS_READER_LOG`.
3. **A silent unit and an empty one differ on the page** only as far as the reader can tell: a unit that refuses
   or sends something unexpected shows as "no answer", as does one that is not fitted.
4. **A build of the page and the reader.** `build.py` follows the other apps and needs the QNX toolchain and the
   car's HMI libraries, so it has not run, and the reader's imports have not been checked against the car's
   libraries as Boost and torque's build does. The host tests cover the decoding, the deadline, the sweep, the
   record, the screen and the layout, and `tunnel.cpp` and `nbt_faults.cpp` compile as a syntax check.
5. **The package on a head unit.** The installer's tests run on a pretend head unit, and `tools/test/sport_package.js`
   needs a build. `npm run test:qnx` has no case for this app yet.
6. **A run on real QNX** of every new command, as AGENTS.md requires.

Nothing here has run on a head unit.
