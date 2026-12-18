// SPDX-License-Identifier: GPL-3.0-only
// volatile records for the Fault codes page and the reader it starts
#ifndef APPS_FAULT_CODES_RAM_FILES_H
#define APPS_FAULT_CODES_RAM_FILES_H
#define RAM3_FAULTS_WANT "/fs/ram3/fault-codes-want"
#define RAM3_FAULTS_DID "/fs/ram3/fault-codes-did"
// "T2 <monotonic_ms>", one line per control unit asked ("U 12 A" answered, "U 12 N" did not) and then
// one line per fault: control unit, code and status byte in hex
#define RAM3_FAULTS_RECORD "/fs/ram3/fault-codes-faults"
// the one lock every reader of the diagnostic tunnel takes
#define RAM3_FAULTS_LOCK "/fs/ram3/boost-and-torque-reader.lock"
#define RAM3_FAULTS_PAGE_LOG "/fs/ram3/fault-codes-page.log"
#define RAM3_FAULTS_READER_LOG "/fs/ram3/fault-codes-reader.log"
#define RAM3_FAULTS_LOADED "/fs/ram3/fault-codes-loaded"
#endif
