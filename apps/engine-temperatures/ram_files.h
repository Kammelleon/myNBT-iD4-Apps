/* SPDX-License-Identifier: GPL-3.0-only
 * Files in /fs/ram3 of the engine temperatures page. */
#ifndef APPS_ENGINE_TEMPERATURES_RAM_FILES_H
#define APPS_ENGINE_TEMPERATURES_RAM_FILES_H

#define RAM3_TEMPERATURES_PAGE_LOG "/fs/ram3/engine-temperatures-page.log"
#define RAM3_TEMPERATURES_PAGE_LOADED "/fs/ram3/engine-temperatures-loaded"

#define TEMPERATURES_HOME "/var/opt/hmi/data/rw/Plugins/EngineTemperatures"
#ifndef RAM3_TEMPERATURES_INPUT
#define RAM3_TEMPERATURES_INPUT "/fs/ram3/engine-temperatures-input"
#define RAM3_TEMPERATURES_FRAME "/fs/ram3/engine-temperatures-frame"
#define RAM3_TEMPERATURES_PAINTER_LOG "/fs/ram3/engine-temperatures-panel.log"
#endif

#endif
