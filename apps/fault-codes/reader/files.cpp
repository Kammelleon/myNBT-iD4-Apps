// SPDX-License-Identifier: GPL-3.0-only
// the RAM files the packaged standard reader shares with the page; the lock is the one every reader takes
#include "apps/fault-codes/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_FAULTS_LOCK, RAM3_FAULTS_WANT, RAM3_FAULTS_DID, RAM3_FAULTS_DID ".new"};
