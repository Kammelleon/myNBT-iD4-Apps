// SPDX-License-Identifier: GPL-3.0-only
// work of an app that goes on while its page is not shown
#ifndef PLATFORM_SPORT_PAGE_BACKGROUND_HPP
#define PLATFORM_SPORT_PAGE_BACKGROUND_HPP

namespace bmw {
class PluginApp;
}

namespace sport_page {
class Background {
public:
    virtual void start(bmw::PluginApp&) = 0;
    // the page got or lost the screen; while it has it, the reader is the page's
    virtual void shown(bool) = 0;
    virtual void stop() = 0;

protected:
    ~Background() {}
};
}
#endif
