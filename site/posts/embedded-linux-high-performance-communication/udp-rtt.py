import argparse
import math
import socket
import time


PAYLOAD_SIZE = 64


def echo(sock, address):
    sock.bind(address)
    print(f"UDP echo listening on {address[0]}:{address[1]}", flush=True)
    while True:
        payload, peer = sock.recvfrom(PAYLOAD_SIZE + 1)
        if len(payload) == PAYLOAD_SIZE:
            sock.sendto(payload, peer)


def probe(sock, args):
    if args.source:
        sock.bind((args.source, 0))
    sock.connect((args.address, args.port))
    interval_ns = args.interval_ms * 1_000_000
    timeout_ns = args.timeout_ms * 1_000_000
    samples = []
    for sequence in range(args.count):
        payload = sequence.to_bytes(8, "big") + bytes(PAYLOAD_SIZE - 8)
        started_ns = time.perf_counter_ns()
        deadline_ns = started_ns + timeout_ns
        sock.send(payload)
        while True:
            remaining_ns = deadline_ns - time.perf_counter_ns()
            if remaining_ns <= 0:
                break
            sock.settimeout(remaining_ns / 1_000_000_000)
            try:
                reply = sock.recv(PAYLOAD_SIZE + 1)
            except socket.timeout:
                break
            received_ns = time.perf_counter_ns()
            if reply == payload:
                if received_ns <= deadline_ns:
                    samples.append(received_ns - started_ns)
                break
        wait_ns = started_ns + interval_ns - time.perf_counter_ns()
        if wait_ns > 0 and sequence + 1 < args.count:
            time.sleep(wait_ns / 1_000_000_000)

    print(f"sent={args.count} received={len(samples)} timeout={args.count - len(samples)}")
    if samples:
        samples.sort()
        median_ns = samples[math.ceil(len(samples) * 0.50) - 1]
        p99_ns = samples[math.ceil(len(samples) * 0.99) - 1]
        print(f"rtt_ms p50={median_ns / 1e6:.3f} p99={p99_ns / 1e6:.3f} max={samples[-1] / 1e6:.3f}")


def main():
    parser = argparse.ArgumentParser(description="IPv4 UDP echo and round-trip probe for a test LAN")
    parser.add_argument("address", help="board IPv4 address (bind with --listen, connect otherwise)")
    parser.add_argument("--listen", action="store_true")
    parser.add_argument("--source", help="client IPv4 address to bind before sending")
    parser.add_argument("--port", type=int, default=9000)
    parser.add_argument("--count", type=int, default=1000)
    parser.add_argument("--interval-ms", type=int, default=10)
    parser.add_argument("--timeout-ms", type=int, default=25)
    args = parser.parse_args()
    if not 1 <= args.port <= 65535 or not 1 <= args.count < 2**64:
        parser.error("invalid port or sample count")
    if args.interval_ms < 0 or args.timeout_ms <= 0:
        parser.error("interval must be nonnegative and timeout must be positive")

    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        try:
            if args.listen:
                echo(sock, (args.address, args.port))
            else:
                probe(sock, args)
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
