// Golang time.Time binary marshaling test vector generator.
//
// Uses the Go standard library time.Time.MarshalBinary and UnmarshalBinary
// reference implementations to generate version 1 (15-byte) and version 2
// (16-byte, sub-minute time zone offset) test vectors.
package main

import (
	"encoding/hex"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"time"
)

type GeneratorInfo struct {
	Name                    string `json:"name"`
	Language                string `json:"language"`
	ReferenceImplementation string `json:"reference_implementation"`
	ReferenceVersion        string `json:"reference_version"`
	Platform                string `json:"platform"`
}

type InputData struct {
	Year                  int    `json:"year"`
	Month                 int    `json:"month"`
	Day                   int    `json:"day"`
	Hour                  int    `json:"hour"`
	Minute                int    `json:"minute"`
	Second                int    `json:"second"`
	Nanosecond            int    `json:"nanosecond"`
	TimeZoneOffsetSeconds int    `json:"time_zone_offset_seconds"`
	Location              string `json:"location"`
	ISO8601               string `json:"iso8601"`
}

type EncodedData struct {
	Hex       string `json:"hex"`
	ByteCount int    `json:"byte_count"`
	Version   int    `json:"version"`
}

type RoundtripData struct {
	ISO8601               string `json:"iso8601"`
	UTCISO8601            string `json:"utc_iso8601"`
	UnixSeconds           int64  `json:"unix_seconds"`
	Nanosecond            int    `json:"nanosecond"`
	TimeZoneOffsetSeconds int    `json:"time_zone_offset_seconds"`
}

type Vector struct {
	ID          string        `json:"identifier"`
	Description string        `json:"description"`
	Input       InputData     `json:"input"`
	Encoded     EncodedData   `json:"encoded"`
	Roundtrip   RoundtripData `json:"roundtrip"`
}

type SpecimenFile struct {
	SchemaVersion   int           `json:"schema_version"`
	Format          string        `json:"format"`
	DfDateTimeClass string        `json:"dfdatetime_class"`
	Precision       string        `json:"precision"`
	Epoch           string        `json:"epoch"`
	Generator       GeneratorInfo `json:"generator"`
	Vectors         []Vector      `json:"vectors"`
}

type testCase struct {
	identifier  string
	description string
	year        int
	month       time.Month
	day         int
	hour        int
	minute      int
	second      int
	nsec        int
	loc         *time.Location
	locLabel    string
}

func main() {
	cases := []testCase{
		{
			identifier:  "golang_epoch_utc",
			description: "Go time.Time zero value / epoch (0001-01-01 00:00:00 UTC)",
			year:        1, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0, nsec: 0,
			loc: time.UTC, locLabel: "UTC",
		},
		{
			identifier:  "utc_before_year_1_local_year_1",
			description: "Local time is 0001-01-01 00:00:00 +01:00 (stored UTC seconds is -3600)",
			year:        1, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0, nsec: 0,
			loc: time.FixedZone("", 3600), locLabel: "FixedZone(+01:00)",
		},
		{
			identifier:  "posix_epoch_utc",
			description: "POSIX epoch (1970-01-01 00:00:00 UTC) serialized with version 1",
			year:        1970, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0, nsec: 0,
			loc: time.UTC, locLabel: "UTC",
		},
		{
			identifier:  "post_posix_one_nanosecond",
			description: "One nanosecond after POSIX epoch (1970-01-01 00:00:00.000000001 UTC)",
			year:        1970, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0, nsec: 1,
			loc: time.UTC, locLabel: "UTC",
		},
		{
			identifier:  "posix_epoch_negative_offset",
			description: "POSIX epoch expressed in UTC-08:00 (local date is 1969-12-31)",
			year:        1969, month: time.December, day: 31,
			hour: 16, minute: 0, second: 0, nsec: 0,
			loc: time.FixedZone("", -8*3600), locLabel: "FixedZone(-08:00)",
		},
		{
			identifier:  "local_1969_utc_1970",
			description: "Local time is 1969-12-31 23:30:00 -01:00, UTC instant is 1970-01-01 00:30:00Z",
			year:        1969, month: time.December, day: 31,
			hour: 23, minute: 30, second: 0, nsec: 0,
			loc: time.FixedZone("", -3600), locLabel: "FixedZone(-01:00)",
		},
		{
			identifier:  "local_1970_utc_1969",
			description: "Local time is 1970-01-01 00:30:00 +01:00, UTC instant is 1969-12-31 23:30:00Z",
			year:        1970, month: time.January, day: 1,
			hour: 0, minute: 30, second: 0, nsec: 0,
			loc: time.FixedZone("", 3600), locLabel: "FixedZone(+01:00)",
		},
		{
			identifier:  "pre_posix_epoch_utc",
			description: "One second before POSIX epoch (1969-12-31 23:59:59 UTC)",
			year:        1969, month: time.December, day: 31,
			hour: 23, minute: 59, second: 59, nsec: 0,
			loc: time.UTC, locLabel: "UTC",
		},
		{
			identifier:  "y2k_utc_microseconds",
			description: "2000-01-01 12:23:45.567890000 UTC",
			year:        2000, month: time.January, day: 1,
			hour: 12, minute: 23, second: 45, nsec: 567890000,
			loc: time.UTC, locLabel: "UTC",
		},
		{
			identifier:  "y2k_positive_offset",
			description: "2000-01-01 12:23:45.567890000 +01:00",
			year:        2000, month: time.January, day: 1,
			hour: 12, minute: 23, second: 45, nsec: 567890000,
			loc: time.FixedZone("", 3600), locLabel: "FixedZone(+01:00)",
		},
		{
			identifier:  "leap_day_2000_utc",
			description: "Leap day in century year divisible by 400 (2000-02-29)",
			year:        2000, month: time.February, day: 29,
			hour: 12, minute: 34, second: 56, nsec: 789012345,
			loc: time.UTC, locLabel: "UTC",
		},
		{
			identifier:  "leap_day_2024_nepal_offset",
			description: "2024-02-29 UTC with +05:45 offset (crosses into March 1 locally)",
			year:        2024, month: time.March, day: 1,
			hour: 4, minute: 46, second: 23, nsec: 123456789,
			loc: time.FixedZone("", 5*3600+45*60), locLabel: "FixedZone(+05:45)",
		},
		{
			identifier:  "max_positive_offset_year_rollover",
			description: "Year-boundary crossing with +14:00 offset (2025 locally, 2024 UTC)",
			year:        2025, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0, nsec: 0,
			loc: time.FixedZone("", 14*3600), locLabel: "FixedZone(+14:00)",
		},
		{
			identifier:  "max_negative_offset_year_rollover",
			description: "Year-boundary crossing with -12:00 offset (2024 locally, 2025 UTC)",
			year:        2024, month: time.December, day: 31,
			hour: 23, minute: 59, second: 59, nsec: 999999999,
			loc: time.FixedZone("", -12*3600), locLabel: "FixedZone(-12:00)",
		},
		{
			identifier:  "nanosecond_leading_zeros",
			description: "Timestamp with small nanosecond fraction (0.000056789s)",
			year:        2000, month: time.January, day: 1,
			hour: 12, minute: 23, second: 45, nsec: 56789,
			loc: time.UTC, locLabel: "UTC",
		},
		{
			identifier:  "fixed_zone_zero_offset",
			description: "FixedZone with +00:00 offset (distinct from time.UTC -1 sentinel)",
			year:        2021, month: time.November, day: 14,
			hour: 10, minute: 2, second: 29, nsec: 711098348,
			loc: time.FixedZone("", 0), locLabel: "FixedZone(+00:00)",
		},
		{
			identifier:  "v2_positive_subminute_offset",
			description: "Version 2 binary format with positive sub-minute timezone offset (+01:00:30)",
			year:        2021, month: time.November, day: 14,
			hour: 11, minute: 2, second: 59, nsec: 0,
			loc: time.FixedZone("LMT", 3630), locLabel: "FixedZone(+01:00:30)",
		},
		{
			identifier:  "v2_negative_subminute_offset",
			description: "Version 2 binary format with negative sub-minute timezone offset (-00:30:45)",
			year:        2024, month: time.June, day: 15,
			hour: 8, minute: 15, second: 0, nsec: 987654321,
			loc: time.FixedZone("LMT", -(30*60 + 45)), locLabel: "FixedZone(-00:30:45)",
		},
		{
			identifier:  "v2_max_positive_subminute_seconds",
			description: "Version 2 binary format with +00:00:59 offset (max positive offset_seconds)",
			year:        2024, month: time.June, day: 15,
			hour: 12, minute: 0, second: 59, nsec: 0,
			loc: time.FixedZone("LMT", 59), locLabel: "FixedZone(+00:00:59)",
		},
		{
			identifier:  "v2_max_negative_subminute_seconds",
			description: "Version 2 binary format with -00:00:59 offset (max negative offset_seconds)",
			year:        2024, month: time.June, day: 15,
			hour: 11, minute: 59, second: 1, nsec: 0,
			loc: time.FixedZone("LMT", -59), locLabel: "FixedZone(-00:00:59)",
		},
		{
			identifier:  "y2038_boundary_utc",
			description: "Signed 32-bit POSIX max (2038-01-19 03:14:07 UTC)",
			year:        2038, month: time.January, day: 19,
			hour: 3, minute: 14, second: 7, nsec: 0,
			loc: time.UTC, locLabel: "UTC",
		},
		{
			identifier:  "y2038_overflow_utc",
			description: "One second past signed 32-bit POSIX max (2038-01-19 03:14:08 UTC)",
			year:        2038, month: time.January, day: 19,
			hour: 3, minute: 14, second: 8, nsec: 0,
			loc: time.UTC, locLabel: "UTC",
		},
		{
			identifier:  "max_4digit_year_utc",
			description: "End of year 9999 with maximum nanoseconds (9999-12-31 23:59:59.999999999 UTC)",
			year:        9999, month: time.December, day: 31,
			hour: 23, minute: 59, second: 59, nsec: 999999999,
			loc: time.UTC, locLabel: "UTC",
		},
		{
			identifier:  "year_10000_utc",
			description: "First 5-digit year (10000-01-01 00:00:00 UTC)",
			year:        10000, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0, nsec: 0,
			loc: time.UTC, locLabel: "UTC",
		},
	}

	vectors := make([]Vector, 0, len(cases))
	for _, tc := range cases {
		t := time.Date(tc.year, tc.month, tc.day, tc.hour, tc.minute, tc.second, tc.nsec, tc.loc)
		bin, err := t.MarshalBinary()
		if err != nil {
			fmt.Fprintf(os.Stderr, "MarshalBinary failed for %s: %v\n", tc.identifier, err)
			os.Exit(1)
		}

		var rt time.Time
		if err := rt.UnmarshalBinary(bin); err != nil {
			fmt.Fprintf(os.Stderr, "UnmarshalBinary failed for %s: %v\n", tc.identifier, err)
			os.Exit(1)
		}

		_, inOffset := t.Zone()
		_, rtOffset := rt.Zone()

		vectors = append(vectors, Vector{
			ID:          tc.identifier,
			Description: tc.description,
			Input: InputData{
				Year:                  tc.year,
				Month:                 int(tc.month),
				Day:                   tc.day,
				Hour:                  tc.hour,
				Minute:                tc.minute,
				Second:                tc.second,
				Nanosecond:            tc.nsec,
				TimeZoneOffsetSeconds: inOffset,
				Location:              tc.locLabel,
				ISO8601:               t.Format(time.RFC3339Nano),
			},
			Encoded: EncodedData{
				Hex:       hex.EncodeToString(bin),
				ByteCount: len(bin),
				Version:   int(bin[0]),
			},
			Roundtrip: RoundtripData{
				ISO8601:               rt.Format(time.RFC3339Nano),
				UTCISO8601:            rt.UTC().Format(time.RFC3339Nano),
				UnixSeconds:           rt.Unix(),
				Nanosecond:            rt.Nanosecond(),
				TimeZoneOffsetSeconds: rtOffset,
			},
		})
	}

	specimen := SpecimenFile{
		SchemaVersion:   1,
		Format:          "golang_time",
		DfDateTimeClass: "GolangTime",
		Precision:       "1ns",
		Epoch:           "0001-01-01T00:00:00Z",
		Generator: GeneratorInfo{
			Name:                    "golang_time_generator",
			Language:                "go",
			ReferenceImplementation: "Go standard library time.Time.MarshalBinary / UnmarshalBinary",
			ReferenceVersion:        runtime.Version(),
			Platform:                fmt.Sprintf("%s/%s", runtime.GOOS, runtime.GOARCH),
		},
		Vectors: vectors,
	}

	data, err := json.MarshalIndent(specimen, "", "  ")
	if err != nil {
		fmt.Fprintf(os.Stderr, "json.MarshalIndent failed: %v\n", err)
		os.Exit(1)
	}
	data = append(data, '\n')

	if len(os.Args) > 1 {
		if dir := filepath.Dir(os.Args[1]); dir != "" && dir != "." {
			if err := os.MkdirAll(dir, 0755); err != nil {
				fmt.Fprintf(os.Stderr, "MkdirAll failed: %v\n", err)
				os.Exit(1)
			}
		}
		if err := os.WriteFile(os.Args[1], data, 0644); err != nil {
			fmt.Fprintf(os.Stderr, "WriteFile failed: %v\n", err)
			os.Exit(1)
		}
	} else {
		os.Stdout.Write(data)
	}
}
