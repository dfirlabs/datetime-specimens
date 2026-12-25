# RFC 2579 DateAndTime Generator

The RFC 2579 generator produces test vectors for SNMPv2-TC DateAndTime octet strings, matching the
dfDateTime RFC2579DateTime class.

## Format Overview

RFC 2579 defines the DateAndTime textual convention as an 8-byte (local time without offset) or
11-byte (with UTC offset) binary octet string: a big-endian 16-bit year, followed by 1-byte fields
for month, day, hour, minute, second, and decisecond, plus an optional 3-byte UTC offset consisting
of an ASCII direction character (+ or -), hours from UTC (0 to 13), and minutes from UTC (0 to 59).

## Reference Implementation

Source file: [rfc2579_date_time/rfc2579_date_time_generator.c](../rfc2579_date_time/rfc2579_date_time_generator.c)

The generator is written in C and links against the Net-SNMP library (libnetsnmp). For each test
case, it converts a UTC instant to time_t via timegm, configures the process time zone using TZ and
tzset, and calls Net-SNMP's reference date_n_time function from net-snmp/library/snmp-tc.h. It
records the returned hexadecimal octets, byte count, and decoded 10-element tuple.

## Building and Running

On Debian or Ubuntu with libsnmp-dev installed:

```bash
make -C rfc2579_date_time
./rfc2579_date_time/generator specimens/rfc2579_date_time.json
```

## Covered Edge Cases

* Pre-POSIX epoch (1969-12-31) and POSIX epoch (1970-01-01) in UTC.
* Positive and negative offsets, half-hour and quarter-hour offsets (-05:30 and +05:45), and a
  sub-hour negative offset (-00:45, testing negative sign handling when offset hours are zero).
* Maximum RFC 2579 offsets (+13:59 and -13:59).
* Eastward and westward year-boundary rollovers where the local calendar year differs from the UTC
  calendar year.
* Non-leap century years (1900 and 2100), leap day 2000, Year 2038, and five-digit year 10000
  (big-endian 0x2710).
