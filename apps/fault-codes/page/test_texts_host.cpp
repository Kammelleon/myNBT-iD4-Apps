// SPDX-License-Identifier: GPL-3.0-only
// host test of the title lookup and of the scrolling of a long title
#include "apps/fault-codes/page/marquee.hpp"
#include "apps/fault-codes/page/texts.hpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace fault_page;

static void write(const char* path, const char* text) {
    FILE* f = fopen(path, "w");
    assert(f);
    fputs(text, f);
    fclose(f);
}

static void lookup(const char* path) {
    write(path, "12 000059 Internal DME fault\n12 002FCF Ambient-pressure sensor, plausibility\n"
                "12 480D22 Third\n18 005016 Sensor supply voltage\n29 480B77 Vehicle does not match the coding\n"
                "29 FFFFFF Last line\n");
    const Texts texts(path);
    char title[64];
    assert(texts.find(0x12, 0x59, title, sizeof title) && !strcmp(title, "Internal DME fault"));
    assert(texts.find(0x12, 0x2FCF, title, sizeof title) && !strcmp(title, "Ambient-pressure sensor, plausibility"));
    assert(texts.find(0x12, 0x480D22, title, sizeof title) && !strcmp(title, "Third"));
    assert(texts.find(0x18, 0x5016, title, sizeof title) && !strcmp(title, "Sensor supply voltage"));
    assert(texts.find(0x29, 0x480B77, title, sizeof title) && !strcmp(title, "Vehicle does not match the coding"));
    assert(texts.find(0x29, 0xFFFFFF, title, sizeof title) && !strcmp(title, "Last line"));
    assert(!texts.find(0x12, 0x5A, title, sizeof title) && !texts.find(0x18, 0x59, title, sizeof title));
    assert(!texts.find(0x01, 0x1, title, sizeof title) && !texts.find(0x30, 0x1, title, sizeof title));
    assert(texts.find(0x12, 0x2FCF, title, 8) && !strcmp(title, "Ambient"));
}

static void everyLineOfALargeFileIsFound(const char* path) {
    FILE* f = fopen(path, "w");
    assert(f);
    for (unsigned code = 0; code < 3000; ++code) fprintf(f, "12 %06X Title %u\n", code * 7, code);
    fclose(f);
    const Texts texts(path);
    char title[32], expected[32];
    for (unsigned code = 0; code < 3000; ++code) {
        assert(texts.find(0x12, code * 7, title, sizeof title));
        snprintf(expected, sizeof expected, "Title %u", code);
        assert(!strcmp(title, expected));
        assert(!texts.find(0x12, code * 7 + 1, title, sizeof title));
    }
}

// lines longer than the block the search reads to find where a line starts
static void longLinesAreFound(const char* path) {
    FILE* f = fopen(path, "w");
    assert(f);
    for (unsigned code = 0; code < 200; ++code) fprintf(f, "12 %06X %0*u\n", code, 60 + code % 300, code);
    fclose(f);
    const Texts texts(path);
    char title[400];
    for (unsigned code = 0; code < 200; ++code) {
        assert(texts.find(0x12, code, title, sizeof title) && strlen(title) == 60 + code % 300);
        assert(strtoul(title, 0, 10) == code);
    }
    assert(!texts.find(0x12, 200, title, sizeof title));
}

static void emptyAndMissingFiles(const char* path) {
    char title[8];
    write(path, "");
    assert(!Texts(path).find(0x12, 1, title, sizeof title));
    assert(!Texts("/nonexistent-folder/texts").find(0x12, 1, title, sizeof title));
    write(path, "12 000001 no newline at the end");
    assert(!Texts(path).find(0x12, 1, title, sizeof title));
    write(path, "garbage\n");
    assert(!Texts(path).find(0x12, 1, title, sizeof title));
}

// the installed file: sorted as the search needs it, so every line is found with its own title
static void everyShippedTitleIsFound() {
    char path[512];
    const char* page = strstr(__FILE__, "page/test_texts_host.cpp");
    assert(page && snprintf(path, sizeof path, "%.*sfault_texts.txt", int(page - __FILE__), __FILE__) < 512);
    FILE* f = fopen(path, "r");
    assert(f);
    const Texts texts(path);
    char line[line_bytes], title[title_bytes];
    unsigned ecu, code, lines = 0;
    int start = 0;
    while (fgets(line, sizeof line, f)) {
        assert(strchr(line, '\n') && sscanf(line, "%2X %6X %n", &ecu, &code, &start) == 2 && start == key_bytes);
        *strchr(line, '\n') = 0;
        assert(texts.find(ecu, code, title, sizeof title) && !strcmp(title, line + key_bytes));
        ++lines;
    }
    fclose(f);
    assert(lines > 10000);
}

static void marqueeWaitsMovesAndWaits() {
    assert(marquee(10, 40, 123456) == 0 && marquee(40, 40, 5000) == 0);
    // 60 characters in a window of 40 travel 20 steps of 250 ms between two pauses of 2 s
    assert(marquee(60, 40, 0) == 0 && marquee(60, 40, 1999) == 0 && marquee(60, 40, 2000) == 0);
    assert(marquee(60, 40, 2250) == 1 && marquee(60, 40, 2000 + 19 * 250) == 19);
    assert(marquee(60, 40, 2000 + 20 * 250) == 20 && marquee(60, 40, 8999) == 20);
    assert(marquee(60, 40, 9000) == 0 && marquee(60, 40, 9000 + 2250) == 1);
}

int main() {
    char name[] = "/tmp/fault_texts_XXXXXX";
    const int fd = mkstemp(name);
    assert(fd >= 0);
    close(fd);
    lookup(name);
    everyLineOfALargeFileIsFound(name);
    longLinesAreFound(name);
    emptyAndMissingFiles(name);
    everyShippedTitleIsFound();
    marqueeWaitsMovesAndWaits();
    remove(name);
    puts("fault texts: ok");
    return 0;
}
