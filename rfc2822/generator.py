#!/usr/bin/env python3
"""RFC 2822 date and time string test vector generator.

Uses Python's standard library email.utils.format_datetime() and
email.utils.parsedate_to_datetime() reference implementations.
"""

import datetime
import email.utils
import json
import os
import platform
import sys

TEST_CASES = [
    {
        "identifier": "utc_numeric_offset",
        "description": "RFC 2822 timestamp in UTC (+0000)",
        "year": 2010,
        "month": 8,
        "day": 12,
        "hour": 21,
        "minute": 6,
        "second": 31,
        "offset_minutes": 0,
        "usegmt": False,
    },
    {
        "identifier": "utc_gmt_label",
        "description": "RFC 2822 timestamp with GMT indicator (usegmt=True)",
        "year": 2010,
        "month": 8,
        "day": 12,
        "hour": 21,
        "minute": 6,
        "second": 31,
        "offset_minutes": 0,
        "usegmt": True,
    },
    {
        "identifier": "posix_epoch_utc",
        "description": "POSIX epoch in RFC 2822 format",
        "year": 1970,
        "month": 1,
        "day": 1,
        "hour": 0,
        "minute": 0,
        "second": 0,
        "offset_minutes": 0,
        "usegmt": False,
    },
    {
        "identifier": "pre_posix_epoch",
        "description": "Pre-1970 date in RFC 2822 format with -0500 offset",
        "year": 1969,
        "month": 7,
        "day": 20,
        "hour": 16,
        "minute": 17,
        "second": 40,
        "offset_minutes": -300,
        "usegmt": False,
    },
    {
        "identifier": "positive_offset",
        "description": "RFC 2822 timestamp with +0200 offset",
        "year": 2020,
        "month": 6,
        "day": 15,
        "hour": 14,
        "minute": 30,
        "second": 0,
        "offset_minutes": 120,
        "usegmt": False,
    },
    {
        "identifier": "negative_half_hour_offset",
        "description": "RFC 2822 timestamp with -0330 offset",
        "year": 2023,
        "month": 11,
        "day": 5,
        "hour": 1,
        "minute": 30,
        "second": 15,
        "offset_minutes": -210,
        "usegmt": False,
    },
    {
        "identifier": "leap_day_2024_nepal",
        "description": "RFC 2822 leap day with +0545 offset",
        "year": 2024,
        "month": 2,
        "day": 29,
        "hour": 23,
        "minute": 59,
        "second": 59,
        "offset_minutes": 345,
        "usegmt": False,
    },
    {
        "identifier": "single_digit_day",
        "description": "RFC 2822 date with day < 10",
        "year": 2000,
        "month": 1,
        "day": 5,
        "hour": 8,
        "minute": 9,
        "second": 10,
        "offset_minutes": -480,
        "usegmt": False,
    },
    {
        "identifier": "trailing_comment",
        "description": "RFC 2822 timestamp with trailing timezone comment",
        "year": 2021,
        "month": 11,
        "day": 14,
        "hour": 10,
        "minute": 2,
        "second": 29,
        "offset_minutes": -480,
        "usegmt": False,
        "comment": "PST",
    },
    {
        "identifier": "sub_hour_negative_offset",
        "description": "RFC 2822 timestamp with -0045 offset (negative sign when hours == 0)",
        "year": 2020,
        "month": 6,
        "day": 15,
        "hour": 12,
        "minute": 0,
        "second": 0,
        "offset_minutes": -45,
        "usegmt": False,
    },
    {
        "identifier": "sub_hour_positive_offset",
        "description": "RFC 2822 timestamp with +0030 offset",
        "year": 2020,
        "month": 6,
        "day": 15,
        "hour": 12,
        "minute": 0,
        "second": 0,
        "offset_minutes": 30,
        "usegmt": False,
    },
    {
        "identifier": "max_positive_offset",
        "description": "RFC 2822 timestamp with +1400 offset (year-boundary crossing)",
        "year": 2025,
        "month": 1,
        "day": 1,
        "hour": 0,
        "minute": 0,
        "second": 0,
        "offset_minutes": 840,
        "usegmt": False,
    },
    {
        "identifier": "max_negative_offset",
        "description": "RFC 2822 timestamp with -1200 offset (year-boundary crossing)",
        "year": 2024,
        "month": 12,
        "day": 31,
        "hour": 23,
        "minute": 59,
        "second": 59,
        "offset_minutes": -720,
        "usegmt": False,
    },
    {
        "identifier": "leap_day_2000",
        "description": "RFC 2822 leap day in century year 2000",
        "year": 2000,
        "month": 2,
        "day": 29,
        "hour": 12,
        "minute": 34,
        "second": 56,
        "offset_minutes": 0,
        "usegmt": False,
    },
    {
        "identifier": "non_leap_year_1900",
        "description": "Day after Feb 28 in non-leap century year 1900",
        "year": 1900,
        "month": 3,
        "day": 1,
        "hour": 0,
        "minute": 0,
        "second": 0,
        "offset_minutes": 0,
        "usegmt": False,
    },
    {
        "identifier": "non_leap_year_2100",
        "description": "Day after Feb 28 in non-leap century year 2100",
        "year": 2100,
        "month": 3,
        "day": 1,
        "hour": 0,
        "minute": 0,
        "second": 0,
        "offset_minutes": 0,
        "usegmt": False,
    },
    {
        "identifier": "max_4digit_year",
        "description": "End of year 9999 in RFC 2822 format",
        "year": 9999,
        "month": 12,
        "day": 31,
        "hour": 23,
        "minute": 59,
        "second": 59,
        "offset_minutes": 0,
        "usegmt": False,
    },
]

# Obsolete RFC 2822 section 4.3 syntax and folding whitespace cases verified
# through Python's email.utils.parsedate_to_datetime().
RAW_EDGE_CASES = [
    {
        "identifier": "obsolete_2digit_year_1950",
        "description": "RFC 2822 sec 4.3 obsolete 2-digit year 50 -> 1950 (lower 19xx pivot)",
        "raw": "Sun, 01 Jan 50 00:00:00 +0000",
        "spec_expected": {
            "year": 1950,
            "month": 1,
            "day": 1,
            "hour": 0,
            "minute": 0,
            "second": 0,
            "time_zone_offset_minutes": 0,
            "note": (
                "RFC 2822 section 4.3 maps 2-digit years 50-99 to 1950-1999; "
                "Python email.utils deviates by using a 1969-2068 pivot (returning 2050)."
            ),
        },
    },
    {
        "identifier": "obsolete_2digit_year_1969",
        "description": "RFC 2822 sec 4.3 obsolete 2-digit year 69 -> 1969 (Python email.utils 19xx pivot)",
        "raw": "Wed, 31 Dec 69 23:59:59 +0000",
    },
    {
        "identifier": "obsolete_2digit_year_1999",
        "description": "RFC 2822 sec 4.3 obsolete 2-digit year 99 -> 1999 (upper 19xx pivot)",
        "raw": "Fri, 31 Dec 99 23:59:59 +0000",
    },
    {
        "identifier": "obsolete_2digit_year_2000",
        "description": "RFC 2822 sec 4.3 obsolete 2-digit year 00 -> 2000 (lower 20xx pivot)",
        "raw": "Sat, 01 Jan 00 00:00:00 +0000",
    },
    {
        "identifier": "obsolete_2digit_year_2049",
        "description": "RFC 2822 sec 4.3 obsolete 2-digit year 49 -> 2049 (upper 20xx pivot)",
        "raw": "Fri, 31 Dec 49 23:59:59 +0000",
    },
    {
        "identifier": "obsolete_3digit_year_2000",
        "description": "RFC 2822 sec 4.3 obsolete 3-digit year 100 -> 2000 (+1900)",
        "raw": "Sat, 01 Jan 100 00:00:00 +0000",
        "spec_expected": {
            "year": 2000,
            "month": 1,
            "day": 1,
            "hour": 0,
            "minute": 0,
            "second": 0,
            "time_zone_offset_minutes": 0,
            "note": (
                "RFC 2822 section 4.3 adds 1900 to 3-digit years (100 -> 2000); "
                "Python email.utils deviates by treating 100 as literal year 0100."
            ),
        },
    },
    {
        "identifier": "folding_whitespace",
        "description": "RFC 2822 folding whitespace (multiple spaces and tabs between elements)",
        "raw": "Thu,  12\tAug   2010\t 21:06:31  +0000",
    },
    {
        "identifier": "no_weekday_no_seconds",
        "description": "RFC 2822 omitting optional weekday and seconds",
        "raw": "12 Aug 2010 21:06 +0200",
    },
]


def main():
    vectors = []
    for tc in TEST_CASES:
        tz = datetime.timezone(datetime.timedelta(minutes=tc["offset_minutes"]))
        dt = datetime.datetime(
            tc["year"],
            tc["month"],
            tc["day"],
            tc["hour"],
            tc["minute"],
            tc["second"],
            tzinfo=tz,
        )
        formatted = email.utils.format_datetime(dt, usegmt=tc["usegmt"])
        if "comment" in tc:
            formatted = f"{formatted} ({tc['comment']})"

        rt = email.utils.parsedate_to_datetime(formatted)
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
                    "time_zone_offset_minutes": tc["offset_minutes"],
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
                    "time_zone_offset_minutes": rt_offset_minutes,
                    "iso8601": rt.isoformat(),
                },
            }
        )

    for case in RAW_EDGE_CASES:
        raw_str = case["raw"]
        rt = email.utils.parsedate_to_datetime(raw_str)
        rt_offset_minutes = int(rt.utcoffset().total_seconds() // 60)
        entry = {
            "identifier": case["identifier"],
            "description": case["description"],
            "input": {
                "raw_string": raw_str,
            },
            "encoded": {
                "string": raw_str,
            },
            "roundtrip": {
                "year": rt.year,
                "month": rt.month,
                "day": rt.day,
                "hour": rt.hour,
                "minute": rt.minute,
                "second": rt.second,
                "time_zone_offset_minutes": rt_offset_minutes,
                "iso8601": rt.isoformat(),
            },
        }
        if "spec_expected" in case:
            entry["spec_expected"] = case["spec_expected"]
        vectors.append(entry)

    specimen = {
        "schema_version": 1,
        "format": "rfc2822",
        "dfdatetime_class": "TimeElements",
        "parser_method": "CopyFromStringRFC2822",
        "generator": {
            "name": "rfc2822_generator",
            "language": "python",
            "reference_implementation": "Python standard library email.utils.format_datetime / parsedate_to_datetime",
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
