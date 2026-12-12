// SPDX-License-Identifier: GPL-3.0-only
// collect passive engine speed and selector observations
namespace {

enum { EngineSpeed = 0xcd0, Gear = 0x228, ShiftIndicator = 0xcc2, Vehicle = 0x05 };
const uint32_t minute_ms = 60000;

struct SpeedStats {
    uint32_t frames, malformed, distinct, gaps, max_gap_ms, start_ms, last_ms;
    uint32_t histogram[minute_ms];
    uint8_t values[8192];

    void record(int word, bool valid, uint32_t at_ms);
    void log() const;
};

void SpeedStats::record(int word, bool valid, uint32_t at_ms)
{
    if (!valid) ++malformed;
    if (word >= 0 && word != 0xffff) {
        const unsigned bit = 1u << (word % 8);
        if (!(values[word / 8] & bit)) ++distinct;
        values[word / 8] |= bit;
    }
    const uint32_t gap_ms = at_ms - last_ms;
    if (frames && gap_ms < minute_ms) {
        ++histogram[gap_ms];
        ++gaps;
        if (gap_ms > max_gap_ms) max_gap_ms = gap_ms;
    }
    ++frames;
    last_ms = at_ms;
}

void SpeedStats::log() const
{
    unsigned middle = 0, upper = 0, total = 0;
    for (unsigned gap_ms = 0; gaps && gap_ms <= max_gap_ms; ++gap_ms) {
        total += histogram[gap_ms];
        if (total <= (gaps - 1) / 2) middle = gap_ms + 1;
        if (total > gaps / 2) {
            upper = gap_ms;
            break;
        }
    }
    printf("[shift] CD0 samples=%u distinct=%u invalid=%u median_gap_ms=%.1f max_gap_ms=%u\n",
           frames, distinct, malformed, (middle + upper) / 2.0, max_gap_ms);
}

struct SelectorEvent { unsigned function, value; uint32_t at_ms; };
struct ShiftInput {
    shift::Sample sample;
    unsigned host;
    uint32_t started_ms, previous_ms;
    int previous_rpm;
    unsigned previous_dst, previous_word;
    int observed_gear, observed_indicator;
    SpeedStats stats[2];
    unsigned window;
    enum { event_capacity = 128 };
    SelectorEvent events[event_capacity];
    unsigned head, queued, dropped;
    void invalidate();
    void receive(const nbt::most::View& m, const shift::Config& config);
    void selector(const nbt::most::View& m);
};

void ShiftInput::invalidate()
{
    sample.rpm = sample.gear = previous_rpm = -1;
    observed_gear = observed_indicator = -1;
    previous_word = 0x10000;
    ++sample.reset_epoch;
}

void ShiftInput::selector(const nbt::most::View& m)
{
    int& current = m.fkt == Gear ? observed_gear : observed_indicator;
    const int value = m.len == 1 ? m.data[0] : -2;
    if (current == value) return;
    current = value;
    if (m.fkt == Gear) {
        sample.gear = value >= 0 && value <= 15 ? value : -1;
        ++sample.gear_epoch;
        sample.rpm = -1;
    }
    if (queued == event_capacity) {
        ++dropped;
        return;
    }
    SelectorEvent& event = events[(head + queued++) % event_capacity];
    event.function = m.fkt;
    event.value = value < 0 ? 0x100 : value;
    event.at_ms = m.rxMs - started_ms;
}

void ShiftInput::receive(const nbt::most::View& m, const shift::Config& config)
{
    if (!host || m.src != host || m.fblock != Vehicle || m.inst != 0 || m.op != nbt::most::kOpStatus) return;
    if (m.fkt != EngineSpeed) {
        selector(m);
        return;
    }
    const int word = m.len == 2 ? (m.data[0] << 8) | m.data[1] : -1;
    const uint32_t gap_ms = m.rxMs - previous_ms;
    if (word >= 0 && static_cast<unsigned>(word) == previous_word && m.dst != previous_dst && gap_ms <= 5)
        return;
    const int rpm = shift::decodeRpm(m.data, m.len);
    const bool valid = shift::plausibleRpm(rpm, gap_ms > config.stale_ms ? -1 : previous_rpm, gap_ms);
    stats[window].record(word, valid, m.rxMs);
    sample.rpm = valid ? rpm : -1;
    if (!valid) ++sample.reset_epoch;
    sample.at_ms = previous_ms = m.rxMs;
    previous_rpm = rpm >= 0 && rpm <= 8000 ? rpm : -1;
    previous_word = word;
    previous_dst = m.dst;
}

} // namespace
