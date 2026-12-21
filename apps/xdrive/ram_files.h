// SPDX-License-Identifier: GPL-3.0-only
// volatile records for the xDrive page and its diagnostic reader
#ifndef APPS_XDRIVE_RAM_FILES_H
#define APPS_XDRIVE_RAM_FILES_H
#define RAM3_XDRIVE_WANT "/fs/ram3/xdrive-want"
#define RAM3_XDRIVE_DID "/fs/ram3/xdrive-did"
#define RAM3_XDRIVE_LOCK "/fs/ram3/boost-and-torque-reader.lock"
#define RAM3_XDRIVE_OUTCOME "/fs/ram3/xdrive-outcome"
#define RAM3_XDRIVE_PAGE_LOG "/fs/ram3/xdrive-page.log"
#define RAM3_XDRIVE_READER_LOG "/fs/ram3/xdrive-reader.log"
#define RAM3_XDRIVE_LOADED "/fs/ram3/xdrive-loaded"
// the Apps Manager holds it during every change it makes
#define RAM3_XDRIVE_MANAGER "/fs/ram3/mynbt-manager.lock"
#endif
