/*
 * RFC 2579 (SNMPv2-TC DateAndTime) test vector generator.
 *
 * Uses the Net-SNMP reference implementation date_n_time() from
 * <net-snmp/library/snmp-tc.h> to generate 11-byte RFC 2579 DateAndTime
 * octet string test vectors across UTC and positive/negative time zone offsets.
 *
 * Build (Debian/Ubuntu with libsnmp-dev):
 *   gcc -Wall -Wextra -O2 -o rfc2579_date_time_generator rfc2579_date_time_generator.c -lnetsnmp
 */

#define _GNU_SOURCE
#include <errno.h>
#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <time.h>

/* Note that net-snmp/net-snmp-config.h and net-snmp/net-snmp-includes.h need to be included
 * before net-snmp/library/snmp-tc.h
 */
#include <net-snmp/net-snmp-config.h>
#include <net-snmp/net-snmp-includes.h>
#include <net-snmp/library/snmp-tc.h>
#include <net-snmp/version.h>

typedef struct {
  const char *identifier;
  const char *description;
  /* UTC instant passed as time_t to date_n_time() */
  int utc_year;
  int utc_month;
  int utc_day;
  int utc_hour;
  int utc_minute;
  int utc_second;
  /* POSIX TZ string (note: POSIX TZ sign is inverted relative to ISO 8601) */
  const char *posix_tz;
  const char *tz_label;
} test_case_t;

static const test_case_t TEST_CASES[] = {
    {
        "non_leap_year_1900_utc",
        "Day after Feb 28 in non-leap century year 1900 UTC",
        1900, 3, 1, 0, 0, 0,
        "UTC0", "+00:00",
    },
    {
        "pre_posix_epoch_utc",
        "Pre-1970 date in UTC (1969-12-31 23:59:59.0 +00:00)",
        1969, 12, 31, 23, 59, 59,
        "UTC0", "+00:00",
    },
    {
        "posix_epoch_utc",
        "POSIX epoch in UTC (1970-01-01 00:00:00.0 +00:00)",
        1970, 1, 1, 0, 0, 0,
        "UTC0", "+00:00",
    },
    {
        "leap_day_2000_utc",
        "Leap day in year 2000 UTC",
        2000, 2, 29, 12, 34, 56,
        "UTC0", "+00:00",
    },
    {
        "typical_utc",
        "Typical RFC 2579 DateAndTime in UTC (2010-08-12 20:06:31.0 +00:00)",
        2010, 8, 12, 20, 6, 31,
        "UTC0", "+00:00",
    },
    {
        "positive_offset_plus0200",
        "RFC 2579 DateAndTime with +02:00 offset",
        2010, 8, 12, 18, 6, 31,
        "UTC-2", "+02:00",
    },
    {
        "negative_offset_minus0530",
        "RFC 2579 DateAndTime with -05:30 offset",
        2010, 8, 13, 1, 36, 31,
        "UTC+5:30", "-05:30",
    },
    {
        "negative_offset_minus0045",
        "RFC 2579 DateAndTime with sub-hour negative offset (-00:45)",
        2020, 6, 15, 12, 0, 0,
        "UTC+0:45", "-00:45",
    },
    {
        "positive_offset_plus0545",
        "RFC 2579 DateAndTime with +05:45 offset (Nepal, crosses leap day boundary)",
        2024, 2, 29, 23, 1, 23,
        "UTC-5:45", "+05:45",
    },
    {
        "year_boundary_rollover_east",
        "UTC 2024-12-31 23:30:00 in +02:00 rolls over into local 2025-01-01",
        2024, 12, 31, 23, 30, 0,
        "UTC-2", "+02:00",
    },
    {
        "year_boundary_rollover_west",
        "UTC 2025-01-01 00:30:00 in -02:00 rolls back into local 2024-12-31",
        2025, 1, 1, 0, 30, 0,
        "UTC+2", "-02:00",
    },
    {
        "max_positive_offset_plus1359",
        "Maximum RFC 2579 positive timezone offset (+13:59)",
        2024, 6, 15, 10, 0, 0,
        "UTC-13:59", "+13:59",
    },
    {
        "max_negative_offset_minus1359",
        "Maximum RFC 2579 negative timezone offset (-13:59)",
        2024, 6, 15, 10, 0, 0,
        "UTC+13:59", "-13:59",
    },
    {
        "y2038_boundary_utc",
        "Signed 32-bit POSIX max (2038-01-19 03:14:07.0 +00:00)",
        2038, 1, 19, 3, 14, 7,
        "UTC0", "+00:00",
    },
    {
        "non_leap_year_2100_utc",
        "Day after Feb 28 in non-leap century year 2100 UTC",
        2100, 3, 1, 0, 0, 0,
        "UTC0", "+00:00",
    },
    {
        "year_10000_utc",
        "First 5-digit year encoded in uint16_t big-endian (0x2710)",
        10000, 1, 1, 0, 0, 0,
        "UTC0", "+00:00",
    },
};

static int ensure_parent_dir(const char *filepath) {
  char buf[1024];
  size_t len = strlen(filepath);
  if (len >= sizeof(buf)) {
    return -1;
  }
  memcpy(buf, filepath, len + 1);
  for (char *p = buf + 1; *p != '\0'; p++) {
    if (*p == '/') {
      *p = '\0';
      if (mkdir(buf, 0755) != 0 && errno != EEXIST) {
        return -1;
      }
      *p = '/';
    }
  }
  return 0;
}

int main(int argc, char **argv) {
  FILE *out = stdout;
  if (argc > 1) {
    if (ensure_parent_dir(argv[1]) != 0) {
      perror("mkdir");
      return 1;
    }
    out = fopen(argv[1], "w");
    if (!out) {
      perror("fopen");
      return 1;
    }
  }

  struct utsname uts;
  char platform[256] = "linux";
  if (uname(&uts) == 0) {
    snprintf(platform, sizeof(platform), "%s/%s", uts.sysname, uts.machine);
  }

  fprintf(out, "{\n");
  fprintf(out, "  \"schema_version\": 1,\n");
  fprintf(out, "  \"format\": \"rfc2579_date_time\",\n");
  fprintf(out, "  \"dfdatetime_class\": \"RFC2579DateTime\",\n");
  fprintf(out, "  \"precision\": \"100ms\",\n");
  fprintf(out, "  \"epoch\": null,\n");
  fprintf(out, "  \"generator\": {\n");
  fprintf(out, "    \"name\": \"rfc2579_date_time_generator\",\n");
  fprintf(out, "    \"language\": \"c\",\n");
  fprintf(out, "    \"reference_implementation\": \"Net-SNMP date_n_time() (<net-snmp/library/snmp-tc.h>)\",\n");
  fprintf(out, "    \"reference_version\": \"Net-SNMP %s\",\n", netsnmp_get_version());
  fprintf(out, "    \"platform\": \"%s\"\n", platform);
  fprintf(out, "  },\n");
  fprintf(out, "  \"vectors\": [\n");

  size_t count = sizeof(TEST_CASES) / sizeof(TEST_CASES[0]);
  int first = 1;
  for (size_t i = 0; i < count; i++) {
    const test_case_t *tc = &TEST_CASES[i];

    struct tm tm_utc;
    memset(&tm_utc, 0, sizeof(tm_utc));
    tm_utc.tm_year = tc->utc_year - 1900;
    tm_utc.tm_mon = tc->utc_month - 1;
    tm_utc.tm_mday = tc->utc_day;
    tm_utc.tm_hour = tc->utc_hour;
    tm_utc.tm_min = tc->utc_minute;
    tm_utc.tm_sec = tc->utc_second;
    time_t when = timegm(&tm_utc);

    setenv("TZ", tc->posix_tz, 1);
    tzset();

    size_t len = 0;
    u_char *octets = date_n_time(&when, &len);
    if (!octets || (len != 8 && len != 11)) {
      fprintf(stderr, "date_n_time failed for %s (len=%zu)\n", tc->identifier, len);
      continue;
    }

    char hex[32];
    for (size_t b = 0; b < len; b++) {
      snprintf(hex + (b * 2), 3, "%02x", (unsigned int)octets[b]);
    }

    uint16_t year = ((uint16_t)octets[0] << 8) | octets[1];
    uint8_t month = octets[2];
    uint8_t day = octets[3];
    uint8_t hour = octets[4];
    uint8_t minute = octets[5];
    uint8_t second = octets[6];
    uint8_t decisec = octets[7];
    char dir = (len == 11) ? (char)octets[8] : '+';
    uint8_t tz_h = (len == 11) ? octets[9] : 0;
    uint8_t tz_m = (len == 11) ? octets[10] : 0;

    if (!first) {
      fprintf(out, ",\n");
    }
    first = 0;

    fprintf(out, "    {\n");
    fprintf(out, "      \"identifier\": \"%s\",\n", tc->identifier);
    fprintf(out, "      \"description\": \"%s\",\n", tc->description);
    fprintf(out, "      \"input\": {\n");
    fprintf(out, "        \"utc_iso8601\": \"%04d-%02d-%02dT%02d:%02d:%02d+00:00\",\n",
            tc->utc_year, tc->utc_month, tc->utc_day,
            tc->utc_hour, tc->utc_minute, tc->utc_second);
    fprintf(out, "        \"posix_time_t\": %" PRId64 ",\n", (int64_t)when);
    fprintf(out, "        \"posix_tz\": \"%s\",\n", tc->posix_tz);
    fprintf(out, "        \"time_zone_offset\": \"%s\"\n", tc->tz_label);
    fprintf(out, "      },\n");
    fprintf(out, "      \"encoded\": {\n");
    fprintf(out, "        \"bytes_hex\": \"%s\",\n", hex);
    fprintf(out, "        \"byte_count\": %zu,\n", len);
    fprintf(out, "        \"rfc2579_date_time_tuple\": [%u, %u, %u, %u, %u, %u, %u, \"%c\", %u, %u]\n",
            (unsigned)year, (unsigned)month, (unsigned)day,
            (unsigned)hour, (unsigned)minute, (unsigned)second,
            (unsigned)decisec, dir, (unsigned)tz_h, (unsigned)tz_m);
    fprintf(out, "      },\n");
    fprintf(out, "      \"roundtrip\": {\n");
    fprintf(out, "        \"iso8601\": \"%04u-%02u-%02uT%02u:%02u:%02u.%u%c%02u:%02u\"\n",
            (unsigned)year, (unsigned)month, (unsigned)day,
            (unsigned)hour, (unsigned)minute, (unsigned)second,
            (unsigned)decisec, dir, (unsigned)tz_h, (unsigned)tz_m);
    fprintf(out, "      }\n");
    fprintf(out, "    }");
  }

  fprintf(out, "\n  ]\n");
  fprintf(out, "}\n");

  if (out != stdout) {
    fclose(out);
  }
  return 0;
}
