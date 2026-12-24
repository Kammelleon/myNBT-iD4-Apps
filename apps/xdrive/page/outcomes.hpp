// SPDX-License-Identifier: GPL-3.0-only
// the outcome nbt_xdrive leaves for the page and the words for it
#ifndef APPS_XDRIVE_PAGE_OUTCOMES_HPP
#define APPS_XDRIVE_PAGE_OUTCOMES_HPP
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

namespace xdrive {
// the page's popups in the order of its description, counted from 1
enum Popup { no_popup, ask_popup, wait_popup, reason_popup };

// "<id> <outcome>\n"; a record of another run counts as none
inline void readOutcome(const char* path, const char* id, char* outcome, size_t size) {
    char line[96];
    strcpy(outcome, "none");
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return;
    const ssize_t used = read(fd, line, sizeof line - 1);
    close(fd);
    const size_t length = strlen(id);
    if (used <= 0 || line[used - 1] != '\n' || memchr(line, 0, used)) return;
    line[used - 1] = 0;
    if (strncmp(line, id, length) || line[length] != ' ' || strlen(line + length + 1) >= size) return;
    strcpy(outcome, line + length + 1);
}

inline bool succeeded(const char* outcome) { return !strcmp(outcome, "done") || !strcmp(outcome, "already"); }

// a line of a popup beside the split screen holds about 27 characters
inline const char* refusalReason(const char* outcome) {
    static const char* const texts[][2] = {
        {"busy", "Diagnosis is busy."},
        {"no-link", "No diagnostic link."},
        {"no-start", "No diagnostic link."},
        {"no-answer", "No answer from the car."},
        {"unsupported", "Not supported in this car."},
        {"blocked-moving", "Stop the car first."},
        {"blocked-speed-unknown", "No vehicle speed."},
        {"blocked-not-in-park", "Select P first."},
        {"blocked-selector-unknown", "Selector position unknown."},
        {"blocked-engine-off", "Start the engine first."},
        {"blocked-engine-fast", "Let the engine idle first."},
        {"blocked-engine-unknown", "No engine speed."},
        {"blocked-not-ready", "Set the car to READY first."},
        {"blocked-ready-unknown", "READY state unknown."},
        {"blocked-function-unknown", "DSC state unknown."},
        {"blocked-transfer-case-unknown", "Transfer case unknown."},
        {"blocked-transfer-case-busy", "Transfer case not ready."},
        {"blocked-transfer-case-protected", "Transfer case protected."},
        {"blocked-manager", "Locked by Apps Manager."},
        {"blocked-disagree", "Control units disagree."},
    };
    if (!strncmp(outcome, "refused-", 8) && strlen(outcome) == 10 && strspn(outcome + 8, "0123456789ABCDEF") == 2)
        return "DSC refused the change.";
    for (unsigned i = 0; i < sizeof texts / sizeof texts[0]; ++i)
        if (!strcmp(outcome, texts[i][0])) return texts[i][1];
    return NULL;
}
}
#endif
