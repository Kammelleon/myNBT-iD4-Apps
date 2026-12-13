#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build and run every app's host tests with the system g++ (Linux, or the qnx-open-host container).
# usage: tools/test/run_host_tests.sh   (from anywhere in the repository)
set -eu
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
cd "$WORK"
mkdir -p out
F="-Wall -Wextra -Werror -I$ROOT"
P="$ROOT/apps/boost-and-torque"

run() { echo "== $1"; "./$1"; }

CLUSTER="$ROOT/runtime/cluster"
g++ -std=c++03 $F "$CLUSTER/shift/test_shift_host.cpp" "$CLUSTER/shift/config.cpp" "$CLUSTER/shift/stages.cpp" -o test_shift_host
run test_shift_host
g++ -std=c++03 $F "$CLUSTER/shift_hud/test_hud_host.cpp" "$CLUSTER/shift_hud/hud.cpp" "$CLUSTER/shift_hud/pending.cpp" -o test_shift_hud_host
run test_shift_hud_host
MOST="$ROOT/platform/most-dsi"
g++ -std=c++11 $F -Wno-overflow -I"$MOST" -pthread -Wl,--wrap=clock_gettime,--wrap=usleep \
    -Wl,--wrap=_ZNK3nbt4most6Client5stateEv,--wrap=_ZNK3nbt4most6Client8deviceIdEv \
    -Wl,--wrap=_ZN3nbt4most6Client4sendERKNS0_3MsgE "$CLUSTER/test_shift_runtime_host.cpp" \
    "$CLUSTER/shift/"config.cpp "$CLUSTER/shift/"stages.cpp "$CLUSTER/shift_hud/"hud.cpp \
    "$CLUSTER/shift_hud/"pending.cpp "$MOST/"dsi_client.cpp "$MOST/most/"client.cpp -ldl -o test_shift_runtime_host
run test_shift_runtime_host

for t in test_dial_values_host test_shown_dials_host test_startup_guard_host test_torque_host; do
    g++ -std=c++03 $F -pthread "$P/page/$t.cpp" -o "$t"
    run "$t"
done
g++ -std=c++03 $F "$ROOT/apps/engine-temperatures/page/test_temperatures_host.cpp" -o test_temperatures_host
run test_temperatures_host
TEMP="$ROOT/apps/engine-temperatures/page"
g++ -std=c++03 $F "$TEMP/test_warmup_host.cpp" "$TEMP/warmup.cpp" -o test_warmup_host
run test_warmup_host
EXCHANGE="$TEMP/../exchange"
g++ -std=c++03 $F "$EXCHANGE/test_exchange_host.cpp" "$EXCHANGE/exchange.cpp" -o test_temperature_exchange
run test_temperature_exchange
sh "$TEMP/../painter/test_host.sh" "$ROOT/apps/engine-temperatures/painter"
g++ -std=c++03 $F -pthread "$TEMP/test_display_host.cpp" "$TEMP/warmup.cpp" "$EXCHANGE/exchange.cpp" \
    -o test_temperature_display
run test_temperature_display
FAULTS="$ROOT/apps/fault-codes/page"
g++ -std=c++03 $F "$FAULTS/test_records_host.cpp" "$FAULTS/records.cpp" -o test_fault_records_host
run test_fault_records_host
g++ -std=c++03 $F "$FAULTS/test_permission_host.cpp" -o test_fault_permission_host
run test_fault_permission_host
for test in test_page_host test_page_review_host; do
    g++ -std=c++03 $F -pthread -Wl,--wrap=clock_gettime,--wrap=unlink \
        -Wl,--wrap=pthread_cond_timedwait,--wrap=pthread_mutex_lock \
        "$FAULTS/$test.cpp" "$FAULTS/records.cpp" "$FAULTS/page.cpp" "$FAULTS/subscriptions.cpp" \
        "$FAULTS/draw.cpp" "$FAULTS/operations.cpp" "$FAULTS/timers.cpp" -o "$test"
    run "$test"
done
for t in test_pending_request_host test_read_schedule_host; do
    g++ -std=c++11 $F "$P/reader/$t.cpp" -o "$t"
    run "$t"
done
g++ -std=c++11 $F -I"$ROOT/platform/most-dsi" -pthread -Wl,--wrap=clock_gettime "$P/reader/test_most_transport_host.cpp" \
    "$P/reader/most_transport.cpp" "$P/reader/most_transport_events.cpp" -o test_most_transport_host
run test_most_transport_host
SPORT="$ROOT/apps/boost-sport"
ACC="$SPORT/screens/acceleration"
gcc -std=c99 $F -c "$ACC/acceleration.c" "$ACC/view.c"
gcc -std=c99 $F "$ACC/test_logic.c" acceleration.o -o test_acceleration
run test_acceleration </dev/null
for t in page/test_timer_host reader/test_reader_host reader/test_masks_host page/test_scales_host \
         page/test_values_host page/test_poll_host page/test_lifecycle_host page/test_faults_host \
         page/test_session_host page/test_display_host; do
    g++ -std=c++11 $F -pthread -I"$ROOT/platform/most-dsi" "$SPORT/$t.cpp" acceleration.o view.o -o sport_test
    echo "$t"
    run sport_test
done
sh "$ROOT/apps/fault-codes/reader/test_host.sh"
sh "$ROOT/apps/engine-temperatures/gearbox/test_host.sh"
echo "all host tests passed"
