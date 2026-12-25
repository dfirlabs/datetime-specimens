# SYSTEMTIME Generator

The SYSTEMTIME generator produces test vectors for the Windows 16-byte SYSTEMTIME calendar
structure, matching the dfDateTime Systemtime class.

## Format Overview

A Windows SYSTEMTIME structure consists of eight 16-bit unsigned little-endian integers: wYear,
wMonth, wDayOfWeek (0 for Sunday through 6 for Saturday), wDay, wHour, wMinute, wSecond, and
wMilliseconds. Its supported range spans January 1, 1601 through December 31, 30827 at millisecond
resolution.

## Reference Implementation

Source file: [systemtime/generator.c](../systemtime/generator.c)

The generator is written in C for Windows using the Win32 API. For each test case, it populates a
SYSTEMTIME without setting wDayOfWeek, converts it through SystemTimeToFileTime and back through
FileTimeToSystemTime so Windows computes the authoritative day of week and validates calendar
bounds, and writes both the 8-element tuple and the raw 16-byte little-endian hexadecimal
representation.

## Building and Running

On Windows with MSVC:

```cmd
cl /W4 /O2 /Fe:systemtime\generator.exe systemtime\generator.c
systemtime\generator.exe specimens\systemtime.json
```

With MinGW:

```bash
gcc -Wall -Wextra -O2 -o systemtime/generator.exe systemtime/generator.c
```

## Covered Edge Cases

* Minimum valid SYSTEMTIME (January 1, 1601) and maximum dfDateTime SYSTEMTIME (December 31, 30827
  at 23:59:59.999).
* Complete weekday coverage across all seven wDayOfWeek values (Sunday = 0 through Saturday = 6)
  to catch Sunday-versus-Monday indexing bugs.
* One millisecond before POSIX epoch and POSIX epoch itself.
* Leap and non-leap century boundaries (1900, 2000, 2024, and 2100), Year 2038, end of year 9999,
  and five-digit year 10000.
