cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(sensorhub VERSION 1.0.0 LANGUAGES C)

# Enforce strict compiler warnings as errors on application sources
target_compile_options(app PRIVATE
  -Wall
  -Wextra
  -Werror
  -Wshadow
  -Wdouble-promotion
)

target_include_directories(app PRIVATE src)

target_sources(app PRIVATE
  src/main.c
  src/types.c
  src/sensor_sim.c
  src/processor.c
  src/health_mon.c
  src/logger_thread.c
  src/shell_cmds.c
)
