#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# build the gearbox and MOST tunnel host checks
set -eu
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
APP="$ROOT/apps/engine-temperatures/gearbox"
MOST="$ROOT/platform/most-dsi"
TUNNEL="$MOST/tunnel"
export LC_ALL=C

g++ -std=c++11 -Wall -Wextra -Werror -I"$ROOT" -I"$MOST" \
    "$TUNNEL/test_tunnel_host.cpp" "$TUNNEL/tunnel.cpp" -o test_gearbox_tunnel
./test_gearbox_tunnel
g++ -std=c++11 -Wall -Wextra -Werror -I"$ROOT" -I"$MOST" -pthread -Wl,--wrap=clock_gettime \
    "$TUNNEL/transport/test_transport_host.cpp" "$TUNNEL/transport/transport.cpp" \
    "$TUNNEL/transport/events.cpp" "$TUNNEL/tunnel.cpp" -o test_gearbox_transport
./test_gearbox_transport
for test in session stop; do
    g++ -std=c++11 -Wall -Wextra -Werror -I"$ROOT" -I"$MOST" \
        "$APP/test_${test}_host.cpp" "$APP/session.cpp" "$APP/stats.cpp" -o "test_gearbox_$test"
    "./test_gearbox_$test"
done
g++ -std=c++11 -Wall -Wextra -Werror -I"$ROOT" -I"$MOST" \
    "$APP/test_runtime_host.cpp" "$APP/options.cpp" "$APP/records.cpp" "$APP/heartbeat.cpp" -o test_gearbox_runtime
./test_gearbox_runtime
g++ -std=c++11 -Wall -Wextra -Werror -I"$ROOT" \
    "$TUNNEL/lock/test_lock_host.cpp" "$TUNNEL/lock/lock.cpp" -o test_gearbox_lock
./test_gearbox_lock
