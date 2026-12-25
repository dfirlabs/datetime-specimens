# UUID Version 1 Time Generator

The UUID version 1 time generator produces test vectors for RFC 4122 and RFC 9562 version 1 UUID timestamps, matching the dfDateTime UUIDTime class.

## Format Overview

A UUID version 1 timestamp is an unsigned 60-bit integer counting 100-nanosecond intervals since the Gregorian calendar reform date of October 15, 1582 at 00:00:00 UTC. Inside a 16-byte UUID, those 60 bits are split across three fields (time_low, time_mid, and the lower 12 bits of time_hi_version, whose top 4 bits hold the version nibble 1). The maximum 60-bit timestamp (0x0fffffffffffffff) corresponds to March 31, 5236 at 21:21:00.6846975 UTC.

## Reference Implementation

Source file: [uuid_time/uuid_time_generator.py](../uuid_time/uuid_time_generator.py)

The generator is written in Python and uses the standard library uuid.UUID class. It splits each 60-bit timestamp into time_low, time_mid, and time_hi_version with a fixed, deterministic clock sequence and node identifier so outputs are completely reproducible. It then parses the UUID string back through uuid.UUID and reads uuid_obj.time to verify the round trip.

## Building and Running

With Python 3:

```bash
python3 uuid_time/uuid_time_generator.py specimens/uuid_time/uuid_time.json
```

## Covered Edge Cases

* UUID epoch (0), +1 tick (100 nanoseconds), and one day after epoch.
* Bit-field carry boundaries: maximum 32-bit time_low (0xffffffff), carry from time_low into time_mid (0x100000000), and carry from 48-bit time_mid into time_hi_version (0x1000000000000) without corrupting the version 1 nibble.
* Cross-format epochs: FILETIME (1601) and POSIX (1970) plus one tick before POSIX epoch.
* Non-leap century years (1900 and 2100), leap days in 2000 and 2024, Year 2038, and year 3400 (the approximate limit mentioned in RFC 4122).
* Upper 60-bit limits (max - 1 and max at 0x0fffffffffffffff).
