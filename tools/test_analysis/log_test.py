"""Record one evaluation test run from PULSE over USB (positions only, no identities).

Usage (PULSE plugged into the laptop, Arduino Serial Monitor CLOSED):
    pip install pyserial
    python log_test.py --truth 3 --seconds 60 --name walk3
  --truth   how many people were really in front of PULSE during the run (count them yourself)
  --name    short label for the run (e.g. empty, walk1, still2, walk5)
Saves runs/<name>_truth<truth>.csv on this laptop. PULSE itself stores nothing.
"""
import argparse, glob, os, sys, time
import serial  # pyserial

ap = argparse.ArgumentParser()
ap.add_argument("--truth", type=int, required=True)
ap.add_argument("--seconds", type=int, default=60)
ap.add_argument("--name", required=True)
ap.add_argument("--port", default=None, help="e.g. /dev/cu.usbmodem1101 or COM5 (found automatically if left out)")
a = ap.parse_args()

port = a.port or next(iter(sorted(glob.glob("/dev/cu.usbmodem*") + glob.glob("/dev/ttyACM*") + glob.glob("/dev/cu.usbserial*"))), None)
if not port:
    sys.exit("PULSE not found: plug it in, close the Arduino Serial Monitor, or give --port")
os.makedirs("runs", exist_ok=True)
out = os.path.join("runs", f"{a.name}_truth{a.truth}.csv")
s = serial.Serial(port, 115200, timeout=1)
time.sleep(2)                      # the ESP32 may restart when the port opens
s.reset_input_buffer()
s.write(b"L")                      # start the one-line-per-second test log
lines, t_end = 0, time.time() + a.seconds
print(f"recording {a.seconds} s from {port} -> {out}  (truth = {a.truth} people)")
with open(out, "w") as f:
    f.write("ms,drawn,raw50,ld12,mov_cm,still_cm,range_mm,x1,y1,x2,y2,x3,y3\n")
    while time.time() < t_end:
        ln = s.readline().decode(errors="ignore").strip()
        if ln.startswith("LOG,") and not ln.startswith("LOG,ms"):
            f.write(ln[4:] + "\n"); lines += 1
            print(f"\r{lines:3d} s   drawn={ln.split(',')[2]}   ", end="", flush=True)
s.write(b"L")                      # stop logging
s.close()
print(f"\nsaved {lines} seconds to {out}")
