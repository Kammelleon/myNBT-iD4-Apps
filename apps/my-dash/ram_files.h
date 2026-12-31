// SPDX-License-Identifier: GPL-3.0-only
// volatile records for the My BMW page, its diagnostic reader and nbt_switch
#ifndef APPS_MY_DASH_RAM_FILES_H
#define APPS_MY_DASH_RAM_FILES_H
#define RAM3_DASH_WANT "/fs/ram3/my-dash-want"
#define RAM3_DASH_DID "/fs/ram3/my-dash-did"
#define RAM3_DASH_LOCK "/fs/ram3/boost-and-torque-reader.lock"
#define RAM3_DASH_OUTCOME "/fs/ram3/my-dash-outcome"
#define RAM3_DASH_PAGE_LOG "/fs/ram3/my-dash-page.log"
#define RAM3_DASH_READER_LOG "/fs/ram3/my-dash-reader.log"
#define RAM3_DASH_LOADED "/fs/ram3/my-dash-loaded"
// the Apps Manager holds it during every change it makes
#define RAM3_DASH_MANAGER "/fs/ram3/mynbt-manager.lock"
#endif
