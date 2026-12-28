# Choose a Classic NBT development toolchain

The original NBT uses 32-bit x86 QNX 6.5. This guide is for building its native
apps, not for NBT EVO, and does not change the Apps Manager or release builds.

| Toolchain | How to select it | Use it for |
|---|---|---|
| QNX SDP 6.5.0 | Default; `NBT_QNX650` or `--sdp` where supported | Existing app, Manager, and release builds |
| NBTFoundry 1.6.0 | Explicit `--nbtfoundry` on shared iDrive page builders | Compatible x86 pages and local app development |

Both installations can coexist. Selecting NBTFoundry does not set `QNX_HOST`,
`QNX_TARGET`, `QNX_CONFIGURATION`, or `PATH` and does not change the SDP
installation. `--sdp` and `--nbtfoundry` cannot be combined on the same invocation.

## QNX SDP (default)

Follow [Building](../manager/README.md#building) for the licensed
SDK and framework libraries. Existing build commands and their defaults are
unchanged. Leave out `--nbtfoundry` to use the original compiler.

## NBTFoundry (opt-in)

1. Extract the x86-capable [NBTFoundry toolchain](https://github.com/NBTFoundry/toolchains)
   distribution into a private, ignored directory, for example
   `local/nbt-toolchain-1.6.0`. The selected root must contain `bin/` and
   `i686-nbt/qnx/target.mk`. Use the host build for your operating system.
2. Put the original NBT `libAppFramework.A.so`, `libCoreFramework.A.so`,
   `libcpp-ne.so.4`, and `libc.so.3` together in `local/hmi-libs/`. Use copies
   from the target NBT or the corresponding emulator image. The build checks
   the plugin's dynamic imports against these libraries; it does not package
   them. Don't commit SDK binaries, firmware libraries, or licenses.
3. Use `--nbtfoundry .\local\nbt-toolchain-1.6.0 --fw .\local\hmi-libs` with a
   compatible app's page builder that uses `tools/build/idrive_page.py` and
   exposes the option in `--help`. Pick a separate `--out` directory if you
   want to keep both toolchains' artifacts.

The option selects the **page library** backend. A build script that also
produces guest executables must explicitly opt those in through
`tools/build/nbtfoundry_toolchain.py`'s `Toolchain.program` method. Scripts that
do not expose the option, and the Manager release pipeline, still use the SDP.
For a new page, use `idrive_page.build_parser()` to expose both toolchains and
pass its parsed arguments to `idrive_page.build()` along with the page sources
and resources.

NBTFoundry is not a drop-in replacement for the complete SDP. For example, the
1.6.0 distribution used here lacks `x86/smpxchg.h`, which the existing Fault
Memory and Boost and Torque pages currently need. Use the SDP for those pages;
don't replace missing target headers with host headers. A successful build
checks the library's imports, not its behavior on a head unit.
