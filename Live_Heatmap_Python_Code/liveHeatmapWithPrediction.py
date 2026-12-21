"""
liveHeatmapWithPrediction.py - live debug window for the gesture board.

Reads the USB serial port of the ML board WHILE it runs I2C_gesture_inference_avg3_claude.ino and shows,
in one window:
  - the 8x8 thermal heatmap (from the 64-number lines the sketch prints when PRINT_HEATMAP_FRAME = true)
  - raw prediction: what the model said on its own this frame
  - avg prediction: the voted answer (average of the last 3 predictions) - this is what gets sent
  - bar chart of the AVERAGED confidence score of every class (the dashed line is the 0.5 threshold)
  - the I2C code actually sent to the graphics board

Usage:  python liveHeatmapWithPrediction.py            (uses PORT below)
        python liveHeatmapWithPrediction.py COM5       (use another port)

Close the Arduino Serial Monitor first: only one program can use the COM port.
Close this window (or press Ctrl+C) before uploading a new sketch.

Based on liveHeatmapFromSerialPort.py (Jeba / Hari / Claude). 12/06/2026 - written by Claude.
"""

import re
import sys
import time

import numpy as np
import serial
import matplotlib.pyplot as plt

PORT = sys.argv[1] if len(sys.argv) > 1 else "COM9"
BAUD = 115200

CONFIDENCE_THRESHOLD = 0.5      # must match AVG_CONFIDENCE_MIN in the sketch (only used for the dashed line)
BACKLOG_BYTES = 2000            # each frame is ~550 bytes; if more than ~3 frames are waiting, drop the backlog

# Same numbers as the HAND_GESTURES enum in the sketch (shared contract with the graphics board)
GESTURE_NAMES = {0: "IDLE", 1: "PALM", 2: "FINGER_UP", 3: "FINGER_SIDE", 4: "PEACE"}

# A status line from the sketch looks like:
#   raw=palm  avg=palm   (finger_side=0.01 finger_up=0.02 idle=0.10 palm=0.85 peace_sign=0.02)  -> I2C code 1
STATUS_RE = re.compile(r"raw=(\S+)\s+avg=(\S+)\s+\((.*)\)\s+->\s+I2C code\s+(\d+)")
SCORE_RE = re.compile(r"([A-Za-z_]+)=([0-9.]+)")


def parse_heatmap(line):
    """Return an 8x8 array if the line is exactly 64 comma-separated numbers, else None."""
    if "," not in line:
        return None
    try:
        pixels = [float(v) for v in line.split(",")]
    except ValueError:
        return None
    if len(pixels) != 64:
        return None
    # UP = the sensor edge with "AMG8833" written on it (display only!)
    return np.flipud(np.array(pixels).reshape((8, 8)))


def parse_status(line):
    """Return (raw_label, avg_label, [(class, score), ...], i2c_code) or None."""
    m = STATUS_RE.search(line)
    if not m:
        return None
    scores = [(name, float(val)) for name, val in SCORE_RE.findall(m.group(3))]
    return m.group(1), m.group(2), scores, int(m.group(4))


def build_window():
    fig = plt.figure(figsize=(11, 5))
    grid = fig.add_gridspec(1, 2, width_ratios=[1, 1.15], left=0.06, right=0.97, top=0.76, bottom=0.12, wspace=0.35)

    ax_heat = fig.add_subplot(grid[0, 0])
    image = ax_heat.imshow(np.zeros((8, 8)), cmap="inferno", interpolation="nearest", vmin=20, vmax=40)
    fig.colorbar(image, ax=ax_heat, label="Temperature (°C)", fraction=0.046, pad=0.04)
    ax_heat.set_title("Thermal camera")
    ax_heat.set_xlabel("Pixel column")
    ax_heat.set_ylabel("Pixel row")

    ax_bars = fig.add_subplot(grid[0, 1])
    ax_bars.set_xlim(0, 1)
    ax_bars.set_xlabel("Averaged confidence score")
    ax_bars.axvline(CONFIDENCE_THRESHOLD, color="gray", linestyle="--", linewidth=1)
    ax_bars.set_title("Class scores (average of last 3 predictions)")

    # Big text lines above the plots
    text_raw = fig.text(0.06, 0.93, "raw (this frame): -", fontsize=14)
    text_avg = fig.text(0.06, 0.86, "avg (voted): -", fontsize=14, fontweight="bold")
    text_sent = fig.text(0.60, 0.89, "sent over I2C: -", fontsize=14)
    return fig, image, ax_heat, ax_bars, text_raw, text_avg, text_sent


def run(ser):
    plt.ion()
    fig, image, ax_heat, ax_bars, text_raw, text_avg, text_sent = build_window()

    bars = None            # created when the first status line arrives (we learn the class names then)
    bar_texts = []
    status_seen = False
    shown = 0
    t0 = time.perf_counter()

    try:
        while plt.fignum_exists(fig.number):
            # If we are behind, throw the backlog away so we show the newest data.
            if ser.in_waiting > BACKLOG_BYTES:
                ser.reset_input_buffer()

            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if not line:
                continue

            frame = parse_heatmap(line)
            status = parse_status(line) if frame is None else None
            if frame is None and status is None:
                continue    # some other text (e.g. "Ready." or a half line after dropping the backlog)

            if frame is not None:
                image.set_data(frame)
                if status_seen:
                    continue    # the status line for this frame arrives next; draw once, then
                # (no status lines yet, e.g. during the first 0.3 s or if the sketch only prints frames)

            if status is not None:
                status_seen = True
                raw_label, avg_label, scores, code = status

                if bars is None:
                    names = [n for n, _ in scores]
                    bars = ax_bars.barh(range(len(names)), [0] * len(names), color="steelblue")
                    ax_bars.set_yticks(range(len(names)))
                    ax_bars.set_yticklabels(names)
                    ax_bars.invert_yaxis()      # first class at the top
                    bar_texts = [ax_bars.text(0.01, i, "", va="center", fontsize=9, color="white")
                                 for i in range(len(names))]

                best = max(range(len(scores)), key=lambda i: scores[i][1])
                for i, (name, value) in enumerate(scores):
                    bars[i].set_width(value)
                    bars[i].set_color("tab:green" if i == best and value >= CONFIDENCE_THRESHOLD else "steelblue")
                    bar_texts[i].set_text(f"{value:.2f}")
                    bar_texts[i].set_x(max(value - 0.01, 0.01))
                    bar_texts[i].set_ha("right" if value > 0.12 else "left")
                    bar_texts[i].set_color("white" if value > 0.12 else "black")

                text_raw.set_text(f"raw (this frame): {raw_label}")
                text_avg.set_text(f"avg (voted): {avg_label}")
                text_avg.set_color("tab:green" if avg_label not in ("idle", "uncertain") else "dimgray")
                text_sent.set_text(f"sent over I2C: {code} = {GESTURE_NAMES.get(code, '?')}")

            fig.canvas.draw_idle()
            fig.canvas.flush_events()
            plt.pause(0.001)

            shown += 1
            now = time.perf_counter()
            if now - t0 >= 1.0:
                ax_heat.set_title(f"Thermal camera - {shown / (now - t0):.1f} frames/s")
                shown = 0
                t0 = now

    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    port = serial.Serial(PORT, BAUD, timeout=2)
    try:
        run(port)
    finally:
        port.close()
        plt.close("all")
