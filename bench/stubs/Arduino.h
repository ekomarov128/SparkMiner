// Minimal host stand-in for <Arduino.h>, used only by the benchmarks in bench/.
// The mining code under benchmark only needs the ESP32 memory placement
// attributes, which have no meaning on the host.
#ifndef SPARKMINER_BENCH_ARDUINO_STUB_H
#define SPARKMINER_BENCH_ARDUINO_STUB_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifndef DRAM_ATTR
#define DRAM_ATTR
#endif

#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

#endif // SPARKMINER_BENCH_ARDUINO_STUB_H
