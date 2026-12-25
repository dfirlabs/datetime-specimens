# POSIX Time Generator

The POSIX time generator produces test vectors for Unix and POSIX timestamps across four
resolutions, matching the dfDateTime PosixTime, PosixTimeInMilliseconds, PosixTimeInMicroseconds,
and PosixTimeInNanoseconds classes.

## Format Overview

A POSIX timestamp is a signed integer counting seconds (or milliseconds, microseconds, or
nanoseconds) since January 1, 1970 at 00:00:00 UTC. Negative values represent dates and times prior
to 1970.

## Reference Implementation

Source file: [posix_time/generator.c](../posix_time/generator.c)

The generator is written in C using the POSIX and glibc time.h functions timegm and gmtime_r, along
with struct timeval (microsecond precision) and struct timespec (nanosecond precision). For each
test case, it computes exact 128-bit integer totals for milliseconds, microseconds, and nanoseconds
so values far outside 64-bit nanosecond range (such as year 0001 and year 10000) never overflow
during generation.

## Building and Running

On Linux or another POSIX system:

```bash
make -C posix_time
./posix_time/generator specimens/posix_time.json
```

## Covered Edge Cases

* Epoch (0), +1 nanosecond, -1 second, -1 nanosecond, -0.25 seconds, and 1969-12-31
  23:59:59.000000001 (which distinguishes truncation toward zero from floor division on negative
  sub-second timestamps).
* Signed 32-bit boundaries: INT32_MIN - 1, INT32_MIN (1901-12-13), INT32_MAX (2038-01-19), and
  INT32_MAX + 1.
* Unsigned 32-bit boundaries: UINT32_MAX (2106-02-07) and UINT32_MAX + 1.
* Exact signed 64-bit nanosecond limits: September 21, 1677 and April 11, 2262.
* Century leap and non-leap rules: 1900 (non-leap), 2000 (leap), 2024 (leap), 2100 (non-leap),
  and 2400 (leap).
* Wide calendar range from proleptic Gregorian year 0001 through year 9999 and five-digit
  year 10000.
