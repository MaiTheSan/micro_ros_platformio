"""Check binary echo on the external USB-UART connected to PA2/PA3 on J2."""
import argparse
import serial


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="External adapter port, e.g. COM7 or /dev/ttyUSB0")
    args = parser.parse_args()
    payload = bytes(range(256)) * 4
    with serial.Serial(args.port, 115200, timeout=2, write_timeout=2) as port:
        port.reset_input_buffer()
        port.write(payload)
        port.flush()
        received = port.read(len(payload))
    if received != payload:
        raise SystemExit(f"Echo mismatch ({len(received)}/{len(payload)} bytes received)")
    print(f"PASS: received all {len(payload)} bytes in order")


if __name__ == "__main__":
    main()
