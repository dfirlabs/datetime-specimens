import java.io.FileOutputStream;
import java.io.IOException;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.time.Instant;
import java.time.ZoneOffset;
import java.time.ZonedDateTime;
import java.util.Date;

/**
 * Java java.util.Date / java.time.Instant test vector generator.
 *
 * Uses the JDK standard library java.util.Date and java.time.Instant reference
 * implementations to generate signed 64-bit millisecond-since-1970 test vectors.
 */
public class Generator {

  private static class TestCase {
    final String identifier;
    final String description;
    final int year;
    final int month;
    final int day;
    final int hour;
    final int minute;
    final int second;
    final int millisecond;

    TestCase(
        String identifier,
        String description,
        int year,
        int month,
        int day,
        int hour,
        int minute,
        int second,
        int millisecond) {
      this.identifier = identifier;
      this.description = description;
      this.year = year;
      this.month = month;
      this.day = day;
      this.hour = hour;
      this.minute = minute;
      this.second = second;
      this.millisecond = millisecond;
    }
  }

  private static final TestCase[] TEST_CASES = new TestCase[] {
    new TestCase("year_0001", "Proleptic Gregorian 0001-01-01 00:00:00.000 UTC", 1, 1, 1, 0, 0, 0, 0),
    new TestCase("day_before_gregorian_reform", "Proleptic Gregorian day before 1582-10-15 (differs from legacy Julian cutover)", 1582, 10, 14, 23, 59, 59, 999),
    new TestCase("gregorian_reform_date", "Gregorian calendar start (1582-10-15 00:00:00.000 UTC)", 1582, 10, 15, 0, 0, 0, 0),
    new TestCase("filetime_epoch", "Windows FILETIME epoch (1601-01-01 00:00:00.000 UTC)", 1601, 1, 1, 0, 0, 0, 0),
    new TestCase("pre_epoch_1900", "Start of 20th century (1900-01-01 00:00:00.000 UTC)", 1900, 1, 1, 0, 0, 0, 0),
    new TestCase("non_leap_year_1900_feb28", "End of Feb 28 in non-leap century year 1900", 1900, 2, 28, 23, 59, 59, 999),
    new TestCase("int32_min_seconds", "Signed 32-bit POSIX min in milliseconds (-2147483648000)", 1901, 12, 13, 20, 45, 52, 0),
    new TestCase("pre_epoch_one_second", "One second before epoch (-1000)", 1969, 12, 31, 23, 59, 59, 0),
    new TestCase("pre_epoch_1ms_past_second", "1969-12-31 23:59:59.001 UTC (-999, negative sub-second rounding edge case)", 1969, 12, 31, 23, 59, 59, 1),
    new TestCase("pre_epoch_one_millisecond", "One millisecond before epoch (-1)", 1969, 12, 31, 23, 59, 59, 999),
    new TestCase("posix_epoch", "Java/POSIX epoch (1970-01-01 00:00:00.000 UTC)", 1970, 1, 1, 0, 0, 0, 0),
    new TestCase("post_epoch_one_millisecond", "One millisecond after epoch (+1)", 1970, 1, 1, 0, 0, 0, 1),
    new TestCase("int32_max_milliseconds", "Signed 32-bit integer max in milliseconds (2147483647)", 1970, 1, 25, 20, 31, 23, 647),
    new TestCase("int32_overflow_milliseconds", "One millisecond past signed 32-bit integer max (2147483648)", 1970, 1, 25, 20, 31, 23, 648),
    new TestCase("leap_day_2000", "Leap day in year 2000 (2000-02-29 12:34:56.789 UTC)", 2000, 2, 29, 12, 34, 56, 789),
    new TestCase("typical_timestamp", "Typical modern timestamp (2010-08-12 21:06:31.546 UTC)", 2010, 8, 12, 21, 6, 31, 546),
    new TestCase("leap_day_2024", "Leap day in 2024 (2024-02-29 23:59:59.999 UTC)", 2024, 2, 29, 23, 59, 59, 999),
    new TestCase("y2038_boundary", "Signed 32-bit POSIX max (2038-01-19 03:14:07.000 UTC)", 2038, 1, 19, 3, 14, 7, 0),
    new TestCase("y2038_overflow", "One second past signed 32-bit POSIX max (2038-01-19 03:14:08.000 UTC)", 2038, 1, 19, 3, 14, 8, 0),
    new TestCase("non_leap_year_2100", "Day after Feb 28 in non-leap year 2100", 2100, 3, 1, 0, 0, 0, 0),
    new TestCase("max_4digit_year", "End of year 9999 (9999-12-31 23:59:59.999 UTC)", 9999, 12, 31, 23, 59, 59, 999),
    new TestCase("year_10000", "First 5-digit year (10000-01-01 00:00:00.000 UTC)", 10000, 1, 1, 0, 0, 0, 0),
  };

  private static String escapeJson(String s) {
    return s.replace("\\", "\\\\").replace("\"", "\\\"");
  }

  public static void main(String[] args) throws IOException {
    PrintStream out = System.out;
    if (args.length > 0) {
      Path parent = Paths.get(args[0]).toAbsolutePath().getParent();
      if (parent != null) {
        Files.createDirectories(parent);
      }
      out = new PrintStream(new FileOutputStream(args[0]), true, StandardCharsets.UTF_8);
    }

    String javaVersion = System.getProperty("java.version", "unknown");
    String osName = System.getProperty("os.name", "unknown");
    String osArch = System.getProperty("os.arch", "unknown");

    out.println("{");
    out.println("  \"schema_version\": 1,");
    out.println("  \"format\": \"java_time\",");
    out.println("  \"dfdatetime_class\": \"JavaTime\",");
    out.println("  \"precision\": \"1ms\",");
    out.println("  \"epoch\": \"1970-01-01T00:00:00Z\",");
    out.println("  \"generator\": {");
    out.println("    \"name\": \"java_time_generator\",");
    out.println("    \"language\": \"java\",");
    out.println("    \"reference_implementation\": \"JDK java.util.Date / java.time.Instant\",");
    out.printf("    \"reference_version\": \"%s\",%n", escapeJson(javaVersion));
    out.printf("    \"platform\": \"%s/%s\"%n", escapeJson(osName), escapeJson(osArch));
    out.println("  },");
    out.println("  \"vectors\": [");

    for (int i = 0; i < TEST_CASES.length; i++) {
      TestCase tc = TEST_CASES[i];
      ZonedDateTime zdt = ZonedDateTime.of(
          tc.year, tc.month, tc.day, tc.hour, tc.minute, tc.second,
          tc.millisecond * 1_000_000, ZoneOffset.UTC);
      Instant instant = zdt.toInstant();
      Date date = Date.from(instant);
      long millis = date.getTime();

      Date rtDate = new Date(millis);
      Instant rtInstant = rtDate.toInstant();
      ZonedDateTime rtZdt = rtInstant.atZone(ZoneOffset.UTC);

      out.println("    {");
      out.printf("      \"identifier\": \"%s\",%n", escapeJson(tc.identifier));
      out.printf("      \"description\": \"%s\",%n", escapeJson(tc.description));
      out.println("      \"input\": {");
      out.printf("        \"year\": %d,%n", tc.year);
      out.printf("        \"month\": %d,%n", tc.month);
      out.printf("        \"day\": %d,%n", tc.day);
      out.printf("        \"hour\": %d,%n", tc.hour);
      out.printf("        \"minute\": %d,%n", tc.minute);
      out.printf("        \"second\": %d,%n", tc.second);
      out.printf("        \"millisecond\": %d,%n", tc.millisecond);
      out.printf("        \"iso8601\": \"%04d-%02d-%02dT%02d:%02d:%02d.%03d+00:00\"%n",
          tc.year, tc.month, tc.day, tc.hour, tc.minute, tc.second, tc.millisecond);
      out.println("      },");
      out.println("      \"encoded\": {");
      out.printf("        \"timestamp\": %d,%n", millis);
      out.printf("        \"hex_be\": \"%016x\"%n", millis);
      out.println("      },");
      out.println("      \"roundtrip\": {");
      out.printf("        \"iso8601\": \"%04d-%02d-%02dT%02d:%02d:%02d.%03d+00:00\",%n",
          rtZdt.getYear(), rtZdt.getMonthValue(), rtZdt.getDayOfMonth(),
          rtZdt.getHour(), rtZdt.getMinute(), rtZdt.getSecond(),
          rtZdt.getNano() / 1_000_000);
      out.printf("        \"instant_string\": \"%s\"%n", escapeJson(rtInstant.toString()));
      out.println("      }");
      out.printf("    }%s%n", (i + 1 < TEST_CASES.length) ? "," : "");
    }

    out.println("  ]");
    out.println("}");

    if (args.length > 0) {
      out.close();
    }
  }
}
