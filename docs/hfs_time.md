# HFS Time Generator

The HFS time generator produces test vectors for Apple HFS and HFS+ timestamps, matching the
dfDateTime HFSTime class.

## Format Overview

An HFS timestamp is an unsigned 32-bit integer counting seconds since January 1, 1904 at 00:00:00.
Its full range runs from January 1, 1904 at 00:00:00 through February 6, 2040 at 06:28:15. In
classic HFS, values are typically local time; in HFS+ and HFSX, values are stored in UTC.

## Reference Implementation

Source file: [hfs_time/generator.m](../hfs_time/generator.m)

The generator is written in Objective-C for macOS using Apple's Foundation and CoreFoundation
frameworks. It constructs each calendar date via NSCalendar and NSDateComponents, obtains the
CoreFoundation absolute time, shifts it with Apple's kCFAbsoluteTimeIntervalSince1904 constant to
produce the unsigned 32-bit HFS value, and round-trips it back through NSDate. Each vector includes
the decimal integer and its 4-byte big-endian hexadecimal representation (matching HFS+ on-disk byte
order).

## Building and Running

On macOS:

```bash
make -C hfs_time
./hfs_time/generator specimens/hfs_time.json
```

## Covered Edge Cases

* HFS epoch (0), one second after epoch (1), one day after epoch, and leap day in 1904.
* POSIX epoch (2082844800) and one second before it.
* Signed 32-bit HFS rollover in January 1972 (0x7fffffff to 0x80000000), catching implementations
  that mistakenly decode HFS timestamps as signed 32-bit integers.
* Cocoa epoch (3061152000), leap days in 2000 and 2024, and Year 2038 boundaries.
* Upper 32-bit unsigned limits (UINT32_MAX - 1 and UINT32_MAX on February 6, 2040).
