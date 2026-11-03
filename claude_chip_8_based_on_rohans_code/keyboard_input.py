"""
keyboard_input.py  -  use the laptop keyboard as the CHIP-8 keypad

How it works
  A small window opens. While it has focus, every key you hold is tracked
  (key down AND key up, which the Arduino Serial Monitor can't do).
  About 30 times a second the script sends ONE line to the Arduino listing
  everything currently held, e.g. "1q\n", or just "\n" when nothing is held.

    1 2 3 4        CHIP-8   1 2 3 C
    Q W E R    ->  keypad   4 5 6 D
    A S D F                 7 8 9 E
    Z X C V                 A 0 B F

    Arrow keys / Space  ->  commands U D L R F (UP, DOWN, LEFT, RIGHT, FIRE).
    The game's profile in roms.h decides which CHIP-8 key each command means.
    This is exactly what the gesture board will send later.

Setup (once)
  pip install pyserial

Run
  python keyboard_input.py          (finds the Arduino automatically)
  python keyboard_input.py COM5     (or name the port yourself)

  Only ONE program can use the serial port at a time:
    - close the Arduino IDE Serial Monitor before running this
    - close this window before clicking Upload in the Arduino IDE
"""

import sys
import tkinter as tk

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    sys.exit("pyserial is missing. Run:  pip install pyserial")

BAUD = 115200
SEND_EVERY_MS = 30          # ~33 updates/second; Arduino times out after 300 ms
ARDUINO_USB_VID = 0x2341    # Arduino's USB vendor ID

# Laptop key -> shown CHIP-8 key, row by row (same layout as the Arduino code)
LAPTOP_ROWS = [["1", "2", "3", "4"],
               ["q", "w", "e", "r"],
               ["a", "s", "d", "f"],
               ["z", "x", "c", "v"]]
CHIP8_ROWS = [["1", "2", "3", "C"],
              ["4", "5", "6", "D"],
              ["7", "8", "9", "E"],
              ["A", "0", "B", "F"]]
KEYPAD_KEYS = {k for row in LAPTOP_ROWS for k in row}

# tkinter key name -> command letter
COMMANDS = {"Up": "U", "Down": "D", "Left": "L", "Right": "R", "space": "F"}
COMMAND_NAMES = {"U": "UP", "D": "DOWN", "L": "LEFT", "R": "RIGHT", "F": "FIRE"}


def pick_port():
    if len(sys.argv) > 1:
        return sys.argv[1]
    ports = list(list_ports.comports())
    arduinos = [p for p in ports if p.vid == ARDUINO_USB_VID]
    if len(arduinos) == 1:
        return arduinos[0].device
    print("Could not pick the Arduino's port automatically. Ports found:")
    for p in ports:
        print(f"  {p.device:10s} {p.description}")
    sys.exit("Run again with the port, e.g.:  python keyboard_input.py COM5")


class KeyboardBridge:
    def __init__(self, port):
        self.port = port
        self.ser = None
        self.held = set()   # characters currently held ("w", "1", "U", ...)
        self.last_error = ""

        self.root = tk.Tk()
        self.root.title("CHIP-8 keyboard")
        self.root.resizable(False, False)

        tk.Label(self.root, text="Click here, then hold keys",
                 font=("Segoe UI", 11, "bold")).grid(row=0, column=0, columnspan=4, pady=(8, 4))

        self.cells = {}
        for r, row in enumerate(LAPTOP_ROWS):
            for c, key in enumerate(row):
                cell = tk.Label(self.root, width=6, height=2, relief="ridge",
                                font=("Consolas", 11),
                                text=f"{key.upper()}\n→ {CHIP8_ROWS[r][c]}")
                cell.grid(row=r + 1, column=c, padx=2, pady=2)
                self.cells[key] = cell
        self.idle_bg = cell.cget("bg")   # the default background colour

        self.cmd_label = tk.Label(self.root, text="Commands: —", font=("Consolas", 10))
        self.cmd_label.grid(row=5, column=0, columnspan=4, pady=(4, 0))
        self.status = tk.Label(self.root, text="", font=("Segoe UI", 9))
        self.status.grid(row=6, column=0, columnspan=4, pady=(2, 8))

        self.root.bind("<KeyPress>", self.on_press)
        self.root.bind("<KeyRelease>", self.on_release)
        # If the window loses focus we never see the key-ups, so let go of everything
        self.root.bind("<FocusOut>", lambda e: self.held.clear())

        self.root.after(SEND_EVERY_MS, self.tick)

    @staticmethod
    def to_char(event):
        if event.keysym in COMMANDS:
            return COMMANDS[event.keysym]
        k = event.keysym.lower()     # Shift / Caps Lock give "W"; treat as "w"
        return k if k in KEYPAD_KEYS else None

    def on_press(self, event):
        ch = self.to_char(event)
        if ch:
            self.held.add(ch)

    def on_release(self, event):
        ch = self.to_char(event)
        if ch:
            self.held.discard(ch)

    def connect(self):
        try:
            self.ser = serial.Serial(self.port, BAUD, timeout=0, write_timeout=0.2)
            self.status.config(text=f"Connected to {self.port}", fg="green")
        except serial.SerialException as e:
            self.ser = None
            if "denied" in str(e).lower() or "busy" in str(e).lower():
                hint = "another program has the port open: close the IDE's Serial Monitor"
            elif "not find" in str(e).lower() or "no such" in str(e).lower():
                hint = "port not found: board unplugged, or on a different COM port now"
            else:
                hint = "see the terminal for the full error"
            self.status.config(text=f"Can't open {self.port}: {hint}", fg="red")
            if str(e) != self.last_error:          # print each new error once
                print(f"Error opening {self.port}: {e}")
                self.last_error = str(e)

    def tick(self):
        # Send the full held-key state as one line
        if self.ser is None:
            self.connect()
        if self.ser is not None:
            line = "".join(sorted(self.held)) + "\n"
            try:
                self.ser.write(line.encode("ascii"))
                self.ser.reset_input_buffer()   # we never read; don't let it fill
            except (serial.SerialException, OSError):
                # e.g. board was reset or unplugged: retry next tick
                try:
                    self.ser.close()
                except Exception:
                    pass
                self.ser = None

        # Update the on-screen keypad
        for key, cell in self.cells.items():
            cell.config(bg="#5cd65c" if key in self.held else self.idle_bg)
        cmds = [COMMAND_NAMES[c] for c in "UDLRF" if c in self.held]
        self.cmd_label.config(text="Commands: " + (" ".join(cmds) if cmds else "—"))

        self.root.after(SEND_EVERY_MS, self.tick)

    def run(self):
        self.connect()
        self.root.mainloop()
        if self.ser is not None:
            self.ser.close()


if __name__ == "__main__":
    KeyboardBridge(pick_port()).run()
