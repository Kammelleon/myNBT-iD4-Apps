// SPDX-License-Identifier: GPL-3.0-only
// the filter page together with the popup that works while it is not shown
#ifndef APPS_PARTICULATE_FILTER_PAGE_NOTIFYING_PAGE_HPP
#define APPS_PARTICULATE_FILTER_PAGE_NOTIFYING_PAGE_HPP
#include "apps/particulate-filter/notify/notify.hpp"
#include "apps/particulate-filter/page/filter_page.hpp"

namespace sport_page {
class NotifyingFilterPage : public FilterPage {
public:
    Background* background() { return &watcher_; }
    regeneration_notice::Watcher& watcher() { return watcher_; }

private:
    regeneration_notice::Watcher watcher_;
};
}
#endif
