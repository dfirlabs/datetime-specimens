# OLE Automation Date Generator

The OLE Automation date generator produces test vectors for Windows COM and OLE Automation VT_DATE
values, matching the dfDateTime OLEAutomationDate class.

## Format Overview

An OLE Automation date (DATE or VT_DATE) is an IEEE 754 64-bit floating-point number where the
integer portion counts days from December 30, 1899 and the fractional portion represents the time
of day. Like Delphi TDateTime, negative dates count days backward while the fractional part still
increases forward through the day, so December 29, 1899 at 06:00:00 is -1.25.

Win32 SystemTimeToVariantTime supports years 0100 through 9999 at 1-second resolution (milliseconds
in SYSTEMTIME are ignored by the Win32 function).

## Reference Implementation

Source file: [ole_automation_date/generator.c](../ole_automation_date/generator.c)

The generator is written in C for Windows and links against oleaut32. It encodes each SYSTEMTIME
with SystemTimeToVariantTime and decodes the resulting double back with VariantTimeToSystemTime.
Alongside the decimal floating-point value, it records the exact IEEE 754 64-bit hexadecimal bit
pattern and little-endian byte hexadecimal string.

## Building and Running

On Windows with MSVC:

```cmd
cl /W4 /O2 /Fe:ole_automation_date\generator.exe
ole_automation_date\generator.c oleaut32.lib
ole_automation_date\generator.exe
specimens\ole_automation_date.json
```

With MinGW:

```bash
gcc -Wall -Wextra -O2 -o ole_automation_date/generator.exe
ole_automation_date/generator.c -loleaut32
```

## Covered Edge Cases

* Win32 lower and upper bounds: January 1, 0100 at 00:00:00, January 1, 0100 at 23:59:59 (largest
  negative magnitude), and December 31, 9999 at 23:59:59.
* Discontinuity across zero: -1.0, one second after -1.0 (which moves further negative), -1.25,
  -1.75, one second before epoch (-1.99998842...), 0.0, one second after epoch, 0.25, and the last
  second of the epoch day.
* Non-leap century year 1900 (confirming February 28 transitions directly to March 1 at 61.0,
  unlike the historical Excel 1900 leap-year bug).
* Cross-format epochs: Windows FILETIME (-109205.0) and POSIX (25569.0).
* Leap days in 2000 and 2024, and non-leap year 2100.
