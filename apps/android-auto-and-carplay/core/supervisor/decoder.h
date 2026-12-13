/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 */
/* nbt_decoder across service runs and sessions (see runtime/supervisor/README.md, Decoder kept across runs) */
#ifndef NBT_SUPERVISOR_DECODER_H
#define NBT_SUPERVISOR_DECODER_H

#include "apps/android-auto-and-carplay/core/supervisor/child.h"

void keep_decoder(Child* ndec, char** ndargv, int dmode);
int decoder_ready(Child* ndec, char** ndargv, unsigned session);

#endif
