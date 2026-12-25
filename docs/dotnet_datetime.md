# .NET DateTime Generator

The .NET DateTime generator produces test vectors for .NET System.DateTime tick values, matching
the dfDateTime DotNetDateTime class.

## Format Overview

A .NET DateTime stores the number of 100-nanosecond intervals (ticks) since January 1, 0001 at
00:00:00 in the proleptic Gregorian calendar, up to December 31, 9999 at 23:59:59.9999999. When
serialized with DateTime.ToBinary, the upper two bits of the 64-bit integer encode the DateTimeKind
(Unspecified, Utc, or Local).

## Reference Implementation

Source file: [dotnet_datetime/Program.cs](../dotnet_datetime/Program.cs)

The generator is a C# console application targeting .NET 8. It constructs System.DateTime instances
with explicit DateTimeKind values, adds sub-second ticks with AddTicks, and records Ticks,
ToBinary, the hexadecimal binary value, and the little-endian 8-byte representation of Ticks. Each
value is then reconstructed with the DateTime(long ticks, DateTimeKind kind) constructor for
round-trip verification.

## Building and Running

With the .NET 8 SDK installed:

```bash
dotnet run --project dotnet_datetime -- specimens/dotnet_datetime.json
```

## Covered Edge Cases

* DateTime.MinValue with both DateTimeKind.Utc and DateTimeKind.Unspecified, illustrating the top
  two kind bits in ToBinary.
* Smallest non-zero tick value (Ticks = 1) and one tick below DateTime.MaxValue.
* DateTime.MaxValue (December 31, 9999 at 23:59:59.9999999).
* Cross-format epoch values: FILETIME (1601), OLE Automation (1899-12-30), and POSIX (1970), plus
  one tick before POSIX epoch.
* Leap and non-leap century transitions (1900, 2000, 2024, and 2100) and Year 2038.
