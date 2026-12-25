#!/usr/bin/env python3
"""UUID version 1 timestamp test vector generator.

Uses Python's standard library uuid.UUID (RFC 4122 / RFC 9562) implementation
to encode and decode 60-bit 100-nanosecond UUID version 1 timestamps.
"""

import datetime
import json
import os
import platform
import sys
import uuid

# Difference between UUID epoch (1582-10-15) and POSIX epoch (1970-01-01) in
# 100-nanosecond intervals (RFC 4122 section 4.2.1.4).
UUID_EPOCH = datetime.datetime(1582, 10, 15, 0, 0, 0, tzinfo=datetime.timezone.utc)
HUNDRED_NS_PER_SECOND = 10_000_000
MAX_UUID_TIME = (1 << 60) - 1

# Deterministic RFC 4122 clock_seq and node for reproducible specimens.
FIXED_CLOCK_SEQ_HI_VARIANT = 0xBE  # RFC 4122 variant (10xx)
FIXED_CLOCK_SEQ_LOW = 0x53
FIXED_NODE = 0x525400123456

TEST_CASES = [
    (
        "uuid_epoch",
        "UUID v1 epoch (1582-10-15 00:00:00.0000000 UTC)",
        1582,
        10,
        15,
        0,
        0,
        0,
        0,
    ),
    (
        "one_tick_after_epoch",
        "One 100ns tick after UUID v1 epoch (timestamp = 1)",
        1582,
        10,
        15,
        0,
        0,
        0,
        1,
    ),
    (
        "time_low_max",
        "Maximum 32-bit time_low field (0x0000000ffffffff)",
        1582,
        10,
        15,
        0,
        7,
        9,
        4967295,
    ),
    (
        "time_low_overflow",
        "Carry from 32-bit time_low into time_mid (0x000000100000000)",
        1582,
        10,
        15,
        0,
        7,
        9,
        4967296,
    ),
    (
        "day_after_epoch",
        "One day after UUID v1 epoch (1582-10-16 00:00:00 UTC)",
        1582,
        10,
        16,
        0,
        0,
        0,
        0,
    ),
    (
        "filetime_epoch",
        "Windows FILETIME epoch (1601-01-01 00:00:00 UTC)",
        1601,
        1,
        1,
        0,
        0,
        0,
        0,
    ),
    (
        "time_mid_overflow",
        "Carry from 48-bit time_mid into time_hi_version (0x0001000000000000)",
        1583,
        9,
        5,
        18,
        29,
        36,
        7106560,
    ),
    (
        "non_leap_year_1900",
        "Day after Feb 28 in non-leap century year 1900",
        1900,
        3,
        1,
        0,
        0,
        0,
        0,
    ),
    (
        "pre_posix_epoch_one_tick",
        "One 100ns tick before POSIX epoch (1969-12-31 23:59:59.9999999 UTC)",
        1969,
        12,
        31,
        23,
        59,
        59,
        9999999,
    ),
    (
        "posix_epoch",
        "POSIX epoch (1970-01-01 00:00:00.0000000 UTC)",
        1970,
        1,
        1,
        0,
        0,
        0,
        0,
    ),
    (
        "leap_day_2000",
        "Leap day in year 2000 (2000-02-29 12:34:56.7890123 UTC)",
        2000,
        2,
        29,
        12,
        34,
        56,
        7890123,
    ),
    (
        "dfdatetime_sample",
        "Sample UUID v1 timestamp from dfdatetime tests",
        2012,
        5,
        16,
        1,
        11,
        1,
        6544084,
    ),
    (
        "typical_timestamp",
        "Typical timestamp with 100ns precision",
        2013,
        8,
        1,
        15,
        25,
        28,
        5468750,
    ),
    (
        "leap_day_2024",
        "Leap day in 2024 with 100ns precision",
        2024,
        2,
        29,
        23,
        59,
        59,
        9999999,
    ),
    (
        "y2038_boundary",
        "Signed 32-bit POSIX max (2038-01-19 03:14:07 UTC)",
        2038,
        1,
        19,
        3,
        14,
        7,
        0,
    ),
    (
        "non_leap_year_2100",
        "Day after Feb 28 in non-leap century year 2100",
        2100,
        3,
        1,
        0,
        0,
        0,
        0,
    ),
    (
        "year_3400_rfc4122",
        "Year 3400 milestone cited in RFC 4122",
        3400,
        1,
        1,
        0,
        0,
        0,
        0,
    ),
    (
        "one_tick_before_max",
        "One 100ns tick before 60-bit maximum (0x0ffffffffffffffe)",
        5236,
        3,
        31,
        21,
        21,
        0,
        6846974,
    ),
    (
        "max_60bit_timestamp",
        "Maximum 60-bit UUID v1 timestamp (0x0fffffffffffffff)",
        5236,
        3,
        31,
        21,
        21,
        0,
        6846975,
    ),
]


def build_uuid_v1(timestamp_100ns):
    """Constructs a RFC 4122 version 1 uuid.UUID from a 60-bit timestamp."""
    time_low = timestamp_100ns & 0xFFFFFFFF
    time_mid = (timestamp_100ns >> 32) & 0xFFFF
    time_hi_version = ((timestamp_100ns >> 48) & 0x0FFF) | (1 << 12)
    return uuid.UUID(
        fields=(
            time_low,
            time_mid,
            time_hi_version,
            FIXED_CLOCK_SEQ_HI_VARIANT,
            FIXED_CLOCK_SEQ_LOW,
            FIXED_NODE,
        )
    )


def main():
    vectors = []
    for (
        tc_identifier,
        description,
        year,
        month,
        day,
        hour,
        minute,
        second,
        ticks_100ns,
    ) in TEST_CASES:
        dt = datetime.datetime(
            year, month, day, hour, minute, second, tzinfo=datetime.timezone.utc
        )
        delta = dt - UUID_EPOCH
        total_seconds = (delta.days * 86400) + delta.seconds
        ts = (total_seconds * HUNDRED_NS_PER_SECOND) + ticks_100ns
        assert 0 <= ts <= MAX_UUID_TIME, f"Out of range for {tc_identifier}: {ts}"

        uuid_obj = build_uuid_v1(ts)
        # Round-trip through uuid.UUID(str(...)) and uuid.UUID.time
        rt_uuid = uuid.UUID(str(uuid_obj))
        rt_ticks = rt_uuid.time
        rt_secs, rt_sub = divmod(rt_ticks, HUNDRED_NS_PER_SECOND)
        rt_dt = UUID_EPOCH + datetime.timedelta(seconds=rt_secs)

        vectors.append(
            {
                "identifier": tc_identifier,
                "description": description,
                "input": {
                    "year": year,
                    "month": month,
                    "day": day,
                    "hour": hour,
                    "minute": minute,
                    "second": second,
                    "hundred_nanoseconds": ticks_100ns,
                    "iso8601": (
                        f"{year:04d}-{month:02d}-{day:02d}"
                        f"T{hour:02d}:{minute:02d}:{second:02d}.{ticks_100ns:07d}+00:00"
                    ),
                },
                "encoded": {
                    "timestamp": rt_uuid.time,
                    "timestamp_hex": f"0x{rt_uuid.time:015x}",
                    "uuid": str(uuid_obj),
                    "bytes_hex": uuid_obj.bytes.hex(),
                    "version": uuid_obj.version,
                },
                "roundtrip": {
                    "timestamp": rt_ticks,
                    "iso8601": (
                        f"{rt_dt.year:04d}-{rt_dt.month:02d}-{rt_dt.day:02d}"
                        f"T{rt_dt.hour:02d}:{rt_dt.minute:02d}:{rt_dt.second:02d}"
                        f".{rt_sub:07d}+00:00"
                    ),
                },
            }
        )

    specimen = {
        "schema_version": 1,
        "format": "uuid_time",
        "dfdatetime_class": "UUIDTime",
        "precision": "100ns",
        "epoch": "1582-10-15T00:00:00Z",
        "generator": {
            "name": "uuid_time_generator",
            "language": "python",
            "reference_implementation": "Python standard library uuid.UUID (RFC 4122 / RFC 9562 version 1)",
            "reference_version": f"Python {platform.python_version()}",
            "platform": f"{platform.system()}/{platform.machine()}",
        },
        "vectors": vectors,
    }

    output = json.dumps(specimen, indent=2) + "\n"
    if len(sys.argv) > 1:
        parent = os.path.dirname(os.path.abspath(sys.argv[1]))
        if parent:
            os.makedirs(parent, exist_ok=True)
        with open(sys.argv[1], "w", encoding="utf-8") as fh:
            fh.write(output)
    else:
        sys.stdout.write(output)


if __name__ == "__main__":
    main()
