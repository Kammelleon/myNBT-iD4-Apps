// SPDX-License-Identifier: GPL-3.0-only
// the name and password that the phone project's nbt_wifi writes down for the head unit's own Wi-Fi
#ifndef APPS_CAR_WIFI_PAGE_NETWORK_HPP
#define APPS_CAR_WIFI_PAGE_NETWORK_HPP
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

namespace car_wifi {
struct Network {
    enum { code_size = 2 * (32 + 63) + 22 };
    char name[33], password[64];

    Network() { clear(); }
    void clear() { memset(this, 0, sizeof *this); }

    bool read(const char* path) {
        clear();
        char text[512];
        const int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) return false;
        const ssize_t size = ::read(fd, text, sizeof text - 1);
        close(fd);
        if (size <= 0) return false;
        text[size] = 0;
        if (line(text, "ssid ", name, sizeof name) && line(text, "passphrase ", password, sizeof password)) return true;
        clear();
        return false;
    }

    // what a phone's camera reads from a QR code to join
    void code(char (&text)[code_size]) const {
        char* end = add(text, "WIFI:T:WPA;S:");
        end = add(escape(end, name), ";P:");
        add(escape(end, password), ";;");
    }

private:
    static char* add(char* end, const char* part) { return strcpy(end, part) + strlen(part); }
    static char* escape(char* end, const char* value) {
        for (; *value; *end++ = *value++)
            if (strchr("\\;,:\"", *value)) *end++ = '\\';
        return end;
    }
    static bool line(const char* text, const char* key, char* value, unsigned room) {
        const unsigned skip = strlen(key);
        while (strncmp(text, key, skip)) {
            text = strchr(text, '\n');
            if (!text) return false;
            ++text;
        }
        text += skip;
        unsigned size = 0;
        while (text[size] && text[size] != '\r' && text[size] != '\n') ++size;
        if (!size || size >= room) return false;
        memcpy(value, text, size);
        value[size] = 0;
        return true;
    }
};
}
#endif
