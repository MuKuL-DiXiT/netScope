# SensorHub — Multi-Threaded Zephyr RTOS Sensor Pipeline

SensorHub is a production-structured Zephyr RTOS application that simulates a multi-sensor embedded data pipeline entirely in simulation (`native_sim/native/64` and `qemu_cortex_m3`), with no physical hardware required.

---

## Architecture

```mermaid
flowchart LR
    T["Temp Thread\n(prio 5, 500 ms)"] -->|"k_msgq_put\n(K_NO_WAIT)"| Q[["sensor_msgq\n(k_msgq, depth=16)"]]
    H["Humidity Thread\n(prio 5, 750 ms)"] -->|"k_msgq_put\n(K_NO_WAIT)"| Q
    M["Motion Thread\n(prio 5, 250 ms)"] -->|"k_msgq_put\n(K_NO_WAIT)"| Q

    Q -->|"k_msgq_get\n(K_FOREVER)"| P["Processor Thread\n(prio 3)"]
    P -->|"lock stats_mutex"| S[("pipeline_stats\n(moving avg + alarms)")]

    T -.->|"heartbeat"| HB["Heartbeat Timestamps\n(k_spinlock)"]
    H -.->|"heartbeat"| HB
    M -.->|"heartbeat"| HB
    HB --> W["Health Monitor Thread\n(prio 2, 1000 ms)"]
    W -->|"stalled flag"| S

    S --> R["Reporter Thread\n(prio 7, 5000 ms)"]
    S --> SH["Zephyr Shell\n(hub stats/sensors/fault/reset/stacks)"]
```

### Key Files
- `west.yml` — West manifest pinning Zephyr `v4.5.0` and minimal HAL/libc modules (`cmsis`, `cmsis_6`, `picolibc`).
- `Kconfig` / `prj.conf` — Tunable pipeline parameters (`CONFIG_SENSORHUB_*`), logging, shell, and stack diagnostics.
- `boards/native_sim_native_64.conf` & `boards/qemu_cortex_m3.conf` — Target-specific overrides (e.g., `CONFIG_THREAD_ANALYZER=y` on `qemu_cortex_m3`).
- `src/sensorhub_types.h` / `src/types.c` — Fixed-size `sensor_reading` struct, physical bounds, alarm thresholds, and CLI parsers.
- `src/sensor_sim.{h,c}` — 3 simulated sensor threads with deterministic `xorshift32` noise and runtime fault injection.
- `src/processor.{h,c}` — `k_msgq` consumer, range validation, stuck-value detection, O(1) ring-buffer moving average, threshold alarms, and `stats_mutex`.
- `src/health_mon.{h,c}` — Software watchdog/health monitor thread detecting stalled sensor threads.
- `src/logger_thread.c` — Periodic summary reporter using Zephyr's deferred logging subsystem.
- `src/shell_cmds.c` — Interactive Zephyr shell commands (`hub stats`, `hub sensors`, `hub fault`, `hub reset`, `hub stacks`).
- `tests/unit/` — `ztest` unit & integration suite executed via `twister`.

---

## Versions & Environment Setup

- **Zephyr RTOS**: `v4.5.0` (`41d10b597`)
- **Zephyr SDK**: `v1.0.1` (`arm-zephyr-eabi` + hosttools)
- **West**: `1.5.0`
- **Targets**: `native_sim/native/64` (POSIX 64-bit simulator) and `qemu_cortex_m3` (TI LM3S6965 Cortex-M3)

> **macOS note:** Zephyr's `native_sim` target compiles to a Linux ELF executable using the POSIX arch layer, which is not supported natively on macOS. On macOS, use the included `docker/Dockerfile` (Ubuntu 24.04 + Zephyr SDK `v1.0.1` + `west` + `qemu-system-arm` + `cppcheck` + `clang-format`).

### 1. Build & Start the Dev Container (macOS or Linux)
```bash
docker build -t sensorhub-dev -f docker/Dockerfile .
docker run -d --name sensorhub-box -w /workspace/sensorhub -v "$PWD:/workspace/sensorhub" sensorhub-dev sleep infinity
```

### 2. Initialize West & Fetch Zephyr `v4.5.0`
```bash
docker exec -w /workspace/sensorhub sensorhub-box bash -c '
  west init -l .
  west update --narrow -o=--depth=1
  pip install --no-cache-dir \
    -r /workspace/deps/zephyr/scripts/requirements-base.txt \
    -r /workspace/deps/zephyr/scripts/requirements-run-test.txt \
    -r /workspace/deps/zephyr/scripts/requirements-build-test.txt
  west zephyr-export
'
```

---

## Build, Run, and Test Commands

### Build & Run on `native_sim/native/64`
```bash
docker exec -w /workspace/sensorhub sensorhub-box \
  west build -p always -b native_sim/native/64 -d /tmp/build_native .
docker exec -w /workspace/sensorhub sensorhub-box \
  timeout 6 /tmp/build_native/zephyr/zephyr.exe || true
```

### Build & Run on `qemu_cortex_m3`
```bash
docker exec -w /workspace/sensorhub sensorhub-box \
  west build -p always -b qemu_cortex_m3 -d /tmp/build_qemu .
docker exec -it -w /workspace/sensorhub sensorhub-box \
  west build -d /tmp/build_qemu -t run
```
*(Exit QEMU with `Ctrl+A`, then `x`.)*

### Run `ztest` Suite via `twister`
```bash
docker exec -w /workspace/sensorhub sensorhub-box bash -c \
  'ZEPHYR_BASE=/workspace/deps/zephyr /workspace/deps/zephyr/scripts/twister -T tests/unit -p native_sim/native/64 -O /tmp/twister-out -v --inline-logs'
```

### Formatting & Static Analysis
```bash
docker exec -w /workspace/sensorhub sensorhub-box bash -c \
  'clang-format --dry-run --Werror src/*.c src/*.h tests/unit/src/*.c && \
   cppcheck --enable=warning,style,performance,portability --error-exitcode=1 --suppress=missingIncludeSystem -I src src/'
```

---

## Design Decisions & Trade-offs

1. **`k_msgq` over `k_fifo` or `zbus`**:
   - Sensor readings are uniform, fixed-size structs (`24` bytes including alignment, no pointers). `K_MSGQ_DEFINE` allocates the ring buffer statically at compile time with zero heap usage and copies by value in O(1), avoiding `k_malloc`/`k_free` or slab lifetime management required by `k_fifo`. `zbus` is ideal for many-to-many pub/sub fan-out, whereas SensorHub has a single consumer (`processor_thread`), making `k_msgq` simpler and lower-overhead.
2. **Non-blocking `K_NO_WAIT` + Drop-Newest Policy**:
   - Producers call `k_msgq_put(..., K_NO_WAIT)`. If the queue is full, the newest sample is dropped and `total_dropped` is incremented. A sensor thread never blocks waiting for the consumer, preventing priority inversion or cascading stalls across sensors.
3. **Fixed-Point Milli-Units (`int32_t`)**:
   - `qemu_cortex_m3` (Cortex-M3) lacks a hardware FPU. Using `int32_t` milli-units (e.g., `24000` = `24.000 °C`) avoids soft-float code bloat, satisfies `-Wdouble-promotion`, and makes unit assertions exact.
4. **Software Health Monitor vs. Hardware `drivers/watchdog.h`**:
   - `native_sim` does not provide a hardware watchdog device by default. A dedicated `health_mon` thread checks per-sensor heartbeats against `CONFIG_SENSORHUB_WATCHDOG_TIMEOUT_MS` so stall detection works identically on both `native_sim/native/64` and `qemu_cortex_m3` and can be unit-tested deterministically in `ztest`.
5. **No Dynamic Allocation & No Busy-Waiting**:
   - All threads (`K_THREAD_DEFINE`), message queues (`K_MSGQ_DEFINE`), and mutexes (`K_MUTEX_DEFINE`) are statically allocated. Threads block on `k_sleep()` or `k_msgq_get(..., K_FOREVER)`.
6. **Thread Priorities & Stack Sizes**:
   - `health_mon_tid` (**prio 2**, stack **1024 B**): Highest app priority so stall detection runs on time even under heavy producer load.
   - `processor_tid` (**prio 3**, stack **1536 B**): Higher than producers so it preempts and drains `sensor_msgq` immediately, keeping queue depth and latency minimal.
   - `temp_sensor_tid`, `hum_sensor_tid`, `motion_sensor_tid` (**prio 5**, stack **1024 B** each): Equal priority; they sleep between deterministic sample periods (`500 ms`, `750 ms`, `250 ms`).
   - `reporter_tid` (**prio 7**, stack **1280 B**): Lowest app priority; formats periodic `LOG_INF` summaries without delaying data processing.

---

## Measured Results

### 1. End-to-End Latency & Queue Depth (`qemu_cortex_m3` & `native_sim/native/64`)
- **`qemu_cortex_m3`** (measured via `hub stats` and `reporter` over ~6,671 samples):
  - **End-to-end latency (`k_cycle_get_32` -> `k_cyc_to_us_floor64`)**: `avg = 65 us`, `max = 68 us`
  - **Max queue depth**: `0 / 16` under normal load (because `processor_tid` at prio `3` preempts prio `5` producers immediately on `k_msgq_put`)
  - **Dropped messages (normal load)**: `0`
- **`native_sim/native/64`** (6 s run, 37 samples):
  - **End-to-end latency**: `0 us` (POSIX simulator tick granularity)
  - **Max queue depth**: `0 / 16`, **Dropped**: `0`
- **Queue Overflow Under Load (`ztest` `test_queue_overflow_drop_policy`)**:
  - With `CONFIG_SENSORHUB_QUEUE_DEPTH=8`, enqueueing 11 readings without draining resulted in `total_enqueued = 8`, `total_dropped = 3`, `max_queue_depth = 8`.

### 2. Thread Stack Usage (`qemu_cortex_m3` via `hub stacks` / `CONFIG_THREAD_ANALYZER`)
```text
temp_sensor_tid     : STACK: unused  648 usage  376 / 1024 ( 36 %); CPU:   0 %
reporter_tid        : STACK: unused  560 usage  720 / 1280 ( 56 %); CPU:   0 %
processor_tid       : STACK: unused 1176 usage  360 / 1536 ( 23 %); CPU:   0 %
motion_sensor_tid   : STACK: unused  648 usage  376 / 1024 ( 36 %); CPU:   0 %
hum_sensor_tid      : STACK: unused  648 usage  376 / 1024 ( 36 %); CPU:   0 %
health_mon_tid      : STACK: unused  648 usage  376 / 1024 ( 36 %); CPU:   0 %
```
*(Note: `CONFIG_THREAD_ANALYZER` is disabled on `native_sim` because Zephyr's `THREAD_ANALYZER` Kconfig depends on `!ARCH_POSIX`.)*

### 3. Unit & Integration Tests (`twister`) & Static Analysis
- **`twister -T tests/unit -p native_sim/native/64`**: `5 of 5` test cases passed (`100.00%`), `0` warnings.
- **`cppcheck`**: `7/7` source files checked, `0` errors/warnings.
- **`clang-format --dry-run --Werror`**: `0` formatting violations.

---

## Limitations

- **Simulated Sensors Only**: Temperature, humidity, and motion values are generated synthetically using a seeded `xorshift32` PRNG; no physical I2C/SPI/GPIO hardware drivers are used.
- **Software Watchdog**: Stall detection is implemented via a software health-monitor thread rather than a hardware `wdt` peripheral, because `native_sim` has no hardware watchdog enabled by default.
- **Host Requirement for `native_sim`**: `native_sim/native/64` produces a Linux ELF binary and requires Linux (or Docker on macOS/Windows).
