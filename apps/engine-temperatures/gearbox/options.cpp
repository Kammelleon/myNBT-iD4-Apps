// SPDX-License-Identifier: GPL-3.0-only
// command line for the gearbox reader
#include "apps/engine-temperatures/gearbox/gearbox.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

namespace gearbox {
namespace {

bool number(const char* text, int min, int max, int& value) {
    if (!*text || strspn(text, "0123456789") != strlen(text)) return false;
    errno = 0;
    const long parsed = strtol(text, NULL, 10);
    if (errno || parsed < min || parsed > max) return false;
    value = int(parsed);
    return true;
}

}

bool parse(int argc, char** argv, Options& options) {
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (!strcmp(arg, "--verbose")) {
            options.verbose = true;
        } else if (!strcmp(arg, "--period")) {
            if (++i == argc || !number(argv[i], 2000, 60000, options.period_ms)) return false;
        } else if (!strcmp(arg, "--idle-exit")) {
            if (++i == argc || !number(argv[i], 1, INT_MAX, options.idle_s)) return false;
        } else if (!strcmp(arg, "--control")) {
            if (++i == argc || !*argv[i] || argv[i][0] == '-') return false;
            options.control = argv[i];
        } else if (*arg && *arg != '-' && !options.output) {
            options.output = arg;
        } else {
            return false;
        }
    }
    return options.output && (!options.control || strcmp(options.output, options.control));
}

}
