import serial
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import time
import csv
import threading
from collections import deque

# -----------------------------
# CHANGE THIS TO YOUR COM PORT
# -----------------------------
PORT = "COM4"
BAUD = 9600

ser = serial.Serial(PORT, BAUD, timeout=0.1)

# CSV file for saving samples
csv_file = open("acc_data.csv", "w", newline="")
csv_writer = csv.writer(csv_file)
csv_writer.writerow(["timestamp_device_ms", "timestamp_pc", "x", "y", "z"])

# Buffers for plotting (scrolling window)
max_len = 100
xs = deque(maxlen=max_len)
ys = deque(maxlen=max_len)
zs = deque(maxlen=max_len)

# Shared latest value (thread-safe simple dictionary)
latest = {"x": 0, "y": 0, "z": 0}

# -----------------------------
# SERIAL READING THREAD
# -----------------------------
def serial_reader():
    while True:
        try:
            line = ser.readline().decode(errors="ignore").strip()

            if not line:
                continue

            # Expected: timestamp_ms,x,y,z
            parts = line.split(",")

            if len(parts) != 4:
                continue   # Ignore malformed lines

            timestamp_ms = int(parts[0])
            x = float(parts[1])
            y = float(parts[2])
            z = float(parts[3])

            # Update latest values for plotting
            latest["x"] = x
            latest["y"] = y
            latest["z"] = z

            # Save to PC CSV
            csv_writer.writerow([timestamp_ms, time.time(), x, y, z])
            csv_file.flush()

        except Exception as e:
            # print("Error:", e)   # enable for debug
            pass


# Start thread
thread = threading.Thread(target=serial_reader, daemon=True)
thread.start()

# -----------------------------
# PLOTTING
# -----------------------------
fig, ax = plt.subplots()
line_x, = ax.plot([], [], label="X")
line_y, = ax.plot([], [], label="Y")
line_z, = ax.plot([], [], label="Z")

ax.set_ylim(-3, 3)
ax.set_xlim(0, max_len)
ax.grid(True)
ax.legend()
ax.set_title("Real-time Accelerometer Data (X, Y, Z)")
ax.set_xlabel("Samples")
ax.set_ylabel("Acceleration (g)")


def update(frame):
    xs.append(latest["x"])
    ys.append(latest["y"])
    zs.append(latest["z"])

    line_x.set_data(range(len(xs)), xs)
    line_y.set_data(range(len(ys)), ys)
    line_z.set_data(range(len(zs)), zs)

    return line_x, line_y, line_z


ani = animation.FuncAnimation(fig, update, interval=100)  # 10 Hz update
plt.show()

ser.close()
csv_file.close()
