<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- the boost reader's inputs, diagnostic requests and output records -->

# Boost reader

## Other control units

The [Apps Manager](../../manager/README.md) takes both pressure DIDs and scales from the detected or selected
engine table. It saves the table name in `dids.sgbd` because multiple tables can use the same pressure values.
The reader only needs `/var/opt/hmi/data/rw/Plugins/BoostAndTorque/dids`. For MEVD17.2 the line is

```text
12 4205 0.078125 4201 0.0390625
```

| Field | Meaning |
|---|---|
| `12` | diagnostic address of the engine control unit, hex |
| `4205` | DID with the absolute pressure before the throttle, hex |
| `0.078125` | hPa per raw unit of that DID, at most 7 decimals |
| `4201` | DID with the ambient pressure, hex |
| `0.0390625` | hPa per raw unit of that DID |
| `list` | only for an engine that gives both pressures through its [temporary list](../../platform/diagnostic-list/README.md) |

With `list` one reading takes three requests and brings both pressures. When the engine refuses the pair, the reader asks
for one pressure at a time.

Both DIDs must answer with two bytes, unsigned. **Not selected** removes both files and the page leaves the
reader off. A direct run without a valid `dids` file stops with exit code 2 before sending any requests.

```sh
nbt_boost --once
nbt_boost --ecu 12 --once 4201 4205
nbt_boost --period 200 --seconds 30
nbt_boost --idle-exit 20
```

`--once` reads each DID once, at least 150 ms apart, and ignores the want record. It prints every frame on the
tunnel route while a read is outstanding (`frame op= src= dst= hdrTag= len= data=`), one result line per DID
and the boost in mbar.

Continuous mode reads only while the want record is fresh (0 to 1999 ms old, period 100 to 1000 ms) and
rechecks it before every send. It reads ambient first and then every 10 seconds, and waits at least the
period after each send returns. Expired slots are skipped. Every 10 seconds with requests it prints counts,
timing and `period=<ms>` to stderr, and before that the first raw value of each pressure. `--period` overrides the period but still needs a fresh want record.
`--seconds N` stops after N seconds, `--idle-exit N` after the want record has been absent for N seconds.

Both modes end on an unresolved reply, a refusal or a link loss. The tunnel carries no transaction ID, so a late
reply could not be told apart. An outer `7F 31 78` or inner `7F 22 78` extends the 2 second deadline to 5 seconds.
If a valid reply arrives but the send stays blocked past the deadline, the reader reports `reply received, but the
MOST send did not return` and exits with code 3. `--verbose` keeps the MOST client's output on stdout.

The boost record is `<seq> <live_ms> <live> <ambient_ms> <ambient>` with monotonic milliseconds. The reader
writes it to a `.new` file and renames it. Continuous mode clears it at start and exit. The two pressures are in
the N55's units (hPa × 12.8 and hPa × 25.6), which are the raw DID values on an N55. Boost is
`((2 * live - ambient) * 10) / 256` in signed mbar.

| Exit | Meaning |
|---|---|
| 0 | completed, idle, SIGINT or SIGTERM |
| 2 | invalid arguments or a missing or invalid `dids` file |
| 3 | MOST startup, registration, link or send failure |
| 4 | tunnel key 06F0 absent from the MOST registry |
| 5 | timeout, refusal or implausible pressure |
| 6 | local error: another reader runs, or a RAM file failed |
