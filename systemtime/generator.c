/*
 * Windows SYSTEMTIME structure test vector generator.
 *
 * Uses the Win32 SystemTimeToFileTime and FileTimeToSystemTime reference APIs
 * to populate wDayOfWeek, validate ranges, and capture the raw 16-byte
 * little-endian SYSTEMTIME structure.
 *
 * Build (MSVC):
 *   cl /W4 /O2 systemtime_generator.c
 * Build (MinGW):
 *   gcc -Wall -Wextra -O2 -o systemtime_generator.exe systemtime_generator.c
 */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

typedef struct {
  const char *identifier;
  const char *description;
  WORD year;
  WORD month;
  WORD day;
  WORD hour;
  WORD minute;
  WORD second;
  WORD millisecond;
} test_case_t;

static const test_case_t TEST_CASES[] = {
    {
        "min_systemtime",
        "Minimum valid SYSTEMTIME (1601-01-01 00:00:00.000 UTC, Monday wDayOfWeek=1)",
        1601, 1, 1, 0, 0, 0, 0,
    },
    {
        "day_after_min",
        "One day after minimum SYSTEMTIME (1601-01-02 00:00:00.000 UTC)",
        1601, 1, 2, 0, 0, 0, 0,
    },
    {
        "non_leap_year_1900_feb28",
        "End of Feb 28 in non-leap century year 1900",
        1900, 2, 28, 23, 59, 59, 999,
    },
    {
        "non_leap_year_1900_mar01",
        "Day after Feb 28 in non-leap century year 1900",
        1900, 3, 1, 0, 0, 0, 0,
    },
    {
        "pre_posix_epoch_ms",
        "One millisecond before POSIX epoch (1969-12-31 23:59:59.999 UTC)",
        1969, 12, 31, 23, 59, 59, 999,
    },
    {
        "posix_epoch",
        "POSIX epoch (1970-01-01 00:00:00.000 UTC, Thursday wDayOfWeek=4)",
        1970, 1, 1, 0, 0, 0, 0,
    },
    {
        "leap_day_2000",
        "Leap day in year 2000 (2000-02-29 12:34:56.789 UTC)",
        2000, 2, 29, 12, 34, 56, 789,
    },
    {
        "typical_timestamp",
        "Typical SYSTEMTIME (2010-08-12 20:06:31.142 UTC)",
        2010, 8, 12, 20, 6, 31, 142,
    },
    {
        "weekday_sunday",
        "Day-of-week coverage: Sunday (wDayOfWeek=0)",
        2024, 1, 7, 12, 0, 0, 0,
    },
    {
        "weekday_monday",
        "Day-of-week coverage: Monday (wDayOfWeek=1)",
        2024, 1, 8, 12, 0, 0, 0,
    },
    {
        "weekday_tuesday",
        "Day-of-week coverage: Tuesday (wDayOfWeek=2)",
        2024, 1, 9, 12, 0, 0, 0,
    },
    {
        "weekday_wednesday",
        "Day-of-week coverage: Wednesday (wDayOfWeek=3)",
        2024, 1, 10, 12, 0, 0, 0,
    },
    {
        "weekday_thursday",
        "Day-of-week coverage: Thursday (wDayOfWeek=4)",
        2024, 1, 11, 12, 0, 0, 0,
    },
    {
        "weekday_friday",
        "Day-of-week coverage: Friday (wDayOfWeek=5)",
        2024, 1, 12, 12, 0, 0, 0,
    },
    {
        "weekday_saturday",
        "Day-of-week coverage: Saturday (wDayOfWeek=6)",
        2024, 1, 13, 12, 0, 0, 0,
    },
    {
        "leap_day_2024",
        "Leap day in 2024 (2024-02-29 23:59:59.999 UTC)",
        2024, 2, 29, 23, 59, 59, 999,
    },
    {
        "y2038_boundary",
        "Signed 32-bit POSIX max (2038-01-19 03:14:07.000 UTC)",
        2038, 1, 19, 3, 14, 7, 0,
    },
    {
        "non_leap_year_2100",
        "Day after Feb 28 in non-leap century year 2100",
        2100, 3, 1, 0, 0, 0, 0,
    },
    {
        "max_4digit_year",
        "End of year 9999 (9999-12-31 23:59:59.999 UTC)",
        9999, 12, 31, 23, 59, 59, 999,
    },
    {
        "year_10000",
        "First 5-digit year (10000-01-01 00:00:00.000 UTC)",
        10000, 1, 1, 0, 0, 0, 0,
    },
    {
        "max_systemtime",
        "Maximum dfdatetime SYSTEMTIME (30827-12-31 23:59:59.999 UTC)",
        30827, 12, 31, 23, 59, 59, 999,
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
    if (*p == '/' || *p == '\\') {
      char sep = *p;
      *p = '\0';
      if (!(strlen(buf) == 2 && buf[1] == ':')) {
        if (!CreateDirectoryA(buf, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
          return -1;
        }
      }
      *p = sep;
    }
  }
  return 0;
}

int main(int argc, char **argv) {
  FILE *out = stdout;
  if (argc > 1) {
    if (ensure_parent_dir(argv[1]) != 0) {
      fprintf(stderr, "Failed to create parent directory for %s\n", argv[1]);
      return 1;
    }
    out = fopen(argv[1], "w");
    if (!out) {
      perror("fopen");
      return 1;
    }
  }

  fprintf(out, "{\n");
  fprintf(out, "  \"schema_version\": 1,\n");
  fprintf(out, "  \"format\": \"systemtime\",\n");
  fprintf(out, "  \"dfdatetime_class\": \"Systemtime\",\n");
  fprintf(out, "  \"precision\": \"1ms\",\n");
  fprintf(out, "  \"epoch\": null,\n");
  fprintf(out, "  \"generator\": {\n");
  fprintf(out, "    \"name\": \"systemtime_generator\",\n");
  fprintf(out, "    \"language\": \"c\",\n");
  fprintf(out, "    \"reference_implementation\": \"Win32 SystemTimeToFileTime / FileTimeToSystemTime\",\n");
  fprintf(out, "    \"reference_version\": \"Win32 API\",\n");
  fprintf(out, "    \"platform\": \"windows\"\n");
  fprintf(out, "  },\n");
  fprintf(out, "  \"vectors\": [\n");

  size_t count = sizeof(TEST_CASES) / sizeof(TEST_CASES[0]);
  int first = 1;
  for (size_t i = 0; i < count; i++) {
    const test_case_t *tc = &TEST_CASES[i];
    SYSTEMTIME st_in;
    memset(&st_in, 0, sizeof(st_in));
    st_in.wYear = tc->year;
    st_in.wMonth = tc->month;
    st_in.wDay = tc->day;
    st_in.wHour = tc->hour;
    st_in.wMinute = tc->minute;
    st_in.wSecond = tc->second;
    st_in.wMilliseconds = tc->millisecond;

    FILETIME ft;
    SYSTEMTIME st_norm;
    if (!SystemTimeToFileTime(&st_in, &ft) || !FileTimeToSystemTime(&ft, &st_norm)) {
      fprintf(stderr, "Win32 conversion failed for %s (err=%lu)\n",
              tc->identifier, (unsigned long)GetLastError());
      continue;
    }

    const uint8_t *raw = (const uint8_t *)&st_norm;
    char bytes_hex[33];
    for (size_t b = 0; b < sizeof(SYSTEMTIME); b++) {
      snprintf(bytes_hex + (b * 2), 3, "%02x", (unsigned int)raw[b]);
    }

    if (!first) {
      fprintf(out, ",\n");
    }
    first = 0;

    fprintf(out, "    {\n");
    fprintf(out, "      \"identifier\": \"%s\",\n", tc->identifier);
    fprintf(out, "      \"description\": \"%s\",\n", tc->description);
    fprintf(out, "      \"input\": {\n");
    fprintf(out, "        \"year\": %u,\n", (unsigned)tc->year);
    fprintf(out, "        \"month\": %u,\n", (unsigned)tc->month);
    fprintf(out, "        \"day\": %u,\n", (unsigned)tc->day);
    fprintf(out, "        \"hour\": %u,\n", (unsigned)tc->hour);
    fprintf(out, "        \"minute\": %u,\n", (unsigned)tc->minute);
    fprintf(out, "        \"second\": %u,\n", (unsigned)tc->second);
    fprintf(out, "        \"millisecond\": %u,\n", (unsigned)tc->millisecond);
    fprintf(out, "        \"iso8601\": \"%04u-%02u-%02uT%02u:%02u:%02u.%03u+00:00\"\n",
            (unsigned)tc->year, (unsigned)tc->month, (unsigned)tc->day,
            (unsigned)tc->hour, (unsigned)tc->minute, (unsigned)tc->second,
            (unsigned)tc->millisecond);
    fprintf(out, "      },\n");
    fprintf(out, "      \"encoded\": {\n");
    fprintf(out, "        \"system_time_tuple\": [%u, %u, %u, %u, %u, %u, %u, %u],\n",
            (unsigned)st_norm.wYear, (unsigned)st_norm.wMonth,
            (unsigned)st_norm.wDayOfWeek, (unsigned)st_norm.wDay,
            (unsigned)st_norm.wHour, (unsigned)st_norm.wMinute,
            (unsigned)st_norm.wSecond, (unsigned)st_norm.wMilliseconds);
    fprintf(out, "        \"bytes_le_hex\": \"%s\"\n", bytes_hex);
    fprintf(out, "      },\n");
    fprintf(out, "      \"roundtrip\": {\n");
    fprintf(out, "        \"iso8601\": \"%04u-%02u-%02uT%02u:%02u:%02u.%03u+00:00\",\n",
            (unsigned)st_norm.wYear, (unsigned)st_norm.wMonth, (unsigned)st_norm.wDay,
            (unsigned)st_norm.wHour, (unsigned)st_norm.wMinute, (unsigned)st_norm.wSecond,
            (unsigned)st_norm.wMilliseconds);
    fprintf(out, "        \"day_of_week\": %u\n", (unsigned)st_norm.wDayOfWeek);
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
