// SPDX-License-Identifier: GPL-3.0-only
// installed folder, guard markers and page log
#ifndef APPS_FAULT_CODES_PAGE_RUNTIME_PATHS_HPP
#define APPS_FAULT_CODES_PAGE_RUNTIME_PATHS_HPP

#include "apps/fault-codes/ram_files.h"
#include "platform/idrive/page_runtime.hpp"

namespace faults {
#define FAULTS_HOME "/var/opt/hmi/data/rw/Plugins/FaultCodes"
const char app_dir[] = FAULTS_HOME;
const char reader_path[] = FAULTS_HOME "/nbt_faults";
const page_guard::Paths guard_paths = {
    FAULTS_HOME, FAULTS_HOME "/armed", FAULTS_HOME "/attempt", FAULTS_HOME "/attempt.tmp",
    FAULTS_HOME "/disabled", FAULTS_HOME "/disabled.tmp", RAM3_FAULTS_PAGE_LOG ".loaded",
    "/fs/usb0/disable_aacp.txt", "/fs/usb1/disable_aacp.txt"
};
#undef FAULTS_HOME

inline void log(const char* message) { page_runtime::log(RAM3_FAULTS_PAGE_LOG, message); }
}
#endif
