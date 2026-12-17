// SPDX-License-Identifier: GPL-3.0-only
// installed folder, guard markers and page log
#ifndef APPS_FAULT_CODES_PAGE_RUNTIME_PATHS_HPP
#define APPS_FAULT_CODES_PAGE_RUNTIME_PATHS_HPP

#include "apps/fault-codes/ram_files.h"
#include "platform/idrive/page_runtime.hpp"
#include "platform/session-log/session-log.hpp"

namespace faults {
#define FAULTS_HOME "/var/opt/hmi/data/rw/Plugins/FaultCodes"
const char app_dir[] = FAULTS_HOME;
const char reader_path[] = FAULTS_HOME "/nbt_faults";
const page_guard::Paths guard_paths = {
    FAULTS_HOME, FAULTS_HOME "/armed", FAULTS_HOME "/attempt", FAULTS_HOME "/attempt.tmp",
    FAULTS_HOME "/disabled", FAULTS_HOME "/disabled.tmp", RAM3_FAULTS_PAGE_LOG ".loaded",
    "/fs/usb0/disable_aacp.txt", "/fs/usb1/disable_aacp.txt"
};
const char proven_path[] = FAULTS_HOME "/proven";
const char proven_tmp[] = FAULTS_HOME "/proven.tmp";
const session_log::Paths log_paths = {
    FAULTS_HOME "/nbt_log", "/nbt-log-fault-codes", FAULTS_HOME, RAM3_FAULTS_PAGE_LOG, RAM3_FAULTS_READER_LOG,
    SESSION_LOG_FOLDER "fault-codes"
};
#undef FAULTS_HOME

inline void log(const char* message) { session_log::say(log_paths.page_log, message); }

inline bool proven() { return access(proven_path, F_OK) == 0; }

// An installation proves its start once, so a later short drive leaves no attempt behind.
inline bool allow() {
    const char* decision;
    const bool allowed = proven() ? page_guard::allow_proven(guard_paths, decision) :
                                    page_guard::allow(guard_paths, decision);
    log(decision);
    return allowed;
}

inline void prove() {
    // the proof comes before its attempt goes, so a power cut between the two leaves the proof
    if (!page_guard::mark(guard_paths.directory, proven_path, proven_tmp)) log("proof: mark write failed");
    log(page_guard::prove(guard_paths) ? "proof: attempt removed" : "proof: unlink failed");
}
}
#endif
