// SPDX-License-Identifier: GPL-3.0-only
// select the foreground interval and its driver-facing status
#ifndef APPS_BOOST_SPORT_SCREENS_ACCELERATION_VIEW_H
#define APPS_BOOST_SPORT_SCREENS_ACCELERATION_VIEW_H

enum ViewStatus { VIEW_READY, VIEW_RUNNING, VIEW_DONE, VIEW_ABORTED, VIEW_STALLED, VIEW_WAITING };
enum ViewDetail { VIEW_LAUNCH, VIEW_ROLLING, VIEW_BEST, VIEW_GAP, VIEW_MISSING, VIEW_HOLD = 10, VIEW_NO_DETAIL };

typedef struct {
    unsigned interval, status, detail, color;
    int show_trace;
} View;

static unsigned foreground(const AccelerationState *state)
{
    unsigned active = ACC_INTERVALS, ended = ACC_INTERVALS, i;
    for (i = 0; i < ACC_INTERVALS; ++i) {
        const AccelerationRun *run = &state->runs[i];
        if (run->phase == ACC_RUNNING) {
            if (active == ACC_INTERVALS || run->start_ms < state->runs[active].start_ms)
                active = i;
        } else if (run->phase != ACC_WAITING && (ended == ACC_INTERVALS ||
                   run->end_ms > state->runs[ended].end_ms ||
                   (run->end_ms == state->runs[ended].end_ms && run->start_ms < state->runs[ended].start_ms))) {
            ended = i;
        }
    }
    if (active == ACC_INTERVALS)
        return ended == ACC_INTERVALS ? ACC_LAUNCH : ended;
    if (ended != ACC_INTERVALS && state->runs[ended].phase == ACC_DONE &&
        state->runs[active].start_ms <= state->runs[ended].end_ms &&
        state->sample_ms - state->runs[ended].end_ms < 1000)
        return ended;
    return active;
}

static View select_view(const AccelerationState *state)
{
    View view = {ACC_LAUNCH, VIEW_WAITING, VIEW_MISSING, 0, 0};
    const AccelerationRun *run;
    if (state->armed) {
        view.status = VIEW_READY;
        view.detail = VIEW_LAUNCH;
        view.show_trace = state->runs[ACC_LAUNCH].count != 0;
        return view;
    }
    view.interval = foreground(state);
    run = &state->runs[view.interval];
    view.show_trace = run->phase != ACC_WAITING;
    if (run->phase == ACC_RUNNING || run->phase == ACC_DONE) {
        view.status = run->phase == ACC_RUNNING ? VIEW_RUNNING : VIEW_DONE;
        view.detail = run->phase == ACC_DONE && run->new_best ? VIEW_BEST : VIEW_NO_DETAIL;
        view.color = run->phase == ACC_DONE;
    } else if (run->phase == ACC_ABORTED) {
        view.status = run->reason == ACC_STALLED ? VIEW_STALLED : VIEW_ABORTED;
        view.detail = VIEW_GAP + run->reason - ACC_GAP;
        view.color = run->reason == ACC_STALLED ? 2 : 3;
    } else if (state->valid) {
        view.status = state->kmh ? VIEW_READY : VIEW_WAITING;
        view.detail = state->kmh ? VIEW_ROLLING : VIEW_HOLD;
    }
    return view;
}

#endif
