/*
 * FAT / DOS date time and FAT timestamp (10ms) test vector generator.
 *
 * Uses the Win32 SystemTimeToFileTime, FileTimeToDosDateTime, and
 * DosDateTimeToFileTime reference APIs to generate FATDateTime (32-bit packed
 * date + 2-second time) and FATTimestamp (10-millisecond intervals since
 * 1980-01-01 00:00:00) test vectors.
 *
 * Build (MSVC):
 *   cl /W4 /O2 fat_date_time_generator.c
 * Build (MinGW):
 *   gcc -Wall -Wextra -O2 -o fat_date_time_generator.exe fat_date_time_generator.c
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
        "fat_epoch",
        "FAT date time epoch (1980-01-01 00:00:00)",
        1980, 1, 1, 0, 0, 0, 0,
    },
    {
        "fat_timestamp_10ms_min",
        "Smallest non-zero FATTimestamp (10ms after FAT epoch)",
        1980, 1, 1, 0, 0, 0, 10,
    },
    {
        "day_after_epoch",
        "One day after FAT epoch (1980-01-02 00:00:00)",
        1980, 1, 2, 0, 0, 0, 0,
    },
    {
        "leap_day_2000",
        "Leap day in year 2000 (2000-02-29 12:34:56)",
        2000, 2, 29, 12, 34, 56, 0,
    },
    {
        "typical_even_seconds",
        "Typical FAT date time with even seconds (2010-08-12 21:06:32)",
        2010, 8, 12, 21, 6, 32, 0,
    },
    {
        "odd_seconds_rounding",
        "Odd seconds demonstrating Win32 FileTimeToDosDateTime rounding (2010-08-12 21:06:31)",
        2010, 8, 12, 21, 6, 31, 0,
    },
    {
        "odd_second_end_of_minute",
        "Second 59 demonstrating Win32 FileTimeToDosDateTime minute rollover (2020-06-15 12:34:59)",
        2020, 6, 15, 12, 34, 59, 0,
    },
    {
        "odd_second_end_of_year",
        "Year-end second 59 demonstrating Win32 FileTimeToDosDateTime year rollover (2020-12-31 23:59:59)",
        2020, 12, 31, 23, 59, 59, 0,
    },
    {
        "fat_timestamp_10ms",
        "Timestamp with 10ms resolution for FATTimestamp (2021-07-09 22:11:30.240)",
        2021, 7, 9, 22, 11, 30, 240,
    },
    {
        "fat_timestamp_max_sub2s",
        "Maximum 10ms CrtTimeTenth sub-2-second offset (1990ms past even second)",
        2021, 7, 9, 22, 11, 31, 990,
    },
    {
        "leap_day_2024",
        "Leap day in 2024 (2024-02-29 23:59:58)",
        2024, 2, 29, 23, 59, 58, 0,
    },
    {
        "y2038_even_before",
        "Even second just before Y2038 boundary (2038-01-19 03:14:06)",
        2038, 1, 19, 3, 14, 6, 0,
    },
    {
        "y2038_even_after",
        "Even second just after Y2038 boundary (2038-01-19 03:14:08)",
        2038, 1, 19, 3, 14, 8, 0,
    },
    {
        "leap_day_2080",
        "Leap day in 2080 (2080-02-29 00:00:00)",
        2080, 2, 29, 0, 0, 0, 0,
    },
    {
        "max_dos_2099",
        "Upper bound often used for DOS date/time (2099-12-31 23:59:58)",
        2099, 12, 31, 23, 59, 58, 0,
    },
    {
        "non_leap_year_2100_feb28",
        "End of Feb 28 in non-leap century year 2100",
        2100, 2, 28, 23, 59, 58, 0,
    },
    {
        "non_leap_year_2100_mar01",
        "Day after Feb 28 in non-leap century year 2100 (within FAT 1980-2107 range)",
        2100, 3, 1, 0, 0, 0, 0,
    },
    {
        "max_fat_2107",
        "Maximum 7-bit year FAT date time (2107-12-31 23:59:58)",
        2107, 12, 31, 23, 59, 58, 0,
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

  /* Compute FILETIME for 1980-01-01 00:00:00 for FATTimestamp (10ms). */
  SYSTEMTIME st_epoch;
  memset(&st_epoch, 0, sizeof(st_epoch));
  st_epoch.wYear = 1980;
  st_epoch.wMonth = 1;
  st_epoch.wDay = 1;
  FILETIME ft_epoch;
  SystemTimeToFileTime(&st_epoch, &ft_epoch);
  ULARGE_INTEGER uli_epoch;
  uli_epoch.LowPart = ft_epoch.dwLowDateTime;
  uli_epoch.HighPart = ft_epoch.dwHighDateTime;

  fprintf(out, "{\n");
  fprintf(out, "  \"schema_version\": 1,\n");
  fprintf(out, "  \"format\": \"fat_date_time\",\n");
  fprintf(out, "  \"dfdatetime_classes\": [\n");
  fprintf(out, "    \"FATDateTime\",\n");
  fprintf(out, "    \"FATTimestamp\"\n");
  fprintf(out, "  ],\n");
  fprintf(out, "  \"epoch\": \"1980-01-01T00:00:00Z\",\n");
  fprintf(out, "  \"generator\": {\n");
  fprintf(out, "    \"name\": \"fat_date_time_generator\",\n");
  fprintf(out, "    \"language\": \"c\",\n");
  fprintf(out, "    \"reference_implementation\": \"Win32 SystemTimeToFileTime / FileTimeToDosDateTime / DosDateTimeToFileTime\",\n");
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
      fprintf(stderr, "SystemTimeToFileTime failed for %s\n", tc->identifier);
      continue;
    }

    WORD fat_date = 0;
    WORD fat_time = 0;
    if (!FileTimeToDosDateTime(&ft, &fat_date, &fat_time)) {
      fprintf(stderr, "FileTimeToDosDateTime failed for %s (err=%lu)\n",
              tc->identifier, (unsigned long)GetLastError());
      continue;
    }

    uint32_t fat_date_time = ((uint32_t)fat_time << 16) | (uint32_t)fat_date;

    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    uint64_t fat_timestamp_10ms = (uli.QuadPart - uli_epoch.QuadPart) / 100000ULL;

    FILETIME rt_ft;
    SYSTEMTIME rt_st;
    if (!DosDateTimeToFileTime(fat_date, fat_time, &rt_ft) ||
        !FileTimeToSystemTime(&rt_ft, &rt_st)) {
      fprintf(stderr, "DosDateTimeToFileTime roundtrip failed for %s\n", tc->identifier);
      continue;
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
    fprintf(out, "        \"fat_date_time\": %" PRIu32 ",\n", fat_date_time);
    fprintf(out, "        \"fat_date_time_hex\": \"0x%08" PRIx32 "\",\n", fat_date_time);
    fprintf(out, "        \"fat_date\": %u,\n", (unsigned)fat_date);
    fprintf(out, "        \"fat_time\": %u,\n", (unsigned)fat_time);
    fprintf(out, "        \"fat_timestamp_10ms\": %" PRIu64 "\n", fat_timestamp_10ms);
    fprintf(out, "      },\n");
    fprintf(out, "      \"roundtrip\": {\n");
    fprintf(out, "        \"fat_date_time_iso8601\": \"%04u-%02u-%02uT%02u:%02u:%02u+00:00\"\n",
            (unsigned)rt_st.wYear, (unsigned)rt_st.wMonth, (unsigned)rt_st.wDay,
            (unsigned)rt_st.wHour, (unsigned)rt_st.wMinute, (unsigned)rt_st.wSecond);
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
