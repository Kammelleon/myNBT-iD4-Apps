<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- build and data contract of the Sport reader -->

# Sport reader

Sport apps that use diagnostics install a private copy of `nbt_sport`. Acceleration Timer and
Trip and Fuel omit it. Each copy is built with the app's `reader/files.cpp`, which names its want and reply
files in `/fs/ram3` and the shared reader lock. The page launches its copy without arguments on demand from
its screen or the optional DME fallback.
It takes the same nonblocking process lock as `nbt_boost`. Only one reader can hold the lock, so two apps never
poll the MOST tunnel at the same time, and removing one app leaves the other's copy in place.
The lock may still be held by the other page's reader for a while after that page closed, so the page starts the
reader up to six times per visit, 6.5 s apart. After that it keeps using CDS until the next visit.

## Channel table

Define 1 to 16 distinct ECU and DID pairs in the same source as the paths. Each entry holds an ECU address
(one byte), a DID (two bytes) and the response width (one to four bytes). Width 0 accepts any reply of one
to four bytes, for identification reads such as F150. For example, a screen with charge
air and gearbox oil can use this table.

```cpp
const sport::Channel sport::channels[] = {
    {0x12, 0x580F, 1}, {0x18, 0xDA12, 2}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
```

## Permission and replies

The focused page atomically replaces its want file every 150 ms while it needs any channel.
Its exact format is `<monotonic_ms> 250 <mask>\n`, with positive decimal fields and one LF.
Bit `1u << i` selects zero-based channel `i`. Any bit outside the table invalidates the file.
Remove the file on blur, close or zero demand. The [screen](../sport-page/README.md) controls cadence.

The optional DME fallback uses these four channels on ECU `0x12`.
Keep them first in any table used with `SPORT_DME_FALLBACK=1`. Mask 5 requests RPM and coolant.
The page scales raw values, rounds ties away from zero and checks these ranges. Torque comes from CDS.

| Bit | MEVD172 name | DID | Payload | Conversion | Accepted display range |
|---|---|---|---|---|---|
| 1 | INMOT | 4807 | unsigned BE16 | RPM = raw / 4 | 0 to 9000 RPM |
| 2 | IVKMH | 4AB1 | unsigned BE16 | km/h = raw / 128 | 0 to 400 km/h |
| 4 | ITKUM | 4300 | unsigned byte | °C = raw × 0.75 − 48 | −40 to 200 °C |
| 8 | ITOEL | 4402 | unsigned BE16 | °C = raw × 0.75 − 48 | −40 to 200 °C |

MOST opens after the first valid demand. The worker rereads the file immediately before each send.
Only fields in the current mask participate in rotation. Withdrawing a bit cancels any queued read for
that field, clears its recorded sample and discards a late positive reply. A missing file or an age
of 500 ms or more pauses reads and clears the output. Ten seconds without valid demand ends the process.
A page that is left ends its reader at once, and the next page's reader waits up to six seconds for the lock.
SIGTERM ends it once the answer to the last request is in. After an exchange that failed or never got its answer, also without SIGTERM, the
reader keeps the lock for another five seconds, so that a late answer does not meet the next program.
A malformed record, zero mask, owner mismatch or future timestamp ends it immediately.

The only operation is ReadDataByIdentifier (0x22), one request at a time through MOST 06/F0/050. Channels marked `list`
in the channels file go through the control unit's [temporary list](../diagnostic-list/README.md) instead: three requests
without a gap between them, for one channel or for two that follow each other in the table.
The reply must match the outstanding ECU, and a positive response must match its DID and width.
A channel marked `@<n>` in the channels file stands n bytes into a longer reply; channels of one reply are read together.
A reader built by `build.py` waits at least 150 ms after both the reply and the send return; `--gap-ms` sets 25 to 250 ms. A pending response (0x78)
extends the deadline from two to five seconds from the send without another request. A final ECU refusal
disables only that channel for the process lifetime, including across idle periods; after busy (0x21) or wrong
conditions (0x22) the channel is asked again in its next turn. The head unit answering busy (0x21) or wrong conditions (0x22) to a direct read also
costs only that turn. Any other head unit refusal,
conflicting route, duplicate, malformed frame, blocked send or timeout ends the session.
One head unit refusal is an exception: with 0x25 it gives up a control unit that did not answer it, for example one that
sleeps until the engine runs. That and a list that gets no usable answer end only their own turn: the reader stays quiet
for five seconds and goes on with the other channels. After three lost lists in a row it leaves all listed channels off
when the table also has a value that is read directly and that one keeps answering. Without one it goes on asking, so a page that was opened before the ignition came on gets its values.
The tunnel carries no transaction ID. An unambiguously different destination is ignored.

The reader atomically replaces the reply file after a result or sample withdrawal and restores refusals
when demand resumes. The single line has a decimal refused mask followed by one pair per channel in order.

```text
S3 <refused_mask> <reply_ms> <raw> ...\n
```

`reply_ms` is the monotonic callback time. `raw` is the unsigned byte or unsigned big-endian word in decimal.
`0 0` marks an absent or refused sample. For the two-channel example, `S3 1 0 0 12345 130` followed by LF
means charge air refused and gearbox oil raw 130 at 12345 ms. The screen handles signed interpretation,
conversion, plausibility and expiry. The page suppresses refused channels for the rest of the visit.

| Exit | Meaning |
|---|---|
| 0 | Idle exit, SIGINT or SIGTERM |
| 2 | Arguments supplied |
| 3 | MOST registration or link failure |
| 4 | Missing, changed or ambiguous registry entry |
| 5 | Rejected, unresolved or ambiguous exchange |
| 6 | Local I/O or clock error |
| 7 | Reader lock unavailable |
| 8 | One-shot read timed out |
| 9 | Head unit refused the one-shot read |
| 10 | Head unit reported no downstream response to the one-shot read (NRC 0x25) |

The first accepted sample per DID is logged once per process with DID, payload width, raw number,
ECU and response time, a listed one also with `list_step=` and the channel read `with=` it. Failures report the exit
status and, where available, the DID, failure category and negative response code. A turn that is lost shows as
`status=lost`, once until the channel answers again, and that answer is logged too. No complete frames or vehicle identifiers are logged.

## Offline checks

Run from the repository root with the QNX SDP and a C++11 host compiler.

```sh
out=build/boost-sport/reader-test
python -B platform/sport-reader/build.py --files apps/boost-sport/reader/files.cpp --out "$out"
python -B tools/check/check_rules.py platform/sport-reader
for test in test_reader_host test_masks_host; do
    g++ -std=c++11 -Wall -Wextra -Werror -I. -Iplatform/most-dsi \
        "platform/sport-reader/$test.cpp" platform/sport-reader/test_table_host.cpp -o "$out/$test"
    (cd "$out" && "./$test")
done
g++ -std=c++11 -Wall -Wextra -Werror -I. platform/sport-reader/test_channels_host.cpp -o "$out/test_channels_host"
(cd "$out" && ./test_channels_host)
```

The standalone reader build accepts `--cluster PATH --car-libs ROOT`
to compare imports with a known client and check required symbols against extracted HU libraries.
The tests exercise the wire format, raw payloads, timing and error handling with synthetic inputs.
Actual ECU support for the configured DIDs and the response layout on a particular firmware remain unverified.

## Notices

Based on myNBT-iD4-Apps by Kamil Bugla (Kammelleon), https://github.com/Kammelleon

The reader sources use GPL-3.0-only as described in [NOTICE.md](../../NOTICE.md).
The executable links the PolyForm Noncommercial 1.0.0 MOST/DSI client and is for noncommercial use.

Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)

## Identification

`nbt_sport --once [mask]` ignores the want file, reads the channels of the mask (all of them without one) one
time, prints the reply record to standard output and exits. A refused channel counts as read. The Manager uses it to identify the control
units before it picks a DID profile.
