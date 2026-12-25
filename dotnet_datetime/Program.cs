// .NET System.DateTime ticks test vector generator.
//
// Uses the .NET BCL System.DateTime (Ticks, ToBinary, FromBinary) reference
// implementation to generate 100-nanosecond tick test vectors.

using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Text.Json;
using System.Text.Json.Serialization;

record GeneratorInfo(
    [property: JsonPropertyName("name")] string Name,
    [property: JsonPropertyName("language")] string Language,
    [property: JsonPropertyName("reference_implementation")] string ReferenceImplementation,
    [property: JsonPropertyName("reference_version")] string ReferenceVersion,
    [property: JsonPropertyName("platform")] string Platform
);

record InputData(
    [property: JsonPropertyName("year")] int Year,
    [property: JsonPropertyName("month")] int Month,
    [property: JsonPropertyName("day")] int Day,
    [property: JsonPropertyName("hour")] int Hour,
    [property: JsonPropertyName("minute")] int Minute,
    [property: JsonPropertyName("second")] int Second,
    [property: JsonPropertyName("hundred_nanoseconds")] int HundredNanoseconds,
    [property: JsonPropertyName("kind")] string Kind,
    [property: JsonPropertyName("iso8601")] string Iso8601
);

record EncodedData(
    [property: JsonPropertyName("timestamp")] long Ticks,
    [property: JsonPropertyName("to_binary")] long ToBinary,
    [property: JsonPropertyName("to_binary_hex")] string ToBinaryHex,
    [property: JsonPropertyName("bytes_le_hex")] string BytesLeHex
);

record RoundtripData(
    [property: JsonPropertyName("iso8601")] string Iso8601,
    [property: JsonPropertyName("kind")] string Kind
);

record Vector(
    [property: JsonPropertyName("identifier")] string Identifier,
    [property: JsonPropertyName("description")] string Description,
    [property: JsonPropertyName("input")] InputData Input,
    [property: JsonPropertyName("encoded")] EncodedData Encoded,
    [property: JsonPropertyName("roundtrip")] RoundtripData Roundtrip
);

record SpecimenFile(
    [property: JsonPropertyName("schema_version")] int SchemaVersion,
    [property: JsonPropertyName("format")] string Format,
    [property: JsonPropertyName("dfdatetime_class")] string DfDateTimeClass,
    [property: JsonPropertyName("precision")] string Precision,
    [property: JsonPropertyName("epoch")] string Epoch,
    [property: JsonPropertyName("generator")] GeneratorInfo Generator,
    [property: JsonPropertyName("vectors")] List<Vector> Vectors
);

record TestCase(
    string Identifier,
    string Description,
    int Year,
    int Month,
    int Day,
    int Hour,
    int Minute,
    int Second,
    int HundredNanoseconds,
    DateTimeKind Kind
);

class Program
{
    static void Main(string[] args)
    {
        var cases = new List<TestCase>
        {
            new("dotnet_min_value_utc", "DateTime.MinValue with DateTimeKind.Utc (ToBinary kind bits = 0x40...)", 1, 1, 1, 0, 0, 0, 0, DateTimeKind.Utc),
            new("dotnet_min_value_unspecified", "DateTime.MinValue with DateTimeKind.Unspecified (Ticks = 0, ToBinary = 0)", 1, 1, 1, 0, 0, 0, 0, DateTimeKind.Unspecified),
            new("one_tick_after_min", "One 100ns tick after DateTime.MinValue (Ticks = 1)", 1, 1, 1, 0, 0, 0, 1, DateTimeKind.Utc),
            new("day_after_epoch", "One day after .NET epoch (0001-01-02 00:00:00.0000000 UTC)", 1, 1, 2, 0, 0, 0, 0, DateTimeKind.Utc),
            new("filetime_epoch", "Windows FILETIME epoch (1601-01-01 00:00:00.0000000 UTC)", 1601, 1, 1, 0, 0, 0, 0, DateTimeKind.Utc),
            new("ole_epoch", "OLE Automation epoch (1899-12-30 00:00:00.0000000 UTC)", 1899, 12, 30, 0, 0, 0, 0, DateTimeKind.Utc),
            new("non_leap_year_1900_feb28", "End of Feb 28 in non-leap century year 1900", 1900, 2, 28, 23, 59, 59, 9999999, DateTimeKind.Utc),
            new("non_leap_year_1900_mar01", "Day after Feb 28 in non-leap century year 1900", 1900, 3, 1, 0, 0, 0, 0, DateTimeKind.Utc),
            new("pre_posix_epoch_one_tick", "One 100ns tick before POSIX epoch (1969-12-31 23:59:59.9999999 UTC)", 1969, 12, 31, 23, 59, 59, 9999999, DateTimeKind.Utc),
            new("posix_epoch", "POSIX epoch (1970-01-01 00:00:00.0000000 UTC)", 1970, 1, 1, 0, 0, 0, 0, DateTimeKind.Utc),
            new("leap_day_2000", "Leap day in year 2000 with 100ns precision", 2000, 2, 29, 12, 34, 56, 7890123, DateTimeKind.Utc),
            new("typical_timestamp_utc", "Typical .NET DateTime UTC timestamp", 2010, 8, 12, 21, 6, 31, 5468750, DateTimeKind.Utc),
            new("typical_timestamp_unspecified", "Typical .NET DateTime with DateTimeKind.Unspecified", 2010, 8, 12, 21, 6, 31, 5468750, DateTimeKind.Unspecified),
            new("leap_day_2024", "Leap day in 2024 with max 100ns fraction", 2024, 2, 29, 23, 59, 59, 9999999, DateTimeKind.Utc),
            new("y2038_boundary", "Signed 32-bit POSIX max (2038-01-19 03:14:07.0000000 UTC)", 2038, 1, 19, 3, 14, 7, 0, DateTimeKind.Utc),
            new("non_leap_year_2100", "Day after Feb 28 in non-leap century year 2100", 2100, 3, 1, 0, 0, 0, 0, DateTimeKind.Utc),
            new("one_tick_before_max", "One 100ns tick before DateTime.MaxValue", 9999, 12, 31, 23, 59, 59, 9999998, DateTimeKind.Utc),
            new("dotnet_max_value", "DateTime.MaxValue (9999-12-31 23:59:59.9999999 UTC)", 9999, 12, 31, 23, 59, 59, 9999999, DateTimeKind.Utc),
        };

        var vectors = new List<Vector>();
        foreach (var tc in cases)
        {
            var dt = new DateTime(tc.Year, tc.Month, tc.Day, tc.Hour, tc.Minute, tc.Second, tc.Kind)
                .AddTicks(tc.HundredNanoseconds);
            long ticks = dt.Ticks;
            long binary = dt.ToBinary();
            byte[] tickBytes = BitConverter.GetBytes(ticks);
            string bytesLeHex = Convert.ToHexString(tickBytes).ToLowerInvariant();

            var rt = new DateTime(ticks, tc.Kind);
            long rtSubSec = rt.Ticks % TimeSpan.TicksPerSecond;

            vectors.Add(new Vector(
                tc.Identifier,
                tc.Description,
                new InputData(
                    tc.Year,
                    tc.Month,
                    tc.Day,
                    tc.Hour,
                    tc.Minute,
                    tc.Second,
                    tc.HundredNanoseconds,
                    tc.Kind.ToString(),
                    $"{tc.Year:D4}-{tc.Month:D2}-{tc.Day:D2}T{tc.Hour:D2}:{tc.Minute:D2}:{tc.Second:D2}.{tc.HundredNanoseconds:D7}+00:00"
                ),
                new EncodedData(
                    ticks,
                    binary,
                    $"0x{unchecked((ulong)binary):x16}",
                    bytesLeHex
                ),
                new RoundtripData(
                    $"{rt.Year:D4}-{rt.Month:D2}-{rt.Day:D2}T{rt.Hour:D2}:{rt.Minute:D2}:{rt.Second:D2}.{rtSubSec:D7}+00:00",
                    rt.Kind.ToString()
                )
            ));
        }

        var specimen = new SpecimenFile(
            1,
            "dotnet_datetime",
            "DotNetDateTime",
            "100ns",
            "0001-01-01T00:00:00Z",
            new GeneratorInfo(
                "dotnet_datetime_generator",
                "csharp",
                ".NET System.DateTime (Ticks / ToBinary)",
                RuntimeInformation.FrameworkDescription,
                $"{RuntimeInformation.OSDescription} ({RuntimeInformation.ProcessArchitecture})"
            ),
            vectors
        );

        var options = new JsonSerializerOptions { WriteIndented = true };
        string json = JsonSerializer.Serialize(specimen, options) + "\n";

        if (args.Length > 0)
        {
            string? dir = Path.GetDirectoryName(Path.GetFullPath(args[0]));
            if (!string.IsNullOrEmpty(dir))
            {
                Directory.CreateDirectory(dir);
            }
            File.WriteAllText(args[0], json);
        }
        else
        {
            Console.Write(json);
        }
    }
}
