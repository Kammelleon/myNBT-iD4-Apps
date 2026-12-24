<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- how the readers get values from control units that refuse a plain read -->

# Temporary list

The DDE7 diesels (D70BX7A0, D72N47A0, D73N57A0, D73N57E0 and D75BX7A0) answer `22 <DID>` with `7F 22 31`. They give a
value only through a list that the asking program fills first, the way BMW's own diagnostic jobs read them:

| Step | Request | Answer |
|---|---|---|
| Clear | `2C 03 F3 03` | `6C 03 F3 03`, or a refusal when the list is empty |
| Fill | `2C 01 F3 03` and `<DID> 01 <bytes>` for one or two values | `6C 01 F3 03` |
| Read | `22 F3 03` | `62 F3 03` and the values in the same order |

The list lives in the control unit's working memory. No setting, coding or fault memory changes, and nothing is
started. `diagnostic-list.hpp` builds the three requests and judges the answers for both readers. It sends nothing.

- **Every reading takes all three steps.** A list kept between readings could be gone after an engine start or hold
  another program's values.
- **Two values at most.** More would need a proof that every one of these units takes them. An actual value and its
  target come from one reply, so they belong together.
- **A refused pair is read one by one.** A value that is refused alone stays off.
- **Only the exact length counts.** An old list that was not cleared makes the reply longer, and another program's list
  mostly has another length.

F303 belongs to whoever filled it last, and nothing in the reply tells who that was. The reader lock keeps this
project's apps apart. **Close these pages while ISTA or another diagnostic program is connected**, or each can read the
other's values.

Which units need the list is in [tables.json](../ecu-profiles/tables.json) under `indirect`. The Manager then writes
the word `list` at the end of each line in the app's `channels` or `dids` file. All other units are asked directly and
never see `2C`.

The five tables share their DIDs but not their scales, so the table of another diesel would show a wrong boost pressure.
The Manager installs one of them only after the car's own engine control unit has named itself as that table.
