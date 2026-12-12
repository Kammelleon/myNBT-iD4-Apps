// SPDX-License-Identifier: GPL-3.0-only
// redraw changed requests and refresh the published frame's lifetime
#include "apps/engine-temperatures/painter/painter.hpp"
#include "apps/engine-temperatures/ram_files.h"
#include "platform/picture/picture.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <signal.h>
#include <stdlib.h>

namespace {
using namespace temperatures;
const unsigned sleep_us = 65000, idle_polls = 24, timer_interval_ms = 1000;

bool current(Input& input, unsigned owner, unsigned visit, uint64_t now) {
    const int fd = open_record(RAM3_TEMPERATURES_INPUT);
    if (fd < 0) return false;
    char text[request_bytes];
    const ssize_t size = read(fd, text, sizeof text);
    close(fd);
    return size > 0 && parseInput(text, size, input) && input.owner == owner && input.visit == visit
        && recent(now, input.stamp, input_age_ms);
}

bool draw(Panel panel, uint64_t now, Panel& last, uint64_t& timer_ms,
          Response& frame, unsigned char* png) {
    const bool new_second = !frame.sequence || panel.timer != last.timer ||
        (panel.timer != hidden && panel.elapsed_s != last.elapsed_s && now - timer_ms >= timer_interval_ms);
    if (!new_second) panel.elapsed_s = last.elapsed_s;
    if (frame.sequence && !new_second && sameGauges(panel, last)) return true;
    const int size = drawPanel(panel, png, max_bytes);
    if (size <= 0) return false;
    if (new_second) timer_ms = now;
    last = panel;
    frame.bytes = size;
    frame.checksum = digest(png, size);
    if (!++frame.sequence) ++frame.sequence;
    return true;
}

int paint(unsigned owner, unsigned visit) {
    static unsigned char png[max_bytes];
    Response frame = {0, owner, visit, 0, 0, 0};
    Panel last = Panel();
    uint64_t timer_ms = 0;
    unsigned idle = 0;
    while (kill(owner, 0) == 0) {
        const uint64_t now = page_runtime::now_ms();
        Input input;
        if (current(input, owner, visit, now)) {
            idle = 0;
            const unsigned last_sequence = frame.sequence;
            if (!draw(input.panel, now, last, timer_ms, frame, png)) return 3;
            if (frame.sequence != last_sequence || !recent(now, frame.stamp, 550)) {
                frame.stamp = input.stamp;
                if (!publish(RAM3_TEMPERATURES_FRAME, RAM3_TEMPERATURES_FRAME ".new", &frame, sizeof frame,
                             png, frame.bytes)) return 4;
            }
        } else if (++idle >= idle_polls) {
            break;
        }
        usleep(sleep_us);
    }
    return 0;
}
}

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const unsigned owner = strtoul(argv[1], 0, 10), visit = strtoul(argv[2], 0, 10);
    if (owner <= 1 || owner > 0x7fffffffu || !visit) return 2;
    const int result = paint(owner, visit);
    if (result) fprintf(stderr, "temperature painter failed (%d)\n", result);
    return result;
}
