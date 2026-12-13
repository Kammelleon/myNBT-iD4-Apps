<!-- SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 -->
# apps/android-auto-and-carplay/core/supervisor

The phone launch code in `apps/android-auto-and-carplay/carplay/launch/` and `apps/android-auto-and-carplay/android-auto/launch/` shares these
`native_service` modules with `apps/android-auto-and-carplay/runtime/supervisor/`. They start programs and handle status, the journal,
log limits, the phone on USB, the decoder handshake and the car's configuration.

## Licence

These modules use PolyForm-Noncommercial-1.0.0. Among shipped programs, only `native_service` links them.
The GPL host test `apps/android-auto-and-carplay/runtime/supervisor/test_native_guard_host.c` directly compiles `journal.c` and `log_guard.c`.
`tools/check/includes.py` rejects includes from these modules in shipped GPL programs.
