// SPDX-License-Identifier: GPL-3.0-only
// the Car Wi-Fi plugin: the Sport page with its screen and files
#include "apps/car-wifi/page/screen.hpp"
#include "apps/car-wifi/ram_files.h"
#include "platform/sport-page/sport-page.hpp"

#define CAR_WIFI_HOME "/var/opt/hmi/data/rw/Plugins/CarWifi"
#define PHONE_PROJECT "/var/opt/hmi/data/rw/NbtAndroidAutoRT"

const car_wifi::Paths car_wifi::paths = {RAM3_CAR_WIFI_RUNNING, PHONE_PROJECT "/wifi.ap", PHONE_PROJECT "/ssh-server"};

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(CAR_WIFI_HOME, "libCarWifi.so", RAM3_CAR_WIFI_WANT,
    RAM3_CAR_WIFI_DID, RAM3_CAR_WIFI_LOADED, RAM3_CAR_WIFI_PAGE_LOG, RAM3_CAR_WIFI_READER_LOG, "car-wifi");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "CarWifi", "NBT-Project", sport_page::create<car_wifi::WifiScreen>, sport_page::destroy};
}
