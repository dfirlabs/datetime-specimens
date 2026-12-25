# WebKit Time Generator

The WebKit time generator produces test vectors for Chromium and WebKit timestamps, matching the
dfDateTime WebKitTime class.

## Format Overview

A WebKit (or Chromium base::Time) timestamp is a signed 64-bit integer counting microseconds since
January 1, 1601 at 00:00:00 UTC. Negative values represent timestamps prior to 1601.

## Reference Implementation

Source file: [webkit_time/webkit_time_generator.c](../webkit_time/webkit_time_generator.c)

The generator is written in C and mirrors Chromium's base::Time implementation across operating
systems:

* On POSIX platforms (matching Chromium's base/time/time_exploded_posix.cc), it calls timegm and
  gmtime_r and applies Chromium's exact offset constant kTimeTToMicrosecondsOffset
  (11644473600000000 microseconds).
* On Windows (matching Chromium's base/time/time_win.cc), it calls SystemTimeToFileTime and
  FileTimeToSystemTime and scales between 100-nanosecond ticks and microseconds.

Each vector records the signed 64-bit microsecond value and its 8-byte little-endian hex
representation.

## Building and Running

On Linux or POSIX:

```bash
make -C webkit_time
./webkit_time/generator specimens/webkit_time.json
```

On Windows with MSVC:

```cmd
cl /W4 /O2 /Fe:webkit_time\generator.exe webkit_time\generator.c
webkit_time\generator.exe specimens\webkit_time.json
```

## Covered Edge Cases

* Negative pre-epoch timestamps: proleptic Gregorian year 0001, year 1600, one microsecond before
  epoch (-1), and 1600-12-31 23:59:59.000001 (-999999, testing negative modulo arithmetic).
* Epoch (0), +1 microsecond, and one day after epoch.
* POSIX epoch (11644473600000000) and one microsecond before it.
* Century leap and non-leap transitions (1900, 2000, 2024, and 2100), Year 2038 and overflow, end
  of year 9999, and five-digit year 10000.
