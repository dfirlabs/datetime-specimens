// RFC 1123 date and time string test vector generator.
//
// Uses the Go standard library time.RFC1123 and time.RFC1123Z layouts with
// time.Time.Format and time.Parse.
package main

import (
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"time"
)

const rfc1123SingleDigitDay = "Mon, 2 Jan 2006 15:04:05 MST"
const rfc1123NoWeekday = "02 Jan 2006 15:04:05 -0700"
const rfc1123NoSeconds = "Mon, 02 Jan 2006 15:04 MST"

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
	TimeZoneOffsetMinutes int    `json:"time_zone_offset_minutes"`
	LayoutName            string `json:"layout_name"`
}

type EncodedData struct {
	String string `json:"string"`
}

type RoundtripData struct {
	Parsed                bool   `json:"parsed"`
	ParseError            string `json:"parse_error,omitempty"`
	Year                  int    `json:"year"`
	Month                 int    `json:"month"`
	Day                   int    `json:"day"`
	Hour                  int    `json:"hour"`
	Minute                int    `json:"minute"`
	Second                int    `json:"second"`
	TimeZoneOffsetMinutes int    `json:"time_zone_offset_minutes"`
	ISO8601               string `json:"iso8601"`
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
	ParserMethod    string        `json:"parser_method"`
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
	loc         *time.Location
	layout      string
	layoutName  string
}

func main() {
	gmt := time.FixedZone("GMT", 0)
	ut := time.FixedZone("UT", 0)
	milZ := time.FixedZone("Z", 0)
	est := time.FixedZone("EST", -5*3600)
	plus0100 := time.FixedZone("", 1*3600)
	minus0045 := time.FixedZone("", -45*60)
	minus0800 := time.FixedZone("", -8*3600)
	minus1200 := time.FixedZone("", -12*3600)
	plus0545 := time.FixedZone("", 5*3600+45*60)
	plus1400 := time.FixedZone("", 14*3600)

	cases := []testCase{
		{
			identifier:  "rfc1123_non_leap_1900",
			description: "Day after Feb 28 in non-leap century year 1900",
			year:        1900, month: time.March, day: 1,
			hour: 0, minute: 0, second: 0,
			loc: gmt, layout: time.RFC1123, layoutName: "time.RFC1123",
		},
		{
			identifier:  "rfc1123_pre_posix_epoch",
			description: "One second before POSIX epoch in GMT",
			year:        1969, month: time.December, day: 31,
			hour: 23, minute: 59, second: 59,
			loc: gmt, layout: time.RFC1123, layoutName: "time.RFC1123",
		},
		{
			identifier:  "rfc1123_posix_epoch_gmt",
			description: "POSIX epoch formatted as RFC 1123 GMT",
			year:        1970, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0,
			loc: gmt, layout: time.RFC1123, layoutName: "time.RFC1123",
		},
		{
			identifier:  "rfc1123_ut_zone",
			description: "RFC 1123 timestamp with UT zone",
			year:        1970, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0,
			loc: ut, layout: time.RFC1123, layoutName: "time.RFC1123",
		},
		{
			identifier:  "rfc1123_military_z",
			description: "RFC 1123 timestamp with single-letter Z zone",
			year:        2023, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0,
			loc: milZ, layout: time.RFC1123, layoutName: "time.RFC1123",
		},
		{
			identifier:  "rfc1123_leap_day_2000",
			description: "Leap day in year 2000 in GMT",
			year:        2000, month: time.February, day: 29,
			hour: 12, minute: 34, second: 56,
			loc: gmt, layout: time.RFC1123, layoutName: "time.RFC1123",
		},
		{
			identifier:  "rfc1123_gmt",
			description: "Standard HTTP/RFC 1123 timestamp in GMT",
			year:        2010, month: time.August, day: 12,
			hour: 21, minute: 6, second: 31,
			loc: gmt, layout: time.RFC1123, layoutName: "time.RFC1123",
		},
		{
			identifier:  "rfc1123_named_est",
			description: "RFC 1123 timestamp with EST named zone",
			year:        2016, month: time.January, day: 15,
			hour: 10, minute: 20, second: 30,
			loc: est, layout: time.RFC1123, layoutName: "time.RFC1123",
		},
		{
			identifier:  "rfc1123z_positive_offset",
			description: "Go time.RFC1123Z with +0100 numeric offset",
			year:        2020, month: time.June, day: 15,
			hour: 14, minute: 30, second: 0,
			loc: plus0100, layout: time.RFC1123Z, layoutName: "time.RFC1123Z",
		},
		{
			identifier:  "rfc1123z_sub_hour_negative_offset",
			description: "Go time.RFC1123Z with -0045 offset (negative sign when hours == 0)",
			year:        2020, month: time.June, day: 15,
			hour: 12, minute: 0, second: 0,
			loc: minus0045, layout: time.RFC1123Z, layoutName: "time.RFC1123Z",
		},
		{
			identifier:  "rfc1123z_negative_offset",
			description: "Go time.RFC1123Z with -0800 numeric offset",
			year:        2024, month: time.February, day: 29,
			hour: 23, minute: 59, second: 59,
			loc: minus0800, layout: time.RFC1123Z, layoutName: "time.RFC1123Z",
		},
		{
			identifier:  "rfc1123z_non_hour_offset",
			description: "Go time.RFC1123Z with +0545 numeric offset",
			year:        2024, month: time.March, day: 1,
			hour: 4, minute: 46, second: 23,
			loc: plus0545, layout: time.RFC1123Z, layoutName: "time.RFC1123Z",
		},
		{
			identifier:  "rfc1123z_max_positive_offset",
			description: "Go time.RFC1123Z with +1400 numeric offset",
			year:        2025, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0,
			loc: plus1400, layout: time.RFC1123Z, layoutName: "time.RFC1123Z",
		},
		{
			identifier:  "rfc1123z_max_negative_offset",
			description: "Go time.RFC1123Z with -1200 numeric offset",
			year:        2024, month: time.December, day: 31,
			hour: 23, minute: 59, second: 59,
			loc: minus1200, layout: time.RFC1123Z, layoutName: "time.RFC1123Z",
		},
		{
			identifier:  "rfc1123_single_digit_day",
			description: "RFC 1123 with single-digit day of month",
			year:        2000, month: time.January, day: 5,
			hour: 8, minute: 9, second: 10,
			loc: gmt, layout: rfc1123SingleDigitDay, layoutName: "RFC1123 (single-digit day)",
		},
		{
			identifier:  "rfc1123_no_weekday",
			description: "RFC 1123 without optional weekday",
			year:        2015, month: time.December, day: 25,
			hour: 18, minute: 0, second: 0,
			loc: plus0100, layout: rfc1123NoWeekday, layoutName: "RFC1123 (no weekday)",
		},
		{
			identifier:  "rfc1123_no_seconds",
			description: "RFC 1123 without optional seconds",
			year:        2018, month: time.April, day: 1,
			hour: 12, minute: 34, second: 0,
			loc: gmt, layout: rfc1123NoSeconds, layoutName: "RFC1123 (no seconds)",
		},
		{
			identifier:  "rfc1123_non_leap_2100",
			description: "Day after Feb 28 in non-leap century year 2100",
			year:        2100, month: time.March, day: 1,
			hour: 0, minute: 0, second: 0,
			loc: gmt, layout: time.RFC1123, layoutName: "time.RFC1123",
		},
	}

	vectors := make([]Vector, 0, len(cases))
	for _, tc := range cases {
		t := time.Date(tc.year, tc.month, tc.day, tc.hour, tc.minute, tc.second, 0, tc.loc)
		formatted := t.Format(tc.layout)
		_, inOffSec := t.Zone()

		rt, err := time.ParseInLocation(tc.layout, formatted, tc.loc)
		var rtData RoundtripData
		if err != nil {
			// Go's time.Parse MST token requires 3+ letter zone names and cannot
			// parse 1-letter military zones or 2-letter "UT".
			rtData = RoundtripData{
				Parsed:                false,
				ParseError:            err.Error(),
				Year:                  t.Year(),
				Month:                 int(t.Month()),
				Day:                   t.Day(),
				Hour:                  t.Hour(),
				Minute:                t.Minute(),
				Second:                t.Second(),
				TimeZoneOffsetMinutes: inOffSec / 60,
				ISO8601:               t.Format(time.RFC3339),
			}
		} else {
			_, rtOffSec := rt.Zone()
			rtData = RoundtripData{
				Parsed:                true,
				Year:                  rt.Year(),
				Month:                 int(rt.Month()),
				Day:                   rt.Day(),
				Hour:                  rt.Hour(),
				Minute:                rt.Minute(),
				Second:                rt.Second(),
				TimeZoneOffsetMinutes: rtOffSec / 60,
				ISO8601:               rt.Format(time.RFC3339),
			}
		}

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
				TimeZoneOffsetMinutes: inOffSec / 60,
				LayoutName:            tc.layoutName,
			},
			Encoded: EncodedData{
				String: formatted,
			},
			Roundtrip: rtData,
		})
	}

	specimen := SpecimenFile{
		SchemaVersion:   1,
		Format:          "rfc1123",
		DfDateTimeClass: "TimeElements",
		ParserMethod:    "CopyFromStringRFC1123",
		Generator: GeneratorInfo{
			Name:                    "rfc1123_generator",
			Language:                "go",
			ReferenceImplementation: "Go standard library time.RFC1123 / time.RFC1123Z (Format / Parse)",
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
