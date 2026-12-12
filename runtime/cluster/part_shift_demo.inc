// SPDX-License-Identifier: GPL-3.0-only
// validate the timed demo and check for a running cluster writer
namespace {

bool validShiftDuration(const char* value)
{
    if (!value || !*value) return false;
    for (const char* digit = value; *digit; ++digit) {
        if (*digit < '0' || *digit > '9') return false;
    }
    const long seconds = strtol(value, NULL, 10);
    return seconds > 0 && seconds <= 3600;
}

bool soleClusterWriter()
{
    FILE* processes = popen("pidin arg", "r");
    if (!processes) return false;
    const unsigned self = getpid();
    bool seen_self = false, other_writer = false;
    char line[1024];
    while (fgets(line, sizeof line, processes)) {
        unsigned pid;
        char executable[512];
        if (sscanf(line, "%u %511s", &pid, executable) != 2) continue;
        const char* slash = strrchr(executable, '/');
        if (pid == self) seen_self = true;
        else if (!strcmp(slash ? slash + 1 : executable, "nbt_cluster")) other_writer = true;
    }
    return pclose(processes) == 0 && seen_self && !other_writer;
}

} // namespace
