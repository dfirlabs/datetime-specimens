# Cocoa Time Generator

The Cocoa time generator produces test vectors for Apple Cocoa and CoreFoundation timestamps,
matching the dfDateTime CocoaTime class.

## Format Overview

A Cocoa timestamp is a 64-bit (or occasionally 32-bit) IEEE 754 floating-point number representing
seconds since January 1, 2001 at 00:00:00 UTC. Negative values represent dates prior to 2001.

## Reference Implementation

Source file: [cocoa_time/generator.m](../cocoa_time/generator.m)

The generator is written in Objective-C for macOS using Apple's Foundation and CoreFoundation
frameworks. It constructs each date with NSCalendar (using the Gregorian calendar in UTC) and
NSDateComponents, reads the timestamp via NSDate's timeIntervalSinceReferenceDate method, and
round-trips it back through NSDate dateWithTimeIntervalSinceReferenceDate.

Each vector records the 64-bit double value, the 32-bit float conversion, the exact IEEE 754
hexadecimal bit representations for both widths, and the little-endian 8-byte hexadecimal encoding.

## Building and Running

On macOS:

```bash
make -C cocoa_time
./cocoa_time/generator specimens/cocoa_time.json
```

## Covered Edge Cases

* The Cocoa epoch (0.0) and one day after epoch.
* Negative timestamps near zero, including -1.0, -0.25, -0.000001, and a negative timestamp with a
  non-binary fractional component.
* Smallest positive sub-second value (+0.000001).
* Earlier Apple and Unix epochs (HFS 1904 and POSIX 1970).
* Exact binary fraction (.546875) alongside a modern timestamp in 2025 that demonstrates 32-bit
  float quantization loss compared to 64-bit double.
* Leap and non-leap century boundaries (1900, 2000, 2024, and 2100), Year 2038, and end of year
  9999.
