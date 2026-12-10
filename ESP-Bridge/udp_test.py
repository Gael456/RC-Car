"""
UDP test sender for the ESP-Bridge UDP server.

Sends drive commands in the same "left,right" format that uart_link_send()
forwards to the Tiva, once per second until you press Ctrl+C.

Usage:
    python udp_test.py <esp_ip>                   cycle 6000,6000 / 0,0 / 1500,1500
    python udp_test.py <esp_ip> --cmd 5000,5000   send only 5000,5000, repeatedly
    python udp_test.py <esp_ip> --port 5000       use a different port (default 5000)

<esp_ip> is the address the ESP prints in its serial monitor ("got ip:"),
for example 192.168.1.42. It always comes first.

Press Ctrl+C to stop; a final "0,0" (stop) packet is sent on exit.
"""

import argparse
import ipaddress
import socket
import sys
import time

DEFAULT_PORT = 5000      # must match PORT in udp_server.c
INTERVAL_S = 1.0         # seconds between packets

# Same pattern as the test loop in main.c
DEFAULT_COMMANDS = [
    (6000, 6000),
    (0, 0),
    (1500, 1500),
]


def parse_command(text):
    """Turn '5000,5000' into (5000, 5000)."""
    try:
        left, right = (int(part) for part in text.replace(" ", "").split(","))
    except ValueError:
        raise argparse.ArgumentTypeError(
            f"'{text}' is not a command; use left,right like 5000,5000")
    for value in (left, right):
        if not -32768 <= value <= 32767:
            raise argparse.ArgumentTypeError(
                f"{value} does not fit in int16 (-32768..32767)")
    return left, right


def parse_ip(text):
    try:
        ipaddress.IPv4Address(text)
    except ValueError:
        raise argparse.ArgumentTypeError(
            f"'{text}' is not an IP address; give the ESP's IP first, "
            "e.g. 192.168.1.42 (see 'got ip:' in the ESP monitor)")
    return text


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("esp_ip", type=parse_ip, help="ESP's IP address")
    parser.add_argument("--port", type=int, default=DEFAULT_PORT,
                        help=f"UDP port (default {DEFAULT_PORT})")
    parser.add_argument("--cmd", type=parse_command, action="append",
                        help="command to send as left,right; repeat --cmd to cycle several")
    args = parser.parse_args()

    commands = args.cmd or DEFAULT_COMMANDS
    target = (args.esp_ip, args.port)

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    print(f"Sending to {args.esp_ip}:{args.port} every {INTERVAL_S}s (Ctrl+C to stop)")

    count = 0
    try:
        while True:
            left, right = commands[count % len(commands)]
            message = f"{left},{right}"
            sock.sendto(message.encode("ascii"), target)
            count += 1
            print(f"[{count}] sent {message!r}")
            time.sleep(INTERVAL_S)
    except KeyboardInterrupt:
        sock.sendto(b"0,0", target)
        print("\nSent '0,0' (stop). Done.")
    finally:
        sock.close()


if __name__ == "__main__":
    main()
