// SPDX-License-Identifier: GPL-3.0-only
// exported iDrive plugin lifecycle
#include "apps/fault-codes/page/page.hpp"
#include "apps/fault-codes/page/runtime_paths.hpp"
#include <new>
#include <stdlib.h>

namespace faults {
static bmw::PluginApp* create(bmw::IDispatcher& dispatcher, const char* name,
                              const bmw::Bundle& params, const bmw::Bundle& config) {
    const char* decision;
    const bool allowed = page_guard::allow(guard_paths, decision);
    log(decision);
    if (!allowed) return 0;
    void* memory = malloc(sizeof(Page));
    Page* page = memory ? new (memory) Page(dispatcher, name, params, config) : 0;
    if (!page || !page->start()) {
        log("start failed");
        return 0;
    }
    page->schedule();
    log("ready");
    return page;
}

static void destroy(bmw::PluginApp* app) {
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
__attribute__((visibility("default"))) faults::Descriptor pluginAppInfo =
    {1, 1, "FaultCodes", "NBT-Project", faults::create, faults::destroy};
}
