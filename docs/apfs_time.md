# APFS Time Generator

The APFS time generator produces test vectors for Apple File System timestamps, matching the
dfDateTime APFSTime class.

## Format Overview

An APFS timestamp is a signed 64-bit integer counting nanoseconds since the POSIX epoch of January
1, 1970 at 00:00:00 UTC. Negative values represent times before 1970. The full signed 64-bit range
spans from September 21, 1677 at 00:12:43.145224192 UTC through April 11, 2262 at
23:47:16.854775807 UTC.

## Reference Implementation

Source file: [apfs_time/generator.c](../apfs_time/generator.c)

The generator is written in C and is intended to run on macOS against an APFS volume. For each test
case, it converts calendar fields into a timespec with timegm, applies that timestamp to a
temporary file on disk using utimensat, reads the stored modification time back from the kernel
with stat (st_mtimespec), and computes the signed 64-bit nanosecond count from the returned
timespec. It also queries statfs to record the active filesystem type in the specimen metadata.

## Building and Running

On macOS:

```bash
make -C apfs_time
./apfs_time/generator specimens/apfs_time.json
```

## Covered Edge Cases

* Minimum and maximum signed 64-bit nanosecond boundaries (INT64_MIN, INT64_MIN + 1, INT64_MAX - 1,
  and INT64_MAX).
* Pre-epoch timestamps, including one second before epoch, one nanosecond before epoch, and one
  nanosecond past the last second of 1969 (which exercises negative modulo handling).
* Smallest positive timestamp (+1 nanosecond after 1970).
* Signed 32-bit POSIX boundaries in 1901 and 2038, including one second past the Year 2038 limit.
* Century leap and non-leap years (1900, 2000, 2024, and 2100).

## Notes

Because timestamps are written to and read back from the live filesystem, any test case rejected by
utimensat on the host OS is skipped and logged to standard error rather than synthesized.
