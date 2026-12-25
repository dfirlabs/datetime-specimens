# Delphi TDateTime Generator

The Delphi TDateTime generator produces test vectors for Object Pascal and Delphi TDateTime values,
matching the dfDateTime DelphiDateTime class.

## Format Overview

A Delphi TDateTime is an IEEE 754 64-bit floating-point number whose integer part counts days
relative to December 30, 1899 at 00:00:00 and whose fractional part represents the time of day. Its
supported calendar range is January 1, 0001 through December 31, 9999 at millisecond precision.

For dates before December 30, 1899, the integer part is negative while the fractional part still
moves forward through the day. As a result, December 29, 1899 at 06:00:00 is encoded as -1.25
rather than -0.75, creating a discontinuity across zero.

## Reference Implementation

Source file: [delphi_date_time/generator.pas](../delphi_date_time/generator.pas)

The generator is written in Object Pascal and builds with Free Pascal (and is compatible with
Delphi). It calls DateUtils.EncodeDateTime to encode each test case into a TDateTime and
DateUtils.DecodeDateTime to verify the round-trip components. Alongside the decimal floating-point
value, it writes the raw 64-bit IEEE 754 bit pattern and little-endian byte hex string.

## Building and Running

With Free Pascal installed (for example via the fp-compiler package on Debian or Ubuntu):

```bash
fpc -O2 -FEdelphi_date_time delphi_date_time/generator.pas
./delphi_date_time/generator specimens/delphi_date_time.json
```

## Covered Edge Cases

* Minimum and maximum bounds (January 1, 0001 at 00:00:00.000, end of January 1, 0001 with maximum
  negative magnitude, and December 31, 9999 at 23:59:59.999).
* Negative-date discontinuity across the epoch: -1.0, one millisecond after -1.0 (which becomes
  more negative), -1.25, -1.75, and one millisecond before epoch (-1.999999988...).
* Epoch (0.0), one millisecond after epoch, quarter day (0.25), and one day after epoch (1.0).
* Windows FILETIME epoch (-109205.0) and POSIX epoch (25569.0).
* Century leap and non-leap transitions (1900, 2000, 2024, and 2100).
