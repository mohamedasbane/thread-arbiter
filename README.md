*Built as part of the 1337 / 42 curriculum by masbane.*

# Thread Arbiter

> Multithreaded POSIX C concurrency engine simulating deadlock-free resource arbitration with FIFO & Earliest-Deadline-First (EDF) scheduling, cooldown condvars, and a Gantt timeline visualizer.

Multiple coder threads share a ring of USB dongles in a co-working hub. To compile, a coder must simultaneously hold both adjacent dongles, after which each released dongle enters a cooldown period before the next queued coder can acquire it. Coders cycle through **compiling → debugging → refactoring** until every coder completes `number_of_compiles_required` compilations — or until a coder misses its `time_to_burnout` deadline.

---

## Architecture & Concurrency Design

```text
                       ┌──────────────────────────┐
                       │     Monitor Thread       │
                       │  polls burnout deadlines │
                       │  & completion counters   │
                       └────────────┬─────────────┘
                                    │ atomic stop + broadcast
     ┌──────────────────────────────┼──────────────────────────────┐
     ▼                              ▼                              ▼
[ Coder 1 ] ──▶ Dongle 0/1     [ Coder 2 ] ──▶ Dongle 1/2     [ Coder N ]
     │           • mutex            │           • mutex            │
     │           • condvar          │           • condvar          │
     │           • FIFO / EDF queue │           • FIFO / EDF queue │
     │           • cooldown timer   │           • cooldown timer   │
     └──────────────────────────────┴──────────────────────────────┘
```

### Synchronization & Safety Guarantees

- **Deadlock Prevention**: Even/odd asymmetric dongle acquisition ordering breaks circular wait (Coffman's fourth condition), and single-coder mode (`N = 1`) cleanly holds its single dongle until burnout without self-queueing.
- **FIFO & EDF Scheduling (`scheduler.c`)**:
  - **`fifo`**: Strict arrival-order wait queue per dongle.
  - **`edf` (Earliest Deadline First)**: Priority-inserted queue sorted by mutex-protected `burnout_deadline = last_compile_start + time_to_burnout`, preventing starvation under contention.
- **Condition-Variable Cooldown Waiting (`dongle.c`)**: Uses absolute `CLOCK_REALTIME` timestamps with `pthread_cond_timedwait` so queued coders sleep with near-zero CPU until both their queue turn and dongle cooldown expire.
- **Exact Burnout & Log Serialization (`monitor.c`, `utils.c`)**: Relative millisecond timestamps (`0`, `80`, `160`, ...) serialized through `state_mutex`. Burnout atomically stops the simulation and wakes all waiting threads before printing, ensuring zero log lines ever appear after `burned out`.
- **Responsive Interruptible Sleep (`smart_sleep`)**: Short-chunk sleep loops let all coder threads exit immediately when the monitor halts the simulation.

---

## Build & Usage

### Compile

```bash
make          # Builds coders/codexion (works from repo root or coders/)
make fclean   # Removes object files and binaries
make re       # Full rebuild
```

### Run

```bash
./coders/codexion <number_of_coders> <time_to_burnout> <time_to_compile> \
    <time_to_debug> <time_to_refactor> <number_of_compiles_required> \
    <dongle_cooldown> <fifo|edf>
```

Example:

```bash
./coders/codexion 5 800 200 200 200 5 50 edf
```

### Arguments

| Argument | Description | Constraints |
| --- | --- | --- |
| `number_of_coders` | Number of coder threads and dongles | `1..15000` |
| `time_to_burnout` | Max milliseconds from last compile start before burnout | `> 0` |
| `time_to_compile` | Milliseconds spent compiling while holding two dongles | `> 0` |
| `time_to_debug` | Milliseconds spent debugging after releasing dongles | `> 0` |
| `time_to_refactor` | Milliseconds spent refactoring before next compile | `> 0` |
| `number_of_compiles_required` | Target compiles per coder for clean completion | `> 0` |
| `dongle_cooldown` | Milliseconds a dongle remains unavailable after release | `>= 0` |
| `scheduler` | Wait-queue scheduling policy | `fifo` or `edf` |

---

## Verification, Benchmarks & Timeline Visualizer

```bash
make test     # Run CLI validation, burnout precision & FIFO/EDF concurrency suite
make bench    # Compare FIFO vs EDF across contention scenarios
make viz      # Render a color-coded ANSI execution Gantt timeline
make asan     # Run under AddressSanitizer + UndefinedBehaviorSanitizer
```

Custom visualizer run:

```bash
python3 tools/verify_and_viz.py --viz --args 5 650 80 80 80 3 25 edf
```

---

## Project Structure

```text
Codexion/
├── Makefile                    # Root convenience targets (all, test, bench, viz, asan)
├── coders/
│   ├── Makefile                # 42-style C build with -Wall -Wextra -Werror -pthread
│   ├── codexion.h              # Shared structs, constants & prototypes
│   ├── main.c                  # Entry point, thread lifecycle & cleanup
│   ├── parsing.c               # Strict CLI parsing & validation
│   ├── simulation.c            # Simulation initialization & atomic stop broadcast
│   ├── dongle.c                # Dongle acquisition, cooldown timedwait & release
│   ├── scheduler.c             # FIFO & EDF priority wait-queue operations
│   ├── routine.c               # Coder thread lifecycle (compile/debug/refactor)
│   ├── monitor.c               # Dedicated burnout & completion monitor thread
│   └── utils.c                 # Overflow-safe ft_atol, timing, smart_sleep & logging
└── tools/
    └── verify_and_viz.py       # Automated verifier, scheduler benchmark & ANSI timeline
```
