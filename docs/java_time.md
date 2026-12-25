# Java Time Generator

The Java time generator produces test vectors for Java millisecond timestamps, matching the
dfDateTime JavaTime class.

## Format Overview

A Java java.util.Date timestamp is a signed 64-bit integer counting milliseconds since January 1,
1970 at 00:00:00 UTC. Negative values represent timestamps before 1970.

## Reference Implementation

Source file: [java_time/Generator.java](../java_time/Generator.java)

The generator is written in Java and uses the JDK standard library classes java.time.ZonedDateTime,
java.time.Instant, and java.util.Date. Each test case is constructed as a UTC ZonedDateTime,
converted to a java.util.Date via Date.from(instant) to obtain getTime(), and round-tripped back
through new Date(millis).toInstant(). Each vector records the signed 64-bit millisecond value and
its 8-byte big-endian hexadecimal representation.

## Building and Running

With a JDK installed:

```bash
javac java_time/Generator.java
java -cp java_time Generator specimens/java_time.json
```

## Covered Edge Cases

* Epoch (0), +1 millisecond, -1 millisecond, -1000 milliseconds, and -999 milliseconds
  (1969-12-31 23:59:59.001, testing negative sub-second division and remainder logic).
* Signed 32-bit integer millisecond rollover on January 25, 1970 (2147483647 to 2147483648).
* Signed 32-bit POSIX second boundaries in 1901 and 2038 (including one second past Y2038).
* Historical milestones: proleptic Gregorian year 0001, October 14 and October 15, 1582
  (highlighting the proleptic Gregorian behavior of java.time.Instant versus legacy Julian calendar
  cutovers), Windows FILETIME epoch (1601), and 1900.
* Leap and non-leap century boundaries (1900, 2000, 2024, and 2100), end of year 9999, and
  five-digit year 10000.
