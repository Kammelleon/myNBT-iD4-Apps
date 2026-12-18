// SPDX-License-Identifier: GPL-3.0-only
// print the image of every cell of each screen the page can show, for panel/preview.py; the titles are made up
#include "apps/fault-codes/page/fault_codes.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace fault_page;

static char record[64], texts[64];

static void write(const char* path, const char* text) {
    FILE* f = fopen(path, "w");
    if (!f) exit(1);
    fputs(text, f);
    fclose(f);
}

// what happens after the record is in: 0 to 2 turn the knob to a unit, p presses it, s waits for the title to scroll
struct Scene {
    const char* name;
    const char* record;  // null: the reader has written nothing
    const char* script;
};

static void print(const char* name, const unsigned* ids) {
    printf("%s", name);
    for (unsigned i = 0; i < sport_page::FaultCodes().count(); ++i) printf(" %u", ids[i]);
    printf("\n");
}

static void show(const Scene& scene) {
    unsigned ids[80];
    SportData data = SportData();
    sport_page::FaultCodes screen(record, texts);
    remove(record);
    screen.enter();
    uint64_t now = 10000;
    screen.expire(now);
    if (scene.record) {
        write(record, scene.record);
        now += 700;
        screen.expire(now);
        now += 600;
        screen.expire(now);
    }
    unsigned knob = 0;
    for (const char* step = scene.script; *step; ++step) {
        if (*step >= '0' && *step <= '2') screen.point(knob = *step - '0');
        if (*step == 'p') screen.press(knob);
        now += *step == 's' ? 4500 : 100;
        screen.expire(now);
    }
    screen.select(data, ids);
    print(scene.name, ids);
}

int main() {
    char names[2][24] = {"/tmp/fault_rec_XXXXXX", "/tmp/fault_txt_XXXXXX"};
    for (int i = 0; i < 2; ++i) close(mkstemp(names[i]));
    strcpy(record, names[0]);
    strcpy(texts, names[1]);
    write(texts, "12 480D22 Sample: a sensor signal is not plausible, the value stays at the end of its range\n"
                 "12 5E20A1 Sample: short title\n");
    const char* faults = "T2 10100\nU 12 A\nU 18 A\nU 29 A\n12 480D22 09\n12 5E20A1 08\n12 000001 01\n29 931A04 20\n";
    const Scene scenes[] = {
        {"reading", 0, ""},
        {"reading-one-in", "T2 10100\nU 12 A\n12 480D22 09\n", ""},
        {"faults", faults, ""},
        {"no-faults", "T2 10100\nU 12 A\nU 18 A\nU 29 A\n", ""},
        {"no-answer", "T2 10100\nU 12 N\nU 18 N\nU 29 N\n", ""},
        {"some-answered", "T2 10100\nU 12 N\nU 18 A\nU 29 A\n29 931A04 20\n", ""},
        {"choose-dme", faults, "0"},
        {"choose-egs", faults, "01"},
        {"fault-1", faults, "0p"},
        {"fault-1-scrolled", faults, "0ps"},
        {"fault-2", faults, "0pp"},
        {"fault-3-no-title", faults, "0ppp"},
        {"dsc-fault", faults, "012p"},
    };
    for (unsigned i = 0; i < sizeof scenes / sizeof scenes[0]; ++i) show(scenes[i]);
    remove(record);
    remove(texts);
    return 0;
}
