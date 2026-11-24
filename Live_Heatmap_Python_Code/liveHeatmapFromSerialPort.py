"""
Python script to display a live heatmap of the sensor readings, WHILE thermalCamera.ino runs on the microcontroller

Author: Jeba with AI Assist

Edited heavily with Claude by Hari

Last Edited: 11/23/2026 by Hari/Claude - define an UP direction for the heatmap
11/23/2026 (Claude) - skip stale frames (fix lag), show measured frames/s
"""

import time
import serial
import matplotlib.pyplot as plt
import numpy as np

PORT = "COM9"
BAUD = 115200

ser = serial.Serial(PORT, BAUD, timeout=2)

plt.ion()

fig, ax = plt.subplots()
image = ax.imshow(
    np.zeros((8, 8)),
    cmap="inferno",
    interpolation="nearest",
    vmin=20,
    vmax=40
)
fig.colorbar(image, ax=ax, label="Temperature (°C)")
ax.set_xlabel("Pixel column")
ax.set_ylabel("Pixel row")
ax.set_title("Thermal camera")

shown = 0
t0 = time.perf_counter()

try:
    while plt.fignum_exists(fig.number):
        # One frame is roughly 400 bytes. If more than ~2 frames are waiting,
        # we are behind: throw the backlog away so we show the newest data.
        if ser.in_waiting > 1000:
            ser.reset_input_buffer()

        line = ser.readline().decode("utf-8", errors="ignore").strip()
        if not line:
            continue

        try:
            pixels = [float(value) for value in line.split(",")]
        except ValueError:
            continue

        if len(pixels) != 64:
            continue   # half-received line after dropping the backlog: skip it

        # UP = the sensor edge with "AMG8833" written on it (display only!)
        frame = np.flipud(np.array(pixels).reshape((8, 8)))

        image.set_data(frame)
        fig.canvas.draw_idle()
        fig.canvas.flush_events()
        plt.pause(0.001)

        # Report how many frames per second we really display
        shown += 1
        now = time.perf_counter()
        if now - t0 >= 1.0:
            ax.set_title(f"Thermal camera - {shown / (now - t0):.1f} frames/s")
            shown = 0
            t0 = now

except KeyboardInterrupt:
    pass

finally:
    ser.close()
    plt.close("all")