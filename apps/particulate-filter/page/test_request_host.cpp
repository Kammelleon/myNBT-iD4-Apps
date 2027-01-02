// SPDX-License-Identifier: GPL-3.0-only
// nothing starts without the question answered, and every end has its words
#include "apps/particulate-filter/page/request.hpp"
#include <assert.h>

using namespace particulate;

int main() {
    Request r;
    r.confirm(100);
    assert(r.popup() == no_popup && !r.task("p"));
    r.press(false, 1000);
    assert(r.popup() == ask_popup && !r.task("p"));
    r.confirm(1001);  // the knob is not on Cancel yet
    assert(r.popup() == ask_popup);
    r.ready(ask_popup, 1100);
    r.closed(ask_popup);  // Cancel
    r.confirm(2000);
    assert(r.popup() == no_popup && !r.task("p"));
    r.press(false, 3000);
    r.ready(ask_popup, 3000);
    r.confirm(3000 + Request::ready_ms);
    assert(r.popup() == wait_popup);
    const char* const* args = r.task("p");
    assert(args && !strcmp(args[0], "p") && !args[3] && !r.task("p"));
    r.ended("/dev/shmem/none", true, 4000);
    assert(r.popup() == reason_popup && !strcmp(r.answer(), "Not confirmed."));
    r.tick(4000 + Request::reason_ms + 1);
    assert(r.popup() == no_popup);
    r.press(true, 50000);
    assert(r.popup() == reason_popup && !strcmp(r.answer(), "Already regenerating.") && !r.task("p"));
    assert(!strcmp(reasonFor("refused-22"), "The engine unit refused it."));
    return 0;
}
