// SPDX-License-Identifier: GPL-3.0-only
// commands that last, for the host test: BMW's own test of the electric exhaust flap on two engines
#include "platform/engine-control/engine-control.hpp"

namespace {
using engine_control::Command;
enum { s55 = 0x0F1EA0, s63tu = 0x0F1A10 };
const Command commands[] = {
    {"automatic", 0, 4, 4, {0x2F, 0x60, 0xFD, 0x00}, false, 0, 0},
    {"open", s55, 8, 4, {0x2F, 0x60, 0xFD, 0x03, 0x19, 0x99, 0x0A, 0xFF}, false, 0, "automatic"},
    {"open", s63tu, 8, 4, {0x2F, 0x60, 0xFD, 0x03, 0x14, 0xFE, 0xFF, 0xFF}, false, 0, "automatic"},
};
const unsigned engines[] = {s55, s63tu};
}

const engine_control::App engine_control::app = {
    "TEST", "lock.test", "outcome.test", commands, sizeof commands / sizeof commands[0],
    engines, sizeof engines / sizeof engines[0], s63tu, 0
};
