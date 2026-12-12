<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- operation, timing accuracy and verification of the acceleration screen -->

# Boost Sport acceleration

The large digits show elapsed seconds for the foreground run and hold the finished time. Road speed is the latest
valid whole-km/h reading from Boost Sport. The right column keeps the last and quickest completed times for each
interval. The segmented strip shows progress through the displayed speed interval. The chart plots the sampled
speed against time since the lower crossing, with the interval bounds on the vertical scale. An aborted run keeps
its partial trace and leaves the large timer blank. A missing speed appears as a dash.

Stop and hold 0 km/h for at least one sampled second until the screen reads **READY**, then drive through
100 km/h to time a launch. Rolling timing starts on the upward crossing of 80 or 100 km/h and ends at 120 or
200 km/h respectively. Use a closed course for performance runs. The intervals can overlap. The oldest active
run gets the large timer, and a completed run can hold it for one second before an overlapping run takes over.
At standstill, the ready screen can show the previous launch trace in muted gray. An aborted attempt leaves the
last and best completed results available in the table.

## Timing and accuracy

The logic uses the monotonic request timestamp and interpolates each crossing between adjacent valid samples in
integer milliseconds. The launch uses the last zero-speed sample as the lower crossing, so actual motion can
begin anywhere between that sample and the first positive one. Last and best are stored in milliseconds, with
the screen rounding to the nearest tenth of a second. Best compares the stored durations, so two displayed
times can tie while one has a shorter estimate.

At the usual 200 ms cadence each crossing is bracketed by about 0.2 s. Linear interpolation can narrow the
estimate when speed changes smoothly. The two brackets alone can contribute up to about 0.4 s of timing error
at that cadence if the true crossings lie at the less favorable ends. Display rounding adds up to 0.05 s.
Whole-km/h quantization is more consequential when acceleration is slow. For example, a 0.5 km/h rounding
error at 2 km/h per second shifts a crossing estimate by 0.25 s. A few tenths is a reasonable working
expectation in smooth runs with fresh samples. Irregular spacing, repeated readings and latency in the speed
feed can increase the error. A drive against a synchronized reference is needed to measure actual error,
signal latency and cadence, as well as chart readability and rendering cost on the head unit.

An interval aborts after a sample gap over 650 ms, which allows about three normal request intervals before
discarding the bracket. A missing or out-of-range reading (outside 0–350 km/h) also breaks the bracket. A drop
of 4 km/h from the peak, a return to zero, two seconds without a higher speed, or a run beyond 120 seconds
ends the attempt. The four-km/h threshold leaves room for whole-km/h jitter. The bounded trace retains both
ends and thins older samples for long runs.

## Module and verification

Zero-initialize an `AccelerationState` and pass each request's stamp, `SportData.kmh` and
`(SportData.valid & SPORT_KMH) != 0` to `acceleration_sample`. Use `acceleration_expire` with that same clock
when polling without a fresh request. The state contains only values and can be copied within the same ABI.
The PNG entry point uses serial scratch storage, as does the existing Sport panel renderer, and returns the
byte count or zero. The build copies the original `panel/encode.h` verbatim into generated module headers so
the repository's private-header rule is respected while both screens use identical encoder settings.

From the worktree root in PowerShell, use the bundled Pillow and Windows fonts to build the QNX object and
prepare the generated C drawing inputs. The Docker suite uses the image's zlib runtime and the SDK's public
zlib headers, staged under `build/`. Its Python decodes the encoder's RGBA PNGs with the standard library.

```powershell
$env:PYTHONPATH = Join-Path $PWD 'build/deps'
$screen = 'apps/boost-sport/screens/acceleration'
python -B "$screen/build.py"
$env:DOCKER_CONFIG = Join-Path $PWD 'build/docker-acceleration'
New-Item -ItemType Directory -Force $env:DOCKER_CONFIG, 'build/acceleration/zlib' | Out-Null
$sdk = 'C:/QNX650/target/qnx6/usr/include'
Copy-Item -LiteralPath "$sdk/zlib.h","$sdk/zconf.h" -Destination 'build/acceleration/zlib'
$ref = 'c34a442c704adbf25d16e310db6091bcc40b3c19'
$source = "https://raw.githubusercontent.com/COVESA/cdsp/$ref/examples/vehicle-speed-downsample-iotdb"
Invoke-WebRequest -UseBasicParsing "$source/vehicle_speed_rl_dataset.csv" -OutFile 'build/acceleration/recorded.csv'
$env:MSYS_NO_PATHCONV = '1'
$hostSuite = 'cd /src; TMPDIR=/src/build/acceleration python3 -B ' + "$screen/test_host.py"
docker run --rm -v "${PWD}:/src" qnx-open-host sh -c $hostSuite
python -B "$screen/previews.py"
python -B tools/check/ratchet.py
```

The recorded replay takes the first speed sample at least 200 ms after the preceding selected sample and
rounds to whole km/h. RemotiveLabs recorded the drive and COVESA provides the source CSV in its
[vehicle-speed downsample example](https://github.com/COVESA/cdsp/tree/main/examples/vehicle-speed-downsample-iotdb).
The download is optional: without `build/acceleration/recorded.csv` the suite skips the recorded replay.
The replay exercises standstill, an upward 80 km/h crossing and an abort. Synthetic sequences cover completed
runs through 200 km/h and data faults. The rendering harness also fills both result columns and draws a
96-point zigzag to exercise compression against the 128 KiB page limit.

The relocatable QNX object is `build/acceleration/acceleration.o`. The C harness writes the four bare PNGs to
`build/`. The preview script composites those files at (128, 80) on `build/backdrop.png` and saves the
1280 × 480 previews in `docs/images/`.
