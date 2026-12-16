# Head unit safety

**NEVER run `/sbin/shutdown` on the BMW NBT head unit.** This applies to humans and agents, whether working over
SSH, on the serial console, or through scripts or automation. The command causes a boot lock that can only be cleared
by disconnecting the vehicle battery.

To reset the head unit, **use the vehicle's ZGW (central gateway)** to send the diagnostic reset to the NBT.
The Apps Manager's **Restart NBT** does this ([restart.js](manager/src/nbt/restart.js)).

# Code rules

Layout, size limits and comment rules are in [docs/CODE-RULES.md](docs/CODE-RULES.md). Follow them in every new or
moved file.

# Commands for the head unit

The head unit runs QNX 6.5, not Linux. Commands and options that every Linux has can be missing there (`rmdir`, `head`,
`awk`, `ls -A`), and a QNX program may ignore an option it does not know and still exit with 0. A pretend head unit in a
test only confirms what its author believed.

1. **Run every new or changed command on real QNX before it is committed**: its output, its error output and its exit
   code, also for a missing file, an empty folder and a folder with files. Reading a manual or a usage text is no proof.
2. **Every workflow of the Apps Manager has to pass on real QNX from start to end**: connect, install, update, check for
   updates, logs, restart, uninstall, the removal after the restart, a second install, and each of them cut short. A new
   operation gets its own case in `manager/test-qnx/`.
3. `npm run test:qnx` does both: it starts QNX 6.5 in an emulator and runs the Manager's own code against it over SSH.
   Run it after every change to a command or a workflow, and before every release. **No release without 0 failures.**
4. Use only the programs in [commands.txt](manager/tools/qnx/commands.txt), the list of what the head unit has. Add one
   only when it was seen on a head unit.
5. The pretend head units in the tests answer the way real QNX did. When the two differ, real QNX is right.

How to set it up: [manager/README.md](manager/README.md#test-on-real-qnx).
