import argparse
import secrets
import socket
import struct
import time


WIRE = struct.Struct("!2sBBI")
OPERATIONS = {"on": (1, 1), "off": (1, 0), "get": (2, 0)}
PEER = ("192.0.2.20", 5001)
SOURCE = "192.0.2.10"


def exchange(action, source=SOURCE, peer=PEER, timeout=1.0):
    opcode, value = OPERATIONS[action]
    sequence = secrets.randbits(32)
    packet = WIRE.pack(b"T1", opcode, value, sequence)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind((source, 0))
        sock.connect(peer)
        sock.settimeout(timeout)
        started = time.monotonic()
        sock.send(packet)
        deadline = started + timeout
        while (remaining := deadline - time.monotonic()) > 0:
            sock.settimeout(remaining)
            reply = sock.recv(WIRE.size + 1)
            if len(reply) != WIRE.size:
                continue
            magic, kind, led, echoed = WIRE.unpack(reply)
            if magic == b"T1" and kind == 0x81 and echoed == sequence and led in (0, 1):
                return sequence, led, (time.monotonic() - started) * 1000
    raise TimeoutError("no matching STATE reply")


def main():
    parser = argparse.ArgumentParser(description="10BASE-T1S UDP LED bench client")
    parser.add_argument("action", choices=OPERATIONS)
    args = parser.parse_args()
    try:
        sequence, led, rtt_ms = exchange(args.action)
    except TimeoutError:
        parser.exit(1, "timeout: LED state is unknown\n")
    except OSError as error:
        parser.exit(1, f"UDP error: {error}; LED state is unknown\n")
    print(f"seq={sequence} led={led} rtt={rtt_ms:.2f} ms")


if __name__ == "__main__":
    main()
