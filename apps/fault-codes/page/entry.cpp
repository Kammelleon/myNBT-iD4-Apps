// SPDX-License-Identifier: GPL-3.0-only
// the Fault codes plugin: the Sport page with the Fault codes screen and its files
#include "apps/fault-codes/page/fault_codes.hpp"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(FAULTS_HOME, "libFaultCodes.so", RAM3_FAULTS_WANT,
    RAM3_FAULTS_DID, RAM3_FAULTS_LOADED, RAM3_FAULTS_PAGE_LOG, RAM3_FAULTS_READER_LOG, "FAULT_CODES");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "FaultCodes", "NBT-Project", sport_page::create<sport_page::FaultCodes>, sport_page::destroy};
}
