#!/usr/bin/env python3
"""Tells the Monitor app of PocketOS how busy a Raspberry Pi is.

    python3 pi_status.py                 answers http://<address of the Pi>:5000/status
    python3 pi_status.py --port 5050     uses another port
    python3 pi_status.py --once          prints the values and stops

It needs nothing but Python. Everyone in your network can read the four values and the name of the
Pi; nobody can change anything through it.
"""

import argparse
import json
import socket
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

STEP = 2        # seconds over which the load is measured


def processor_times():
    """Time spent idle and in total since the start, in ticks."""
    first_line = Path("/proc/stat").read_text().splitlines()[0]
    ticks = [int(n) for n in first_line.split()[1:9]]       # the last two columns are already part of the first two
    return ticks[3] + ticks[4], sum(ticks)                  # waiting for the disk counts as idle


class Load:
    """Measures the load all the time, so an answer never has to wait for it."""

    def __init__(self):
        self.percent = 0.0
        self.last = processor_times()

    def measure(self):
        idle, total = processor_times()
        if total > self.last[1]:
            self.percent = 100 * (1 - (idle - self.last[0]) / (total - self.last[1]))
        self.last = idle, total

    def watch(self):
        while True:
            time.sleep(STEP)
            self.measure()


def memory():
    """Used and total memory in MB."""
    lines = (line.split() for line in Path("/proc/meminfo").read_text().splitlines())
    kilobytes = {words[0].rstrip(":"): int(words[1]) for words in lines}
    total = kilobytes["MemTotal"]
    return (total - kilobytes["MemAvailable"]) / 1024, total / 1024


def temperature():
    """Temperature of the chip in degrees Celsius, or None when the computer has no such sensor."""
    try:
        return int(Path("/sys/class/thermal/thermal_zone0/temp").read_text()) / 1000
    except (OSError, ValueError):
        return None


def status(load):
    used, total = memory()
    degrees = temperature()
    return {
        "name": socket.gethostname(),
        "cpu": round(load.percent, 1),
        "ram": round(used),
        "ram_total": round(total),
        "temp": None if degrees is None else round(degrees, 1),
    }


def handler(load):
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            if self.path.split("?")[0] != "/status":
                return self.send_error(404)
            body = json.dumps(status(load)).encode()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, *args):
            pass                                            # PocketOS asks every five seconds

    return Handler


def main():
    parser = argparse.ArgumentParser(description="Tells PocketOS how busy this Raspberry Pi is.")
    parser.add_argument("--port", type=int, default=5000)
    parser.add_argument("--once", action="store_true", help="print the values and stop")
    options = parser.parse_args()

    load = Load()
    time.sleep(.5)
    load.measure()
    if options.once:
        return print(json.dumps(status(load)))

    threading.Thread(target=load.watch, daemon=True).start()
    server = ThreadingHTTPServer(("", options.port), handler(load))
    print(f"Listening on port {options.port}. Test it: http://{socket.gethostname()}.local:{options.port}/status")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
