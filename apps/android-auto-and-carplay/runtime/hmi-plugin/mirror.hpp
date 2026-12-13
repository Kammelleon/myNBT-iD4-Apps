// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// foreground screen mirroring request
#ifndef HMI_MIRROR_HPP
#define HMI_MIRROR_HPP
#include "apps/android-auto-and-carplay/runtime/hmi-plugin/entry.hpp"
namespace hmi_plugin {
AA_HIDDEN void mirrorPage(Entry* e);
AA_HIDDEN void mirrorSetup(Entry* e);
AA_HIDDEN void mirrorStop();
AA_HIDDEN void mirrorTick(Entry* e);
AA_HIDDEN void mirrorValue(unsigned index,const bmw::BasicString<unsigned short>& value);
AA_HIDDEN bool mirrorStatus(char* line,size_t capacity);
}
#endif
