# FAT Date Time and FAT Timestamp Generator

The FAT date time generator produces test vectors for DOS and Windows FAT timestamps, matching the
dfDateTime FATDateTime and FATTimestamp classes.

## Format Overview

A FAT date time packs a 16-bit date (lower 16 bits: 5-bit day, 4-bit month, 7-bit year offset from
1980) and a 16-bit time (upper 16 bits: 5-bit two-second count, 6-bit minute, 5-bit hour) into a
32-bit unsigned value. Its range runs from January 1, 1980 through December 31, 2107 at 2-second
resolution.

FAT directory entries also store a 10-millisecond sub-two-second creation time field (CrtTimeTenth,
ranging from 0 to 199), which dfDateTime represents as FATTimestamp: the number of 10-millisecond
intervals since January 1, 1980.

## Reference Implementation

Source file: [fat_date_time/generator.c](../fat_date_time/generator.c)

The generator is written in C for Windows using the Win32 API. It converts each SYSTEMTIME to a
FILETIME with SystemTimeToFileTime, encodes the FAT date and time words via FileTimeToDosDateTime,
computes the 10-millisecond FATTimestamp offset relative to the 1980 FILETIME epoch, and decodes
the FAT words back through DosDateTimeToFileTime and FileTimeToSystemTime.

## Building and Running

On Windows with MSVC:

```cmd
cl /W4 /O2 /Fe:fat_date_time\generator.exe fat_date_time\generator.c
fat_date_time\generator.exe specimens\fat_date_time.json
```

With MinGW:

```bash
gcc -Wall -Wextra -O2 -o fat_date_time/generator.exe
fat_date_time/generator.c
```

## Covered Edge Cases

* FAT epoch (January 1, 1980 at 00:00:00) and smallest non-zero 10-millisecond FATTimestamp
  (+10 ms).
* Odd-second rounding behavior in Win32 FileTimeToDosDateTime, including mid-minute odd seconds,
  second 59 rolling into the next minute, and December 31 at 23:59:59 rolling into the next year.
* Maximum 10-millisecond sub-two-second offset (1990 ms past an even second).
* Year 2038 boundaries, leap days in 2000, 2024, and 2080, and the non-leap century year 2100
  (which falls inside the 1980 to 2107 FAT range).
* Both the traditional DOS upper bound (December 31, 2099) and the full 7-bit year maximum
  (December 31, 2107 at 23:59:58).

## Reference Implementation Quirk

Win32 FileTimeToDosDateTime rounds odd seconds up to the next even second rather than truncating
down. The round-trip output in each vector reflects the exact timestamp Win32 produces after
decoding with DosDateTimeToFileTime.
