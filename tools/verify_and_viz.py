#!/usr/bin/env python3
"""Concurrency test suite, FIFO vs EDF benchmark, and ANSI timeline visualizer."""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BIN = ROOT / "coders" / "codexion"

RESET = "\033[0m"
BOLD = "\033[1m"
GREEN = "\033[92m"
CYAN = "\033[96m"
YELLOW = "\033[93m"
MAGENTA = "\033[95m"
RED = "\033[91m"
DIM = "\033[90m"

LOG_RE = re.compile(r"^(\d+)\s+(\d+)\s+(.+)$")


def run_codexion(args: list[str], timeout: float = 15.0) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [str(BIN), *args],
        capture_output=True,
        text=True,
        timeout=timeout,
        check=False,
    )


def parse_events(stdout: str) -> list[tuple[int, int, str]]:
    events: list[tuple[int, int, str]] = []
    for line in stdout.splitlines():
        line = line.strip()
        if not line:
            continue
        m = LOG_RE.match(line)
        if not m:
            raise ValueError(f"Malformed log line: {line!r}")
        events.append((int(m.group(1)), int(m.group(2)), m.group(3)))
    return events


def verify_run(
    label: str,
    args: list[str],
    expect_burnout: bool,
    min_compiles: int = 0,
    max_burnout_ms: int | None = None,
) -> bool:
    res = run_codexion(args)
    if res.returncode != 0:
        print(f"  [{RED}FAIL{RESET}] {label}: rc={res.returncode} stderr={res.stderr!r}")
        return False

    try:
        events = parse_events(res.stdout)
    except ValueError as exc:
        print(f"  [{RED}FAIL{RESET}] {label}: {exc}")
        return False

    n_coders = int(args[0])
    compiles: dict[int, int] = defaultdict(int)
    burnout_idx: int | None = None

    for idx, (ts, cid, msg) in enumerate(events):
        if not (1 <= cid <= n_coders):
            print(f"  [{RED}FAIL{RESET}] {label}: invalid coder id {cid}")
            return False
        if msg == "is compiling":
            compiles[cid] += 1
        elif msg == "burned out":
            burnout_idx = idx

    # No log lines allowed after a burnout event
    if burnout_idx is not None and burnout_idx != len(events) - 1:
        print(
            f"  [{RED}FAIL{RESET}] {label}: {len(events) - 1 - burnout_idx} "
            "event(s) logged after burnout"
        )
        return False

    if expect_burnout:
        if burnout_idx is None:
            print(f"  [{RED}FAIL{RESET}] {label}: expected burnout, got none")
            return False
        burnout_ts = events[burnout_idx][0]
        if max_burnout_ms is not None and burnout_ts > max_burnout_ms:
            print(
                f"  [{RED}FAIL{RESET}] {label}: burnout too late "
                f"({burnout_ts}ms > {max_burnout_ms}ms)"
            )
            return False
        print(f"  [{GREEN}PASS{RESET}] {label} (burned out cleanly at {burnout_ts}ms)")
        return True

    if burnout_idx is not None:
        ts, cid, _ = events[burnout_idx]
        print(f"  [{RED}FAIL{RESET}] {label}: unexpected burnout of coder {cid} at {ts}ms")
        return False

    for cid in range(1, n_coders + 1):
        if compiles[cid] < min_compiles:
            print(
                f"  [{RED}FAIL{RESET}] {label}: coder {cid} compiled "
                f"{compiles[cid]}/{min_compiles} times"
            )
            return False

    duration = events[-1][0] if events else 0
    print(
        f"  [{GREEN}PASS{RESET}] {label} "
        f"({len(events)} events, all {n_coders} coders >= {min_compiles} compiles, {duration}ms)"
    )
    return True


def run_tests() -> int:
    if not BIN.is_file():
        print(f"{RED}Build codexion first: make{RESET}")
        return 1

    failures = 0
    print(f"{BOLD}Running Codexion concurrency & edge-case test suite...{RESET}")

    # Invalid argument cases
    invalid_cases = [
        ("missing args", ["5", "800"]),
        ("zero coders", ["0", "800", "200", "200", "200", "3", "50", "fifo"]),
        ("negative cooldown", ["5", "800", "200", "200", "200", "3", "-5", "fifo"]),
        ("bad scheduler", ["5", "800", "200", "200", "200", "3", "50", "rr"]),
        ("non-numeric", ["5", "abc", "200", "200", "200", "3", "50", "edf"]),
        ("overflow", ["5", "99999999999999", "200", "200", "200", "3", "50", "edf"]),
    ]
    for label, args in invalid_cases:
        res = run_codexion(args)
        if res.returncode != 0:
            print(f"  [{GREEN}PASS{RESET}] error case: {label}")
        else:
            print(f"  [{RED}FAIL{RESET}] error case: {label} returned 0")
            failures += 1

    # Simulation correctness cases
    checks = [
        ("single coder burnout", ["1", "120", "50", "50", "50", "3", "10", "fifo"], True, 0, 145),
        ("impossible deadline burnout", ["4", "150", "120", "100", "100", "5", "50", "fifo"], True, 0, 210),
        ("4 coders FIFO zero cooldown", ["4", "500", "80", "80", "80", "3", "0", "fifo"], False, 3, None),
        ("5 coders FIFO with cooldown", ["5", "700", "80", "80", "80", "4", "30", "fifo"], False, 4, None),
        ("5 coders EDF with cooldown", ["5", "700", "80", "80", "80", "4", "30", "edf"], False, 4, None),
        ("7 coders EDF tight deadline", ["7", "550", "70", "70", "70", "4", "20", "edf"], False, 4, None),
    ]
    for label, args, exp_burn, min_c, max_ms in checks:
        if not verify_run(label, args, exp_burn, min_c, max_ms):
            failures += 1

    print(f"\nResult: {GREEN if failures == 0 else RED}{failures} failure(s){RESET}")
    return 1 if failures else 0


def run_benchmark() -> int:
    if not BIN.is_file():
        print(f"{RED}Build codexion first: make{RESET}")
        return 1

    scenarios = [
        ("Balanced 5 coders", ["5", "600", "80", "80", "80", "5", "25"]),
        ("Contended 7 coders", ["7", "600", "70", "60", "60", "5", "30"]),
        ("High cooldown 6 coders", ["6", "750", "80", "70", "70", "4", "80"]),
    ]
    print(f"{BOLD}Codexion Scheduler Comparison (FIFO vs EDF){RESET}")
    print(f"{'Scenario':<26} | {'Policy':<6} | {'Outcome':<12} | {'Total ms':>8} | {'Events':>6}")
    print("-" * 70)
    for name, base_args in scenarios:
        for policy in ("fifo", "edf"):
            res = run_codexion([*base_args, policy])
            events = parse_events(res.stdout)
            burned = any(msg == "burned out" for _, _, msg in events)
            outcome = f"{RED}BURNOUT{RESET}" if burned else f"{GREEN}COMPLETED{RESET}"
            duration = events[-1][0] if events else 0
            print(
                f"{name:<26} | {policy.upper():<6} | {outcome:<21} | "
                f"{duration:>8} | {len(events):>6}"
            )
    return 0


def render_timeline(args: list[str], width: int = 60) -> int:
    if not BIN.is_file():
        print(f"{RED}Build codexion first: make{RESET}")
        return 1

    res = run_codexion(args)
    events = parse_events(res.stdout)
    if not events:
        print("No events captured.")
        return 1

    n_coders = int(args[0])
    total_ms = max(events[-1][0], 1)

    # Track intervals per coder
    coder_events: dict[int, list[tuple[int, str]]] = {
        cid: [] for cid in range(1, n_coders + 1)
    }
    for ts, cid, msg in events:
        coder_events[cid].append((ts, msg))

    def state_symbol(msg: str) -> str:
        if msg == "is compiling":
            return f"{GREEN}█{RESET}"
        if msg == "is debugging":
            return f"{CYAN}▓{RESET}"
        if msg == "is refactoring":
            return f"{MAGENTA}░{RESET}"
        if msg == "has taken a dongle":
            return f"{YELLOW}▒{RESET}"
        if msg == "burned out":
            return f"{RED}✖{RESET}"
        return f"{DIM}·{RESET}"

    print(
        f"{BOLD}CODEXION EXECUTION TIMELINE{RESET}  "
        f"{DIM}(coders={args[0]}, burnout={args[1]}ms, compile={args[2]}ms, "
        f"cooldown={args[6]}ms, scheduler={args[7].upper()}){RESET}"
    )
    print(
        f"Legend: {GREEN}█ compile{RESET}  {CYAN}▓ debug{RESET}  "
        f"{MAGENTA}░ refactor{RESET}  {YELLOW}▒ dongle{RESET}  "
        f"{RED}✖ burnout{RESET}\n"
    )

    compile_ms = int(args[2])
    req_compiles = int(args[5])

    for cid in range(1, n_coders + 1):
        evs = coder_events[cid]
        cells: list[str] = []
        ev_idx = 0
        current = ""
        last_ts = 0
        seen_compiles = 0
        for col in range(width):
            t = int((col / max(width - 1, 1)) * total_ms)
            while ev_idx < len(evs) and evs[ev_idx][0] <= t:
                last_ts, current = evs[ev_idx]
                if current == "is compiling":
                    seen_compiles += 1
                ev_idx += 1
            if (
                current == "is compiling"
                and seen_compiles >= req_compiles
                and t >= last_ts + compile_ms
            ):
                cells.append(f"{DIM}·{RESET}")
            else:
                cells.append(state_symbol(current))
        compiles = sum(1 for _, m in evs if m == "is compiling")
        print(f"  Coder {cid:>2} │ {''.join(cells)} │ ({compiles} compiles)")

    print(f"           0ms{' ' * (width - 10)}{total_ms:>6}ms")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Codexion verifier & timeline visualizer")
    parser.add_argument("--test", action="store_true", help="Run concurrency test suite")
    parser.add_argument("--bench", action="store_true", help="Compare FIFO vs EDF")
    parser.add_argument("--viz", action="store_true", help="Render ASCII Gantt timeline")
    parser.add_argument(
        "--args",
        nargs=8,
        default=["5", "650", "80", "80", "80", "3", "25", "edf"],
        help="8 codexion arguments for --viz",
    )
    ns = parser.parse_args()

    if ns.viz:
        return render_timeline(ns.args)
    if ns.bench:
        return run_benchmark()
    return run_tests()


if __name__ == "__main__":
    sys.exit(main())
