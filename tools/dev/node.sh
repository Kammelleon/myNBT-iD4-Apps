#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Runs a command with Node in a container that sees this repository and nothing else of the computer.
# PREVIEW=1 publishes port 8080 to this computer only, for the phone app in a browser.
# SIM_CAR=open publishes the ports of the simulated car, SIM_CAR=locked keeps SSH on this computer.
# SIM_CAR=here publishes all of them to this computer only, for an emulator.
# The network reaches that car's shell, so its container sees only the files it needs and changes none.
set -eu

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
image=mynbt-node
volume=mynbt-node-modules

[ $# -gt 0 ] || { echo "usage: tools/dev/node.sh <command...>" >&2; exit 2; }

docker build --quiet --tag "$image" "$here" >/dev/null

command_count=$#
case "${SIM_CAR:-}" in
  '') ;;
  open)
    case " $* " in *" --built-in-password "*)
      echo "SIM_CAR=open is for everyone in the network: leave out --built-in-password, or take SIM_CAR=locked" >&2
      exit 2 ;;
    esac
    set -- "$@" --publish 6811:6811/udp --publish 6801:6801 --publish 2222:2222 ;;
  # a published port accepts connections even when nothing listens behind it: sim_car_port.py opens it to a phone
  locked) set -- "$@" --publish 6811:6811/udp --publish 6801:6801 --publish 127.0.0.1:2222:2222 ;;
  here) set -- "$@" --publish 127.0.0.1:6811:6811/udp --publish 127.0.0.1:6801:6801 --publish 127.0.0.1:2222:2222 ;;
  *) echo "SIM_CAR is open, locked or here" >&2; exit 2 ;;
esac
[ -z "${PREVIEW:-}" ] || set -- "$@" --publish 127.0.0.1:8080:8080
if [ -t 0 ] && [ -t 1 ]; then set -- "$@" --interactive --tty; fi

if [ -n "${SIM_CAR:-}" ]; then
  for path in package.json manager apps platform build/payload; do
    [ ! -e "$root/$path" ] || set -- "$@" --volume "$root/$path:/work/$path:ro"
  done
  set -- "$@" --volume "$volume:/work/node_modules:ro"
else
  # git and this script run outside the container, so nothing inside may change them
  # all of tools/ is mounted, because the parent of a mounted folder can still be renamed
  set -- "$@" --volume "$root:/work" --volume "$volume:/work/node_modules" \
    --volume "$root/.git:/work/.git:ro" --volume "$root/tools:/work/tools:ro"
fi

# the options were appended after the command: move the command behind them
set -- "$@" "$image"
while [ "$command_count" -gt 0 ]; do
  set -- "$@" "$1"
  shift
  command_count=$((command_count - 1))
done

exec docker run --rm --init --cap-drop ALL --security-opt no-new-privileges "$@"
