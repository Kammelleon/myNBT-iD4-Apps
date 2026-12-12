// SPDX-License-Identifier: GPL-3.0-only
// what HmiMain3D calls to create the page
#include "apps/boost-sport/page/page.hpp"
#include <new>
#include <stdlib.h>

namespace sport_page {
bmw::PluginApp* create(bmw::IDispatcher& dispatcher, const char* name,
                       const bmw::Bundle& params, const bmw::Bundle& cfg) {
    if (!allow()) return 0;
    // operator new ends the whole process when memory runs out
    void* memory = malloc(sizeof(Page));
    Page* page = memory ? new (memory) Page(dispatcher, name, params, cfg) : 0;
    if (!page || !page->start()) {
        note("startup failed");
        return 0;
    }
    page->schedule();
    note("ready");
    return page;
}

void destroy(bmw::PluginApp* app) {
    // the dispatcher may retain posted tasks past stop
    static_cast<Page*>(app)->close();
}

struct Descriptor {
    unsigned short major, minor;
    const char* name;
    const char* vendor;
    bmw::PluginApp* (*create)(bmw::IDispatcher&, const char*, const bmw::Bundle&, const bmw::Bundle&);
    void (*destroy)(bmw::PluginApp*);
};
}

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "BoostSport", "NBT-Project", sport_page::create, sport_page::destroy};
}
