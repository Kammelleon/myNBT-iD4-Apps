// SPDX-License-Identifier: GPL-3.0-only
// one app's requests to the engine unit and the cars they are for; the app defines them once for its page and program
#ifndef PLATFORM_ENGINE_CONTROL_ENGINE_CONTROL_HPP
#define PLATFORM_ENGINE_CONTROL_ENGINE_CONTROL_HPP
#include <stdint.h>

namespace engine_control {
enum { engine_unit = 0x12, second_engine_unit = 0x13 };

struct Command {
    const char* name;      // the program's argument
    unsigned engine;       // the F150 index it is for, 0 for every one of the app
    uint8_t size, echo;    // echo: the bytes of the request a positive answer repeats
    uint8_t bytes[8];
    bool standing;         // only while the car stands still
    unsigned min_rpm;      // only with the engine turning at least this fast
    const char* release;   // the command that ends it; the program repeats this one until it is told to stop
};

// Where the engine unit keeps which of some settings is active. The program's argument look only reads it; one of these
// commands reads it back.
struct Active {
    unsigned engine;       // the F150 index this was recorded on, the only one it is read from
    uint32_t mark;         // four bytes that tell whose software it is
    char is_mark[5];
    uint32_t last, value;  // one byte each: the highest setting, zero when there is no choice, and the active one
    unsigned first, count; // the commands these are, in order
};

struct App {
    const char* client;    // the name at the MOST server
    const char* lock;
    const char* outcome;
    const Command* commands;
    unsigned command_count;
    const unsigned* engines;
    unsigned engine_count;
    unsigned two_units;    // the index of an engine with a second unit that gets every request too, 0 for none
    const Active* active; // 0 when no setting can be read
};
extern const App app;

// which of the settings that can be read a command is, or -1
inline int settingOf(const Command* command) {
    if (!app.active || !command) return -1;
    const int i = int(command - app.commands) - int(app.active->first);
    return i >= 0 && i < int(app.active->count) ? i : -1;
}

inline const Command* find(const char* name, unsigned engine) {
    for (unsigned i = 0; i < app.command_count; ++i) {
        const Command& c = app.commands[i];
        const char *a = c.name, *b = name;
        while (*a && *a == *b) ++a, ++b;
        if (*a == *b && (!c.engine || !engine || c.engine == engine)) return &c;
    }
    return 0;
}

inline bool supported(unsigned engine) {
    for (unsigned i = 0; i < app.engine_count; ++i)
        if (app.engines[i] == engine) return true;
    return false;
}
}
#endif
