#!/usr/bin/env python3
"""ISO 8601 date and time string test vector generator.

Uses Python's standard library datetime.isoformat() / date.isoformat() and
datetime.fromisoformat() reference implementations to generate test vectors
for dfdatetime TimeElements.CopyFromStringISO8601 (and sub-second subclasses).
"""

import datetime
import json
import os
import platform
import sys

TEST_CASES = [
    {
        "identifier": "date_only",
        "description": "ISO 8601 calendar date without time of day",
        "kind": "date",
        "year": 2010,
        "month": 8,
        "day": 12,
    },
    {
        "identifier": "utc_seconds",
        "description": "ISO 8601 UTC timestamp with second precision",
        "kind": "datetime",
        "year": 2010,
        "month": 8,
        "day": 12,
        "hour": 21,
        "minute": 6,
        "second": 31,
        "microsecond": 0,
        "offset_minutes": 0,
        "use_z": False,
    },
    {
        "identifier": "utc_z_suffix",
        "description": "ISO 8601 UTC timestamp with Z designator",
        "kind": "datetime",
        "year": 2024,
        "month": 2,
        "day": 29,
        "hour": 23,
        "minute": 59,
        "second": 59,
        "microsecond": 0,
        "offset_minutes": 0,
        "use_z": True,
    },
    {
        "identifier": "naive_local_seconds",
        "description": "ISO 8601 naive timestamp without time zone offset",
        "kind": "datetime",
        "year": 2010,
        "month": 8,
        "day": 12,
        "hour": 21,
        "minute": 6,
        "second": 31,
        "microsecond": 0,
        "offset_minutes": None,
        "use_z": False,
    },
    {
        "identifier": "utc_milliseconds",
        "description": "ISO 8601 UTC timestamp with millisecond precision",
        "kind": "datetime",
        "year": 2010,
        "month": 8,
        "day": 12,
        "hour": 21,
        "minute": 6,
        "second": 31,
        "microsecond": 546000,
        "offset_minutes": 0,
        "timespec": "milliseconds",
        "use_z": False,
    },
    {
        "identifier": "utc_microseconds",
        "description": "ISO 8601 UTC timestamp with microsecond precision",
        "kind": "datetime",
        "year": 2010,
        "month": 8,
        "day": 12,
        "hour": 21,
        "minute": 6,
        "second": 31,
        "microsecond": 546875,
        "offset_minutes": 0,
        "timespec": "microseconds",
        "use_z": False,
    },
    {
        "identifier": "positive_offset_microseconds",
        "description": "ISO 8601 timestamp with +05:45 offset (Nepal) and microseconds",
        "kind": "datetime",
        "year": 2024,
        "month": 3,
        "day": 1,
        "hour": 4,
        "minute": 46,
        "second": 23,
        "microsecond": 123456,
        "offset_minutes": 345,
        "timespec": "microseconds",
        "use_z": False,
    },
    {
        "identifier": "negative_offset_half_hour",
        "description": "ISO 8601 timestamp with -03:30 offset (Newfoundland)",
        "kind": "datetime",
        "year": 2023,
        "month": 11,
        "day": 5,
        "hour": 1,
        "minute": 30,
        "second": 0,
        "microsecond": 0,
        "offset_minutes": -210,
        "use_z": False,
    },
    {
        "identifier": "max_positive_offset",
        "description": "ISO 8601 timestamp with +14:00 offset (Line Islands, year-boundary crossing)",
        "kind": "datetime",
        "year": 2025,
        "month": 1,
        "day": 1,
        "hour": 0,
        "minute": 0,
        "second": 0,
        "microsecond": 0,
        "offset_minutes": 840,
        "use_z": False,
    },
    {
        "identifier": "max_negative_offset",
        "description": "ISO 8601 timestamp with -12:00 offset (year-boundary crossing)",
        "kind": "datetime",
        "year": 2024,
        "month": 12,
        "day": 31,
        "hour": 23,
        "minute": 59,
        "second": 59,
        "microsecond": 0,
        "offset_minutes": -720,
        "use_z": False,
    },
    {
        "identifier": "sub_hour_negative_offset",
        "description": "ISO 8601 timestamp with -00:45 offset (negative sign when offset hours == 0)",
        "kind": "datetime",
        "year": 2020,
        "month": 6,
        "day": 15,
        "hour": 12,
        "minute": 0,
        "second": 0,
        "microsecond": 0,
        "offset_minutes": -45,
        "use_z": False,
    },
    {
        "identifier": "sub_hour_positive_offset",
        "description": "ISO 8601 timestamp with +00:30 offset",
        "kind": "datetime",
        "year": 2020,
        "month": 6,
        "day": 15,
        "hour": 12,
        "minute": 0,
        "second": 0,
        "microsecond": 0,
        "offset_minutes": 30,
        "use_z": False,
    },
    {
        "identifier": "leap_day_2000_leading_zero_fraction",
        "description": "Leap day in year 2000 with 1 microsecond (.000001 leading zeros)",
        "kind": "datetime",
        "year": 2000,
        "month": 2,
        "day": 29,
        "hour": 12,
        "minute": 34,
        "second": 56,
        "microsecond": 1,
        "offset_minutes": 0,
        "timespec": "microseconds",
        "use_z": False,
    },
    {
        "identifier": "pre_posix_local_post_posix_utc",
        "description": "1969-12-31T23:30:00-01:00 (local pre-1970, UTC post-1970)",
        "kind": "datetime",
        "year": 1969,
        "month": 12,
        "day": 31,
        "hour": 23,
        "minute": 30,
        "second": 0,
        "microsecond": 0,
        "offset_minutes": -60,
        "use_z": False,
    },
    {
        "identifier": "post_posix_local_pre_posix_utc",
        "description": "1970-01-01T00:30:00+01:00 (local 1970, UTC pre-1970)",
        "kind": "datetime",
        "year": 1970,
        "month": 1,
        "day": 1,
        "hour": 0,
        "minute": 30,
        "second": 0,
        "microsecond": 0,
        "offset_minutes": 60,
        "use_z": False,
    },
    {
        "identifier": "non_leap_year_1900_feb28",
        "description": "End of Feb 28 in non-leap century year 1900",
        "kind": "datetime",
        "year": 1900,
        "month": 2,
        "day": 28,
        "hour": 23,
        "minute": 59,
        "second": 59,
        "microsecond": 0,
        "offset_minutes": 0,
        "use_z": False,
    },
    {
        "identifier": "non_leap_year_2100_mar01",
        "description": "Day after Feb 28 in non-leap century year 2100",
        "kind": "datetime",
        "year": 2100,
        "month": 3,
        "day": 1,
        "hour": 0,
        "minute": 0,
        "second": 0,
        "microsecond": 0,
        "offset_minutes": 0,
        "use_z": False,
    },
    {
        "identifier": "hours_minutes_only",
        "description": "ISO 8601 timestamp with minute precision (no seconds)",
        "kind": "datetime",
        "year": 2020,
        "month": 6,
        "day": 15,
        "hour": 14,
        "minute": 30,
        "second": 0,
        "microsecond": 0,
        "offset_minutes": 120,
        "timespec": "minutes",
        "use_z": False,
    },
    {
        "identifier": "hours_only",
        "description": "ISO 8601 timestamp with hour precision (no minutes or seconds)",
        "kind": "datetime",
        "year": 2020,
        "month": 6,
        "day": 15,
        "hour": 14,
        "minute": 0,
        "second": 0,
        "microsecond": 0,
        "offset_minutes": -300,
        "timespec": "hours",
        "use_z": False,
    },
    {
        "identifier": "posix_epoch_utc",
        "description": "POSIX epoch in ISO 8601 UTC format",
        "kind": "datetime",
        "year": 1970,
        "month": 1,
        "day": 1,
        "hour": 0,
        "minute": 0,
        "second": 0,
        "microsecond": 0,
        "offset_minutes": 0,
        "use_z": True,
    },
    {
        "identifier": "min_4digit_year",
        "description": "Year 0001-01-01 00:00:00 UTC in ISO 8601",
        "kind": "datetime",
        "year": 1,
        "month": 1,
        "day": 1,
        "hour": 0,
        "minute": 0,
        "second": 0,
        "microsecond": 0,
        "offset_minutes": 0,
        "use_z": False,
    },
    {
        "identifier": "max_4digit_year",
        "description": "Year 9999-12-31 23:59:59.999999 UTC in ISO 8601",
        "kind": "datetime",
        "year": 9999,
        "month": 12,
        "day": 31,
        "hour": 23,
        "minute": 59,
        "second": 59,
        "microsecond": 999999,
        "offset_minutes": 0,
        "timespec": "microseconds",
        "use_z": False,
    },
]


def main():
    vectors = []
    for tc in TEST_CASES:
        if tc["kind"] == "date":
            d = datetime.date(tc["year"], tc["month"], tc["day"])
            formatted = d.isoformat()
            rt = datetime.date.fromisoformat(formatted)
            vectors.append(
                {
                    "identifier": tc["identifier"],
                    "description": tc["description"],
                    "input": {
                        "year": tc["year"],
                        "month": tc["month"],
                        "day": tc["day"],
                    },
                    "encoded": {
                        "string": formatted,
                    },
                    "roundtrip": {
                        "year": rt.year,
                        "month": rt.month,
                        "day": rt.day,
                        "iso8601": rt.isoformat(),
                    },
                }
            )
            continue

        offset_minutes = tc["offset_minutes"]
        tz = None
        if offset_minutes is not None:
            tz = datetime.timezone(datetime.timedelta(minutes=offset_minutes))

        dt = datetime.datetime(
            tc["year"],
            tc["month"],
            tc["day"],
            tc["hour"],
            tc["minute"],
            tc["second"],
            tc["microsecond"],
            tzinfo=tz,
        )
        timespec = tc.get("timespec", "auto")
        formatted = dt.isoformat(timespec=timespec)
        if tc.get("use_z") and formatted.endswith("+00:00"):
            formatted = formatted[:-6] + "Z"

        rt = datetime.datetime.fromisoformat(formatted)
        rt_offset_minutes = None
        if rt.utcoffset() is not None:
            rt_offset_minutes = int(rt.utcoffset().total_seconds() // 60)

        vectors.append(
            {
                "identifier": tc["identifier"],
                "description": tc["description"],
                "input": {
                    "year": tc["year"],
                    "month": tc["month"],
                    "day": tc["day"],
                    "hour": tc["hour"],
                    "minute": tc["minute"],
                    "second": tc["second"],
                    "microsecond": tc["microsecond"],
                    "time_zone_offset_minutes": offset_minutes,
                },
                "encoded": {
                    "string": formatted,
                },
                "roundtrip": {
                    "year": rt.year,
                    "month": rt.month,
                    "day": rt.day,
                    "hour": rt.hour,
                    "minute": rt.minute,
                    "second": rt.second,
                    "microsecond": rt.microsecond,
                    "time_zone_offset_minutes": rt_offset_minutes,
                    "iso8601": rt.isoformat(),
                },
            }
        )

    specimen = {
        "schema_version": 1,
        "format": "iso8601",
        "dfdatetime_classes": [
            "TimeElements",
            "TimeElementsInMilliseconds",
            "TimeElementsInMicroseconds",
            "TimeElementsInNanoseconds",
        ],
        "parser_method": "CopyFromStringISO8601",
        "generator": {
            "name": "iso8601_generator",
            "language": "python",
            "reference_implementation": "Python standard library datetime.isoformat / datetime.fromisoformat",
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
