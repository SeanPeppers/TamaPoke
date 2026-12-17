#!/usr/bin/env python3
"""Give the board a 2.4 GHz Wi-Fi network, for the weather: tools/wifi.py [port].

The password is typed hidden, sent over USB, and kept only on the board.
"""

import getpass
import os
import select
import sys
import termios
import time
import tty


def send(fd, line):
    os.write(fd, line.encode() + b"\n")
    reply = b""
    end = time.time() + 2
    while time.time() < end and b"OK" not in reply and b"ERR" not in reply:
        if select.select([fd], [], [], 0.2)[0]:
            reply += os.read(fd, 4096)
    return reply.decode(errors="replace").strip()


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"
    ssid = input("Wi-Fi name (2.4 GHz): ").strip("\r\n")
    password = getpass.getpass("Password (hidden): ")
    if not ssid:
        sys.exit("No name given, nothing changed.")
    if ssid != ssid.strip() or password != password.strip():
        sys.exit("The board cannot store a name or password that starts or ends with a space.")
    fd = os.open(port, os.O_RDWR | os.O_NOCTTY)
    try:
        tty.setraw(fd)
        termios.tcflush(fd, termios.TCIOFLUSH)
        for line in (f"WIFISSID {ssid}", f"WIFIPASS {password}".strip(), "WIFISYNC"):
            reply = send(fd, line)
            if "OK" not in reply:
                sys.exit(f"The board did not accept {line.split()[0]}.")
    finally:
        os.close(fd)
    print("Saved. The board is connecting now; the weather shows in about a minute.")


if __name__ == "__main__":
    main()
