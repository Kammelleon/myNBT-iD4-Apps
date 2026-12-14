# AirPlay Screen Cloning for iPhone

This receiver mirrors video and sound. It requires the **Wireless Raspberry Pi 3 A+ board** and a wide
1280 × 480 NBT display. It shares the phone package with Android Auto and CarPlay. Only one video
source can run at a time.
Protected content may appear black. Use the receiver only while parked.

## Prepare the board

1. Set up the [wireless bridge](../README.md) first. Use a power supply away from the head unit, with home
   Internet access. The installer targets 32-bit Raspberry Pi OS (armhf), with Avahi, Python 3, curl, the Pi
   H.264 encoder on `/dev/video11` and GStreamer base, good, bad and libav plugins.
2. In `raspberry-pi-3a-plus`, if the root overlay is active, run `sudo bash read-only-root.sh off` and reboot
   the board. Check that the real root and boot partition are writable.
3. Run `sudo bash install-mirror.sh on`. It installs UxPlay and private libraries under `/opt/nbt-mirror`,
   updates the Pi mode watcher and enables `nbt-mirror.service`. Retain the private 32-character board code.
   Reinstalling keeps it. The code is available locally with `sudo cat /var/lib/nbt-pi/mirror.key`.
4. Restore the overlay with `sudo bash read-only-root.sh on` if used, then reboot the board to load the
   updated watcher. Check `systemctl is-active nbt-mirror nbt-pi-mode`. At home the service waits silently.

## Install or change the phone package

- Open Android Auto and CarPlay in the matching Apps Manager build and connect to the head unit.
  Leave **AirPlay Screen Cloning (iPhone)** unchecked for standard phone projection.
- To enable it, check the box and paste the board code. Choose **Install** for a fresh package or
  **Apply changes** for an existing slot-based installation. Follow the normal package restart instructions.
  The selection takes effect when the new slot starts.
- During an update, leave the code blank to retain an existing pairing. To change boards, enter a new code.
  To disable mirroring, clear the checkbox and apply the change. The previous slot retains its own settings
  for rollback. To disable the Pi receiver as well, run `sudo bash install-mirror.sh off` on a writable
  board with bench power. This leaves the board code intact.
- Keep the board code private. The Manager writes the 16-byte key into the target slot with mode 0600.
  It is separate from the temporary six-digit AirPlay password.

## Start a session

1. Connect the board to the NBT USB port. Wait for the wireless session. Leave the automatic transmission
   in Park with the vehicle stationary and parking assistance off. Use the default full-screen setting with the hardware decoder enabled.
2. Open the phone page, press OPTION, then choose **Settings → AirPlay Screen Cloning**.
   The Pi pauses its CarPlay relay. If iOS leaves the board's Wi-Fi, reconnect to the board's access point.
3. Open iPhone Control Center, choose **Screen Mirroring** (two overlapping rectangles) and select
   **BMW Mirror**. Enter the six-digit password on the head unit. Photo sharing is a different operation.
   Any iPhone can do this: one that is not paired with the board first joins the `NBT-CarPlay` Wi-Fi with
   the passphrase set by `../set-wifi-password.sh`.
4. Rotate the phone as needed. The Pi fits the entire image into a fixed 1280 × 480 square-pixel frame.
   Black side bars are part of the encoded video. The margins can differ by up to three pixels after
   chroma alignment. Apps that lock orientation keep their own layout.
5. Press BACK to leave, or stop mirroring on the phone. The relay resumes after the session closes.
   If a session ends, select the option again to start a new one.

## Data path and checks

The HMI requests fresh gear, actual speed and parking assistance values. It refreshes a short-lived
permission only while its terminal page is focused and visible. A negative reading, missing data,
loss of focus, BACK or a decoder failure ends permission. There is no automatic mirror resume.

The supervisor switches the wireless CarPlay process to a dedicated USB NCM listener on TCP 7162.
Update the board and phone package together. The MIR2 handshake rejects older receivers. Both ends
authenticate random challenges. A keyed BLAKE2b tag covers the sequence number, length and payload.
The length's high bit marks audio. A zero length is a heartbeat. USB carries both streams unencrypted.
UxPlay feeds H.264 over loopback RTP.
GStreamer decodes on the CPU, scales with borders and re-encodes with the Pi hardware encoder.
The Pi checks progressive dimensions and sends Annex B access units. The head unit checks the session
and routes them through the existing FIFO and hardware decoder. No second decoder or BMW graphics
library replacement is required.

UxPlay sends decoded stereo PCM (48 kHz, S16LE) over loopback UDP. The bridge sends 20 ms blocks on
the same TCP connection, dropping late audio under load. Audio starts only after a picture. On audible
input, `nbt_carplay` opens the CarPlay media output and feeds its queue, converting to 44.1 kHz when
needed. The 60 ms reserve helps offset the 25 ms video jitter buffer and picture processing.
The knob follows the usual automatic source and restoration settings. Silent sessions leave the source
alone. If audio fails, video continues. Half a second without a fresh picture suspends audio.
The receiver retains the 20-second picture timeout for ending an idle session.

Run `python3 mirror/test_sound.py` on a host to check the loopback and record format.
Run `python3 mirror/test_rotation.py` with FFmpeg on the Pi while the receiver is idle. It uses synthetic
portrait, landscape and portrait frames and checks both margins, aspect ratio and full image height.
For integration, verify the USB handoff, displayed password, rotation, BACK, loss of eligibility, camera
priority and return to normal projection on the target hardware before relying on the feature.
Start on radio. Check that a silent screen leaves it playing, then mirror a clip with visible claps.
Compare claps with the picture at the start and several minutes later (target within 150 ms).
Check that BACK, loss of Park, stopping on the phone and disconnecting the board all stop sound
with the picture and restore the prior source with automatic switching and restoration enabled.

### Linux host tests

From the repository root with the local Monocypher sources, run in Bash with GCC and Python 3.9+.

```bash
app=apps/android-auto-and-carplay
cpdir=$app/carplay
mono=local/monocypher-4.0.2/src
work=$(mktemp -d)
flags="-std=gnu99 -I. -O1 -ffunction-sections -fdata-sections -Wl,--gc-sections -pthread"
gcc $flags -I"$mono" "$cpdir"/mirror/{test_session_host,session}.c "$mono/monocypher.c" -o "$work/reader"
python3 -B "$app/tools/wireless-bridge/raspberry-pi-3a-plus/mirror/test_sound.py" "$work/reader"
gcc $flags "$cpdir"/audio/{test_mirror_host,stream_in,queue}.c -o "$work/pcm"
for rate in 44100 48000; do
    for fault in 0 1 2 3 4; do "$work/pcm" "$rate" "$fault" || exit 1; done
done
```

The reader verifies interleaved records and rejects tampering, truncation and replay. The PCM cases cover
normal playback, failed preparation, failed open, failed write and overflow, each with teardown.
