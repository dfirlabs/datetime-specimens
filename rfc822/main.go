// RFC 822 date and time string test vector generator.
//
// Uses the Go standard library time.RFC822 and time.RFC822Z layouts (plus
// full RFC 822 weekday+seconds layout) with time.Time.Format and time.Parse.
package main

import (
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"time"
)

const rfc822FullGMT = "Mon, 02 Jan 06 15:04:05 MST"
const rfc822FullNumeric = "Mon, 02 Jan 06 15:04:05 -0700"
const rfc822SingleDigitDay = "Mon, 2 Jan 06 15:04:05 -0700"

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
	milA := time.FixedZone("A", -1*3600)
	milM := time.FixedZone("M", -12*3600)
	milN := time.FixedZone("N", 1*3600)
	milY := time.FixedZone("Y", 12*3600)
	est := time.FixedZone("EST", -5*3600)
	pdt := time.FixedZone("PDT", -7*3600)
	plus0200 := time.FixedZone("", 2*3600)
	minus0045 := time.FixedZone("", -45*60)
	minus0530 := time.FixedZone("", -(5*3600 + 30*60))

	// RFC 822 uses 2-digit years (1969-1999 agrees between Go time.Parse and dfdatetime).
	cases := []testCase{
		{
			identifier:  "rfc822_1969_pivot_boundary",
			description: "1969-12-31 23:59:59 GMT (lower 2-digit year pivot in Go time.Parse)",
			year:        1969, month: time.December, day: 31,
			hour: 23, minute: 59, second: 59,
			loc: gmt, layout: rfc822FullGMT, layoutName: "RFC822 (weekday+seconds+GMT)",
		},
		{
			identifier:  "go_rfc822_gmt_no_seconds",
			description: "Go time.RFC822 layout (no weekday, no seconds) in GMT",
			year:        1982, month: time.August, day: 13,
			hour: 15, minute: 30, second: 0,
			loc: gmt, layout: time.RFC822, layoutName: "time.RFC822",
		},
		{
			identifier:  "go_rfc822_ut_zone",
			description: "Go time.RFC822 layout with UT named time zone",
			year:        1980, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0,
			loc: ut, layout: time.RFC822, layoutName: "time.RFC822",
		},
		{
			identifier:  "go_rfc822_est_no_seconds",
			description: "Go time.RFC822 layout in EST named time zone",
			year:        1985, month: time.January, day: 20,
			hour: 9, minute: 15, second: 0,
			loc: est, layout: time.RFC822, layoutName: "time.RFC822",
		},
		{
			identifier:  "go_rfc822z_positive_offset",
			description: "Go time.RFC822Z layout with numeric +0200 offset",
			year:        1995, month: time.November, day: 18,
			hour: 22, minute: 45, second: 0,
			loc: plus0200, layout: time.RFC822Z, layoutName: "time.RFC822Z",
		},
		{
			identifier:  "rfc822_sub_hour_negative_offset",
			description: "RFC 822 with -0045 offset (negative sign when hours == 0)",
			year:        1992, month: time.June, day: 15,
			hour: 12, minute: 0, second: 0,
			loc: minus0045, layout: rfc822FullNumeric, layoutName: "RFC822 (weekday+seconds+numeric)",
		},
		{
			identifier:  "rfc822_full_weekday_gmt",
			description: "Full RFC 822 format with weekday, seconds, and GMT",
			year:        1982, month: time.August, day: 13,
			hour: 15, minute: 30, second: 45,
			loc: gmt, layout: rfc822FullGMT, layoutName: "RFC822 (weekday+seconds+GMT)",
		},
		{
			identifier:  "rfc822_military_z",
			description: "RFC 822 with single-letter military time zone Z (UTC)",
			year:        1988, month: time.May, day: 10,
			hour: 10, minute: 20, second: 30,
			loc: milZ, layout: rfc822FullGMT, layoutName: "RFC822 (military Z)",
		},
		{
			identifier:  "rfc822_military_a",
			description: "RFC 822 with single-letter military time zone A (-01:00)",
			year:        1988, month: time.May, day: 10,
			hour: 9, minute: 20, second: 30,
			loc: milA, layout: rfc822FullGMT, layoutName: "RFC822 (military A)",
		},
		{
			identifier:  "rfc822_military_m",
			description: "RFC 822 with single-letter military time zone M (-12:00)",
			year:        1988, month: time.May, day: 9,
			hour: 22, minute: 20, second: 30,
			loc: milM, layout: rfc822FullGMT, layoutName: "RFC822 (military M)",
		},
		{
			identifier:  "rfc822_military_n",
			description: "RFC 822 with single-letter military time zone N (+01:00)",
			year:        1988, month: time.May, day: 10,
			hour: 11, minute: 20, second: 30,
			loc: milN, layout: rfc822FullGMT, layoutName: "RFC822 (military N)",
		},
		{
			identifier:  "rfc822_military_y",
			description: "RFC 822 with single-letter military time zone Y (+12:00)",
			year:        1988, month: time.May, day: 10,
			hour: 22, minute: 20, second: 30,
			loc: milY, layout: rfc822FullGMT, layoutName: "RFC822 (military Y)",
		},
		{
			identifier:  "rfc822_full_weekday_pdt",
			description: "Full RFC 822 format with weekday, seconds, and PDT",
			year:        1999, month: time.July, day: 4,
			hour: 12, minute: 0, second: 59,
			loc: pdt, layout: rfc822FullGMT, layoutName: "RFC822 (weekday+seconds+zone)",
		},
		{
			identifier:  "rfc822_single_digit_day_negative_offset",
			description: "RFC 822 with single-digit day and -0530 numeric offset",
			year:        1970, month: time.January, day: 1,
			hour: 0, minute: 0, second: 0,
			loc: minus0530, layout: rfc822SingleDigitDay, layoutName: "RFC822 (single-digit day)",
		},
		{
			identifier:  "rfc822_leap_day_1996",
			description: "RFC 822 leap day in 1996 with numeric offset",
			year:        1996, month: time.February, day: 29,
			hour: 23, minute: 59, second: 59,
			loc: plus0200, layout: rfc822FullNumeric, layoutName: "RFC822 (weekday+seconds+numeric)",
		},
		{
			identifier:  "rfc822_end_of_1999",
			description: "Last second of 1999 (upper 2-digit 19xx year boundary)",
			year:        1999, month: time.December, day: 31,
			hour: 23, minute: 59, second: 59,
			loc: gmt, layout: rfc822FullGMT, layoutName: "RFC822 (weekday+seconds+GMT)",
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
			// parse 1-letter military zones or 2-letter "UT" defined in RFC 822.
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
		Format:          "rfc822",
		DfDateTimeClass: "TimeElements",
		ParserMethod:    "CopyFromStringRFC822",
		Generator: GeneratorInfo{
			Name:                    "rfc822_generator",
			Language:                "go",
			ReferenceImplementation: "Go standard library time.RFC822 / time.RFC822Z (Format / Parse)",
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
