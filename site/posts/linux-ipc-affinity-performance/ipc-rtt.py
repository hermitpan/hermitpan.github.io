import argparse
import math
import multiprocessing
import os
import select
import socket
import sys
import time
from multiprocessing import shared_memory


TIMEOUT = 3.0


def read_payload(read_chunk, size):
    data = bytearray()
    while len(data) < size:
        chunk = read_chunk(size - len(data))
        if not chunk:
            raise EOFError("peer closed before echo was complete")
        data.extend(chunk)
    return bytes(data)


class PipeEnd:
    def __init__(self, read_fd, write_fd):
        self.read_fd = read_fd
        self.write_fd = write_fd
        os.set_blocking(read_fd, False)
        os.set_blocking(write_fd, False)

    def send(self, data):
        remaining = memoryview(data)
        deadline = time.monotonic() + TIMEOUT
        while remaining:
            seconds = max(0.0, deadline - time.monotonic())
            if not select.select([], [self.write_fd], [], seconds)[1]:
                raise TimeoutError("pipe write timed out")
            remaining = remaining[os.write(self.write_fd, remaining):]

    def receive(self, size):
        deadline = time.monotonic() + TIMEOUT

        def read_chunk(length):
            seconds = max(0.0, deadline - time.monotonic())
            if not select.select([self.read_fd], [], [], seconds)[0]:
                raise TimeoutError("pipe read timed out")
            return os.read(self.read_fd, length)

        return read_payload(read_chunk, size)

    def close(self):
        os.close(self.read_fd)
        os.close(self.write_fd)


class UnixEnd:
    def __init__(self, connection):
        self.connection = connection
        connection.settimeout(TIMEOUT)

    def send(self, data):
        self.connection.sendall(data)

    def receive(self, size):
        return read_payload(self.connection.recv, size)

    def close(self):
        self.connection.close()


class SharedEnd:
    def __init__(self, memory, outgoing, incoming, sent, ready):
        self.memory = memory
        self.outgoing = outgoing
        self.incoming = incoming
        self.sent = sent
        self.ready = ready

    def send(self, data):
        self.memory.buf[self.outgoing:self.outgoing + len(data)] = data
        self.sent.release()

    def receive(self, size):
        if not self.ready.acquire(timeout=TIMEOUT):
            raise TimeoutError("shared-memory notification timed out")
        return bytes(self.memory.buf[self.incoming:self.incoming + size])

    def close(self):
        pass


def endpoints(context, mode, size):
    if mode == "pipe":
        child_read, parent_write = os.pipe()
        parent_read, child_write = os.pipe()
        return PipeEnd(parent_read, parent_write), PipeEnd(child_read, child_write), None
    if mode == "unix":
        parent_socket, child_socket = socket.socketpair(socket.AF_UNIX, socket.SOCK_STREAM)
        return UnixEnd(parent_socket), UnixEnd(child_socket), None
    memory = shared_memory.SharedMemory(create=True, size=size * 2)
    try:
        request_ready = context.Semaphore(0)
        reply_ready = context.Semaphore(0)
        parent = SharedEnd(memory, 0, size, request_ready, reply_ready)
        child = SharedEnd(memory, size, 0, reply_ready, request_ready)
    except BaseException:
        memory.unlink()
        memory.close()
        raise
    return parent, child, memory


def pin(cpu):
    if cpu is not None:
        os.sched_setaffinity(0, {cpu})
        if os.sched_getaffinity(0) != {cpu}:
            raise RuntimeError(f"could not pin process to CPU {cpu}")


def echo_worker(endpoint, unused, size, total, cpu):
    unused.close()
    try:
        pin(cpu)
        for _request in range(total):
            endpoint.send(endpoint.receive(size))
    finally:
        endpoint.close()


def run(context, args):
    total = args.warmup + args.count
    parent, child, memory = endpoints(context, args.mode, args.size)
    process = context.Process(target=echo_worker, args=(child, parent, args.size, total, args.child_cpu))
    started = False
    samples = []
    padding = b"\xA5" * (args.size - 8)
    try:
        process.start()
        started = True
        child.close()
        pin(args.parent_cpu)
        for sequence in range(total):
            request = sequence.to_bytes(8, "big") + padding
            start = time.perf_counter_ns()
            parent.send(request)
            reply = parent.receive(args.size)
            elapsed = time.perf_counter_ns() - start
            if reply != request:
                raise ValueError(f"incorrect echo for request {sequence}")
            if sequence >= args.warmup:
                samples.append(elapsed)
        process.join(TIMEOUT)
        if process.exitcode != 0:
            raise RuntimeError(f"echo process did not exit normally: {process.exitcode}")
    finally:
        parent.close()
        if started:
            if process.is_alive():
                process.terminate()
                process.join(TIMEOUT)
                if process.is_alive():
                    process.kill()
                    process.join()
            process.close()
        else:
            child.close()
        if memory is not None:
            memory.unlink()
            memory.close()
    return samples


def nearest_rank(samples, fraction):
    return samples[math.ceil(len(samples) * fraction) - 1]


def main():
    parser = argparse.ArgumentParser(description="Linux two-process IPC echo RTT, one request in flight")
    parser.add_argument("mode", choices=("pipe", "unix", "shm"))
    parser.add_argument("--size", type=int, default=64)
    parser.add_argument("--warmup", type=int, default=1000)
    parser.add_argument("--count", type=int, default=10000)
    parser.add_argument("--parent-cpu", type=int)
    parser.add_argument("--child-cpu", type=int)
    args = parser.parse_args()
    if sys.platform != "linux":
        parser.error("this benchmark requires Linux")
    if not 8 <= args.size <= 4096 or args.warmup < 0 or args.count < 1:
        parser.error("size must be 8–4096 bytes, warmup nonnegative, and count positive")
    allowed = os.sched_getaffinity(0)
    for cpu in (args.parent_cpu, args.child_cpu):
        if cpu is not None and cpu not in allowed:
            parser.error(f"CPU {cpu} is outside the initial affinity mask: {sorted(allowed)}")

    samples = sorted(run(multiprocessing.get_context("fork"), args))
    print(f"mode={args.mode} bytes={args.size} samples={len(samples)} warmup={args.warmup} "
          f"parent_cpu={args.parent_cpu} child_cpu={args.child_cpu}")
    print(f"rtt_us p50={nearest_rank(samples, 0.50) / 1000:.3f} "
          f"p99={nearest_rank(samples, 0.99) / 1000:.3f} max={samples[-1] / 1000:.3f}")


if __name__ == "__main__":
    main()
