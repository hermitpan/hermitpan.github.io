import argparse
import csv
from collections import Counter


FIELDS = ("seq", "planned_ns", "submit_ns", "done_ns", "status")
STATUSES = ("ok", "timeout", "send_error", "not_sent")


def optional_ns(value):
    number = int(value) if value else None
    if number is not None and number < 0:
        raise ValueError("timestamps must be nonnegative")
    return number


def summarize(stream, deadline_ns):
    records = csv.DictReader(stream)
    if records.fieldnames != list(FIELDS):
        raise ValueError("expected CSV header: " + ",".join(FIELDS))

    counts = Counter()
    rtt = []
    elapsed = []
    previous_seq = previous_plan = None
    misses = streak = longest = 0
    for row in records:
        try:
            if None in row or None in row.values():
                raise ValueError("wrong number of columns")
            sequence = int(row["seq"])
            planned = int(row["planned_ns"])
            submitted = optional_ns(row["submit_ns"])
            finished = optional_ns(row["done_ns"])
            status = row["status"]
            if sequence < 0 or planned < 0 or status not in STATUSES:
                raise ValueError("invalid sequence, planned time, or status")
            if previous_seq is not None and (sequence != previous_seq + 1 or planned < previous_plan):
                raise ValueError("require consecutive sequences in planned order")
            if status == "not_sent":
                if submitted is not None or finished is not None:
                    raise ValueError("not_sent requires blank submit_ns and done_ns")
            elif submitted is None or submitted < planned:
                raise ValueError("submit_ns must be at or after planned_ns")
            elif status == "ok":
                if finished is None or finished < submitted:
                    raise ValueError("done_ns must be at or after submit_ns")
            elif finished is not None:
                raise ValueError("failed requests require blank done_ns")
        except ValueError as error:
            raise ValueError(f"CSV line {records.line_num}: {error}") from error

        counts[status] += 1
        previous_seq, previous_plan = sequence, planned
        if status == "ok":
            rtt.append(finished - submitted)
            elapsed.append(finished - planned)
        if status != "ok" or elapsed[-1] > deadline_ns:
            misses += 1
            streak += 1
            longest = max(longest, streak)
        else:
            streak = 0

    if not counts:
        raise ValueError("CSV must contain at least one planned request")
    return counts, misses, longest, rtt, elapsed


def print_percentiles(label, values):
    if not values:
        print(f"{label}: no successful replies")
        return
    ordered = sorted(values)
    quantiles = (("p50", 500), ("p99", 990), ("p99.9", 999), ("max", 1000))
    fields = []
    for name, per_thousand in quantiles:
        rank = (len(ordered) * per_thousand + 999) // 1000
        fields.append(f"{name}={ordered[rank - 1] / 1000:.3f}")
    print(f"{label}: " + " ".join(fields))


def main():
    parser = argparse.ArgumentParser(description="Summarize RTT and deadline misses from planned-period CSV")
    parser.add_argument("csv_path")
    parser.add_argument("--deadline-us", type=int, required=True, help="positive integer deadline in microseconds")
    args = parser.parse_args()
    if args.deadline_us <= 0:
        parser.error("deadline must be positive")
    try:
        with open(args.csv_path, encoding="utf-8-sig", newline="") as stream:
            counts, misses, longest, rtt, elapsed = summarize(stream, args.deadline_us * 1000)
    except (OSError, ValueError, csv.Error) as error:
        parser.error(str(error))

    total = sum(counts.values())
    print(f"planned={total} " + " ".join(f"{status}={counts[status]}" for status in STATUSES))
    print(f"deadline_us={args.deadline_us} misses={misses}/{total} ({misses / total:.2%}) longest_miss_streak={longest}")
    print_percentiles("successful_rtt_us", rtt)
    print_percentiles("successful_planned_to_done_us", elapsed)


if __name__ == "__main__":
    main()
