// SPDX-License-Identifier: GPL-3.0-only
// parse the opt-in file with bounded lines and numeric fields
#include "runtime/cluster/shift/shift.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

namespace shift {

Config::Config() : mode(Off), start_rpm(4800), step_rpm(400), cue_rpm(6000),
                   hysteresis_rpm(150), stale_ms(400) {}

namespace {

struct Range { const char* key; int min, max; };
const Range ranges[] = {
    {"start", 2000, 7000}, {"step", 100, 1500}, {"cue", 2000, 7000},
    {"hysteresis", 0, 500}, {"stale_ms", 100, 2000}
};

void setting(Config& config, int (&values)[5], char* line, BadSetting bad)
{
    char* value = strchr(line, '=');
    if (!value) {
        bad("expected key=value");
        return;
    }
    *value++ = 0;
    if (!strcmp(line, "mode")) {
        if (!strcmp(value, "light")) config.mode = Light;
        else if (!strcmp(value, "listen")) config.mode = Listen;
        else bad("mode");
        return;
    }
    for (size_t i = 0; i < sizeof ranges / sizeof *ranges; ++i) {
        if (strcmp(line, ranges[i].key)) continue;
        char* end;
        const long number = strtol(value, &end, 10);
        if (!*value || *end || number < ranges[i].min || number > ranges[i].max) bad(ranges[i].key);
        else values[i] = static_cast<int>(number);
        return;
    }
    bad("unknown key");
}

void thresholds(Config& config, const int (&values)[5], BadSetting bad)
{
    const int last_rpm = values[0] + 2 * values[1];
    if (last_rpm >= values[2]) {
        bad("start/step/cue combination");
    } else {
        config.start_rpm = values[0];
        config.step_rpm = values[1];
        config.cue_rpm = values[2];
    }
    config.hysteresis_rpm = values[3];
    config.stale_ms = values[4];
}

void settings(FILE* file, Config& config, int (&values)[5], BadSetting bad)
{
    char line[96];
    size_t length = 0;
    bool invalid = false;
    for (unsigned count = 0; count <= 4096; ++count) {
        const int c = fgetc(file);
        if (c == '\n' || c == EOF) {
            if (invalid) bad("line is too long or contains a null byte");
            else if (length) {
                if (line[length - 1] == '\r') --length;
                line[length] = 0;
                if (*line && *line != '#') setting(config, values, line, bad);
            }
            if (c == EOF) return;
            invalid = false;
            length = 0;
        } else if (c == 0 || length == sizeof line - 1) {
            invalid = true;
        } else {
            line[length++] = static_cast<char>(c);
        }
    }
    bad("file exceeds 4096 bytes");
}

} // namespace

Config readConfig(const char* path, BadSetting bad)
{
    Config config;
    struct stat status;
    if (stat(path, &status) != 0 || !S_ISREG(status.st_mode)) return config;
    FILE* file = fopen(path, "r");
    if (!file) return config;
    config.mode = Light;
    int values[] = {config.start_rpm, config.step_rpm, config.cue_rpm,
                    config.hysteresis_rpm, static_cast<int>(config.stale_ms)};
    settings(file, config, values, bad);
    fclose(file);
    thresholds(config, values, bad);
    return config;
}

} // namespace shift
