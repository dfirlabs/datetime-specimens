/*
 * Windows FILETIME timestamp test vector generator.
 *
 * Uses the Win32 SystemTimeToFileTime and FileTimeToSystemTime reference APIs
 * to generate 64-bit 100-nanosecond FILETIME test vectors.
 *
 * Build (MSVC):
 *   cl /W4 /O2 filetime_generator.c
 * Build (MinGW):
 *   gcc -Wall -Wextra -O2 -o filetime_generator.exe filetime_generator.c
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
  uint32_t sub_millisecond_100ns; /* 0..9999 extra 100ns ticks */
} test_case_t;

static const test_case_t TEST_CASES[] = {
    {
        "filetime_epoch",
        "Windows FILETIME epoch (1601-01-01 00:00:00.0000000 UTC)",
        1601, 1, 1, 0, 0, 0, 0, 0,
    },
    {
        "one_tick_after_epoch",
        "One 100ns tick after FILETIME epoch (timestamp = 1)",
        1601, 1, 1, 0, 0, 0, 0, 1,
    },
    {
        "dw_low_date_time_max",
        "Maximum dwLowDateTime before carry (0x00000000ffffffff)",
        1601, 1, 1, 0, 7, 9, 496, 7295,
    },
    {
        "dw_high_date_time_carry",
        "First tick carrying into dwHighDateTime (0x0000000100000000)",
        1601, 1, 1, 0, 7, 9, 496, 7296,
    },
    {
        "day_after_epoch",
        "One day after FILETIME epoch (1601-01-02 00:00:00.0000000 UTC)",
        1601, 1, 2, 0, 0, 0, 0, 0,
    },
    {
        "ole_epoch",
        "OLE Automation epoch (1899-12-30 00:00:00.0000000 UTC)",
        1899, 12, 30, 0, 0, 0, 0, 0,
    },
    {
        "non_leap_year_1900_feb28",
        "End of Feb 28 in non-leap century year 1900",
        1900, 2, 28, 23, 59, 59, 999, 9999,
    },
    {
        "non_leap_year_1900_mar01",
        "Day after Feb 28 in non-leap century year 1900",
        1900, 3, 1, 0, 0, 0, 0, 0,
    },
    {
        "pre_posix_epoch_one_tick",
        "One 100ns tick before POSIX epoch (1969-12-31 23:59:59.9999999 UTC)",
        1969, 12, 31, 23, 59, 59, 999, 9999,
    },
    {
        "posix_epoch",
        "POSIX epoch (1970-01-01 00:00:00.0000000 UTC)",
        1970, 1, 1, 0, 0, 0, 0, 0,
    },
    {
        "fat_epoch",
        "FAT date time epoch (1980-01-01 00:00:00.0000000 UTC)",
        1980, 1, 1, 0, 0, 0, 0, 0,
    },
    {
        "leap_day_2000",
        "Leap day in year 2000 with 100ns precision",
        2000, 2, 29, 12, 34, 56, 789, 123,
    },
    {
        "typical_timestamp",
        "Typical NTFS/Windows FILETIME with 100ns precision",
        2010, 8, 12, 21, 6, 31, 546, 8750,
    },
    {
        "leap_day_2024",
        "Leap day in 2024 with maximum 100ns fraction",
        2024, 2, 29, 23, 59, 59, 999, 9999,
    },
    {
        "y2038_boundary",
        "Signed 32-bit POSIX max (2038-01-19 03:14:07.0000000 UTC)",
        2038, 1, 19, 3, 14, 7, 0, 0,
    },
    {
        "non_leap_year_2100",
        "Day after Feb 28 in non-leap century year 2100",
        2100, 3, 1, 0, 0, 0, 0, 0,
    },
    {
        "max_4digit_year",
        "End of year 9999 (9999-12-31 23:59:59.9999999 UTC)",
        9999, 12, 31, 23, 59, 59, 999, 9999,
    },
    {
        "year_10000",
        "First 5-digit year (10000-01-01 00:00:00.0000000 UTC)",
        10000, 1, 1, 0, 0, 0, 0, 0,
    },
    {
        "max_systemtime_year",
        "Maximum SYSTEMTIME year supported by Win32 with max 100ns fraction (30827-12-31 23:59:59.9999999 UTC)",
        30827, 12, 31, 23, 59, 59, 999, 9999,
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
  fprintf(out, "  \"format\": \"filetime\",\n");
  fprintf(out, "  \"dfdatetime_class\": \"Filetime\",\n");
  fprintf(out, "  \"precision\": \"100ns\",\n");
  fprintf(out, "  \"epoch\": \"1601-01-01T00:00:00Z\",\n");
  fprintf(out, "  \"generator\": {\n");
  fprintf(out, "    \"name\": \"filetime_generator\",\n");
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
    SYSTEMTIME st;
    memset(&st, 0, sizeof(st));
    st.wYear = tc->year;
    st.wMonth = tc->month;
    st.wDay = tc->day;
    st.wHour = tc->hour;
    st.wMinute = tc->minute;
    st.wSecond = tc->second;
    st.wMilliseconds = tc->millisecond;

    FILETIME ft;
    if (!SystemTimeToFileTime(&st, &ft)) {
      fprintf(stderr, "SystemTimeToFileTime failed for %s (err=%lu)\n",
              tc->identifier, (unsigned long)GetLastError());
      continue;
    }

    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    uli.QuadPart += tc->sub_millisecond_100ns;
    ft.dwLowDateTime = uli.LowPart;
    ft.dwHighDateTime = uli.HighPart;

    SYSTEMTIME rt;
    if (!FileTimeToSystemTime(&ft, &rt)) {
      fprintf(stderr, "FileTimeToSystemTime failed for %s (err=%lu)\n",
              tc->identifier, (unsigned long)GetLastError());
      continue;
    }

    uint64_t val = (uint64_t)uli.QuadPart;
    char bytes_le_hex[17];
    for (int b = 0; b < 8; b++) {
      snprintf(bytes_le_hex + (b * 2), 3, "%02x", (unsigned int)((val >> (b * 8)) & 0xFF));
    }

    uint32_t total_100ns = ((uint32_t)tc->millisecond * 10000U) + tc->sub_millisecond_100ns;
    uint32_t rt_100ns = (uint32_t)(val % 10000000ULL);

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
    fprintf(out, "        \"hundred_nanoseconds\": %" PRIu32 ",\n", total_100ns);
    fprintf(out, "        \"iso8601\": \"%04u-%02u-%02uT%02u:%02u:%02u.%07" PRIu32 "+00:00\"\n",
            (unsigned)tc->year, (unsigned)tc->month, (unsigned)tc->day,
            (unsigned)tc->hour, (unsigned)tc->minute, (unsigned)tc->second,
            total_100ns);
    fprintf(out, "      },\n");
    fprintf(out, "      \"encoded\": {\n");
    fprintf(out, "        \"timestamp\": %" PRIu64 ",\n", val);
    fprintf(out, "        \"dwLowDateTime\": %lu,\n", (unsigned long)ft.dwLowDateTime);
    fprintf(out, "        \"dwHighDateTime\": %lu,\n", (unsigned long)ft.dwHighDateTime);
    fprintf(out, "        \"bytes_le_hex\": \"%s\"\n", bytes_le_hex);
    fprintf(out, "      },\n");
    fprintf(out, "      \"roundtrip\": {\n");
    fprintf(out, "        \"year\": %u,\n", (unsigned)rt.wYear);
    fprintf(out, "        \"month\": %u,\n", (unsigned)rt.wMonth);
    fprintf(out, "        \"day_of_week\": %u,\n", (unsigned)rt.wDayOfWeek);
    fprintf(out, "        \"day\": %u,\n", (unsigned)rt.wDay);
    fprintf(out, "        \"hour\": %u,\n", (unsigned)rt.wHour);
    fprintf(out, "        \"minute\": %u,\n", (unsigned)rt.wMinute);
    fprintf(out, "        \"second\": %u,\n", (unsigned)rt.wSecond);
    fprintf(out, "        \"millisecond\": %u,\n", (unsigned)rt.wMilliseconds);
    fprintf(out, "        \"iso8601\": \"%04u-%02u-%02uT%02u:%02u:%02u.%07" PRIu32 "+00:00\"\n",
            (unsigned)rt.wYear, (unsigned)rt.wMonth, (unsigned)rt.wDay,
            (unsigned)rt.wHour, (unsigned)rt.wMinute, (unsigned)rt.wSecond,
            rt_100ns);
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
