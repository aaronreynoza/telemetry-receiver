# Serial Time Bridge

This script streams the host time to the telemetry receiver and logs its output.

## Setup

From the repository root:

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install pyserial
```

## Run

From the repository root:

```bash
python tools/serial_time_bridge.py --port /dev/tty.usbserial-0001
```

Optional flags:

- `--baud 115200`
- `--log events/receiver.log`

Example with all options:

```bash
python tools/serial_time_bridge.py --port /dev/tty.usbserial-0001 --baud 115200 --log events/receiver.log
```
