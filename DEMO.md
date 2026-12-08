# SensorHub Demo Guide

## 1. Run on `qemu_cortex_m3` (Interactive Shell)

Start QEMU inside the dev container:
```bash
docker exec -it -w /workspace/sensorhub sensorhub-box \
  west build -d /tmp/build_qemu -t run
```

Expected boot and periodic summary output:
```text
*** Booting Zephyr OS build 41d10b597304 ***
[00:00:00.000,000] <inf> sensorhub_main: SensorHub v1.0.0 starting on qemu_cortex_m3 (queue_depth=16, avg_window=8)
[00:00:00.000,000] <inf> health_mon: Health monitor started (timeout=3000 ms, check=1000 ms)
[00:00:00.000,000] <inf> processor: Processor thread started (queue depth=16, window=8)
...
[00:00:05.010,000] <inf> reporter: SUMMARY enq=37 proc=37 drop=0 qmax=0/16 lat_avg=64 us lat_max=68 us wdt=0
[00:00:05.010,000] <inf> reporter:   temp   valid=10 inv=0 alm=0 avg=23.629 fault=none
[00:00:05.010,000] <inf> reporter:   hum    valid=7 inv=0 alm=0 avg=53.623 fault=none
[00:00:05.010,000] <inf> reporter:   motion valid=20 inv=0 alm=2 avg=0.125 fault=none
```

## 2. Shell Commands

At the `sensorhub:~$ ` prompt:

- **Inspect pipeline stats:**
  ```text
  sensorhub:~$ hub stats
  === SensorHub Pipeline Statistics ===
  Enqueued:        2286
  Processed:       2286
  Dropped (full):  0
  Queue used/max:  0 / 0 (cap=16)
  Latency (us):    last=68  avg=65  max=68
  Watchdog alerts: 0
  ```

- **Inspect per-sensor channels:**
  ```text
  sensorhub:~$ hub sensors
  === SensorHub Channels ===
  [temp  ] valid=1039 invalid=0 alarms=0 fault=none  stalled=no raw=26.046 C avg=23.595 C
  [hum   ] valid=698 invalid=0 alarms=0 fault=none  stalled=no raw=55.325 %RH avg=52.840 %RH
  [motion] valid=2038 invalid=0 alarms=317 fault=none  stalled=no raw=0.000 evt avg=0.250 evt
  ```

- **Inject an out-of-range fault on temperature:**
  ```text
  sensorhub:~$ hub fault temp range
  [00:41:04.830,000] <wrn> processor: [temp] Out-of-range reading: 200000 milli
  ```

- **Inject a thread-stall fault on motion (triggers watchdog):**
  ```text
  sensorhub:~$ hub fault motion stall
  [00:19:17.460,000] <err> health_mon: WATCHDOG: motion sensor stalled (last heartbeat 410480 ms ago)
  ```

- **Inspect stack usage (`qemu_cortex_m3`):**
  ```text
  sensorhub:~$ hub stacks
  === Thread Stack Usage ===
  Thread analyze:
   temp_sensor_tid     : STACK: unused  648 usage  376 / 1024 ( 36 %); CPU:   0 %
   reporter_tid        : STACK: unused  560 usage  720 / 1280 ( 56 %); CPU:   0 %
   processor_tid       : STACK: unused 1176 usage  360 / 1536 ( 23 %); CPU:   0 %
   motion_sensor_tid   : STACK: unused  648 usage  376 / 1024 ( 36 %); CPU:   0 %
   hum_sensor_tid      : STACK: unused  648 usage  376 / 1024 ( 36 %); CPU:   0 %
   health_mon_tid      : STACK: unused  648 usage  376 / 1024 ( 36 %); CPU:   0 %
  ```

- **Reset counters and clear faults:**
  ```text
  sensorhub:~$ hub reset
  SensorHub statistics and fault modes reset.
  ```

## 3. Run Unit & Integration Tests (`twister`)
```bash
docker exec -w /workspace/sensorhub sensorhub-box bash -c \
  'ZEPHYR_BASE=/workspace/deps/zephyr /workspace/deps/zephyr/scripts/twister -T tests/unit -p native_sim/native/64 -O /tmp/twister-out -v --inline-logs'
```
Expected: `5 of 5 executed test cases passed (100.00%)`.
