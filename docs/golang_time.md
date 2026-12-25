# Golang Time Generator

The Golang time generator produces test vectors for Go time.Time binary serialization, matching the
dfDateTime GolangTime class.

## Format Overview

Go's time.Time.MarshalBinary serializes a timestamp into a compact big-endian binary buffer
relative to January 1, 0001 at 00:00:00 UTC:

* Version 1 (15 bytes): a 1-byte version number (1), an 8-byte signed UTC second count since
  year 1, a 4-byte nanosecond fraction, and a 2-byte signed time zone offset in minutes
  (where -1 is a sentinel representing UTC).
* Version 2 (16 bytes, introduced in Go 1.24): uses version byte 2 and appends a 1-byte signed
  sub-minute time zone offset in seconds (-59 to +59).

## Reference Implementation

Source files:

* [golang_time/main.go](../golang_time/main.go)
* [golang_time/go.mod](../golang_time/go.mod)

The generator is written in Go and calls the standard library time.Date, MarshalBinary, and
UnmarshalBinary functions directly. It records the raw hexadacimal bytes, byte count, binary
version, and both the local and UTC ISO 8601 strings recovered after unmarshaling.

## Building and Running

With Go 1.24 or newer:

```bash
(cd golang_time && go run . ../specimens/golang_time/golang_time.json)
```

## Covered Edge Cases

* Go zero value / epoch (January 1, 0001 UTC) and a local 0001-01-01 +01:00 timestamp whose stored
  UTC second count is negative (-3600).
* Distinction between time.UTC (encoded with the -1 minute sentinel, 0xffff) and FixedZone(+00:00)
  (encoded with 0x0000).
* POSIX epoch crossings in both directions: local time in 1969 with a UTC instant in 1970, and
  local time in 1970 with a UTC instant in 1969.
* Small nanosecond values with leading zeros (1 nanosecond and 56789 nanoseconds).
* Non-hour offsets (+05:45 across the 2024 leap day) and year-boundary crossings with +14:00
  and -12:00.
* Version 2 binary serialization with positive and negative sub-minute offsets (+01:00:30,
  \-00:30:45, +00:00:59, and -00:00:59).
* Year 2038 boundaries, end of year 9999, and five-digit year 10000.
