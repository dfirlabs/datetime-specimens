# FILETIME Generator

The FILETIME generator produces test vectors for Windows FILETIME values, matching the dfDateTime
Filetime class.

## Format Overview

A Windows FILETIME is an unsigned 64-bit integer (commonly stored in a structure of two 32-bit
unsigned integers, dwLowDateTime and dwHighDateTime) representing the number of 100-nanosecond
intervals since January 1, 1601 at 00:00:00 UTC.

## Reference Implementation

Source file: [filetime/generator.c](../filetime/generator.c)

The generator is written in C for Windows using the Win32 API. It converts each SYSTEMTIME to a
FILETIME with SystemTimeToFileTime, adds any sub-millisecond 100-nanosecond ticks to the 64-bit
value, and round-trips it back through FileTimeToSystemTime. Each vector records the combined
64-bit integer, the separate dwLowDateTime and dwHighDateTime fields, and the 8-byte little-endian
hexadecimal representation.

## Building and Running

On Windows with MSVC:

```cmd
cl /W4 /O2 /Fe:filetime\generator.exe filetime\generator.c
filetime\generator.exe specimens\filetime.json
```

With MinGW:

```bash
gcc -Wall -Wextra -O2 -o filetime/generator.exe filetime/generator.c
```

## Covered Edge Cases

* FILETIME epoch (0) and smallest non-zero value (1 tick, 100 nanoseconds after epoch).
* 32-bit word boundary between dwLowDateTime (0xffffffff) and the first carry into dwHighDateTime
  (0x100000000).
* Cross-format epochs: OLE Automation (1899-12-30), POSIX (1970-01-01) plus one tick before it, and
  FAT (1980-01-01).
* Leap and non-leap century boundaries (1900, 2000, 2024, and 2100) and Year 2038.
* End of year 9999, five-digit year 10000, and the Win32 SYSTEMTIME upper year limit (December 31,
  30827 at 23:59:59.9999999).
