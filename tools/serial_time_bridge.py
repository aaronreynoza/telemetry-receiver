#!/usr/bin/env python3
import argparse
import os
import time

import serial


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Stream host time to the telemetry receiver and log its output."
    )
    parser.add_argument("--port", required=True, help="Serial port (ex: /dev/tty.usbserial-0001)")
    parser.add_argument("--baud", type=int, default=115200, help="Baud rate (default: 115200)")
    parser.add_argument(
        "--log",
        default=os.path.join("events", "receiver.log"),
        help="Log file path (default: events/receiver.log)",
    )
    args = parser.parse_args()

    log_dir = os.path.dirname(args.log)
    if log_dir:
        os.makedirs(log_dir, exist_ok=True)

    next_tick = time.time()
    last_tx_log = 0.0
    with serial.Serial(
        args.port,
        args.baud,
        timeout=0.1,
        write_timeout=1,
    ) as ser, open(
        args.log, "a", buffering=1
    ) as log_file:
        # Avoid holding ESP32-S3 in download mode (DTR/RTS are often active-low).
        ser.dtr = False
        ser.rts = False
        ser.xonxoff = False
        ser.rtscts = False
        ser.dsrdtr = False
        print(f"Opened {args.port} @ {args.baud} (DTR={ser.dtr}, RTS={ser.rts})")
        time.sleep(2)
        ser.reset_output_buffer()
        ser.reset_input_buffer()
        while True:
            now = time.time()
            if now >= next_tick:
                epoch = int(now)
                ser.write(f"TIME,{epoch}\r\n".encode())
                ser.flush()
                if last_tx_log == 0.0:
                    last_tx_log = now
                next_tick = now + 1

            line = ser.readline()
            if line:
                text = line.decode(errors="ignore").rstrip()
                print(text)
                log_file.write(text + "\n")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
