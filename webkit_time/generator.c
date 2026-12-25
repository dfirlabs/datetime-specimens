/*
 * WebKit / Chromium base::Time timestamp test vector generator.
 *
 * Implements Chromium's base::Time::FromUTCExploded / FromDeltaSinceWindowsEpoch
 * conversion logic using the OS reference time conversion API:
 *   - On Windows: SystemTimeToFileTime / FileTimeToSystemTime (matching
 *     chromium/src/base/time/time_win.cc)
 *   - On POSIX: timegm / gmtime_r + kTimeTToMicrosecondsOffset (11644473600000000LL,
 *     matching chromium/src/base/time/time_exploded_posix.cc)
 */

#ifndef _WIN32
#define _GNU_SOURCE
#endif

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <errno.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#ifdef __GLIBC__
#include <gnu/libc-version.h>
#endif
#endif

/* Exact constant from chromium/src/base/time/time.h */
static const int64_t kTimeTToMicrosecondsOffset = INT64_C(11644473600000000);
static const int64_t kMicrosecondsPerSecond = INT64_C(1000000);

typedef struct {
  const char *identifier;
  const char *description;
  int year;
  int month;
  int day;
  int hour;
  int minute;
  int second;
  int32_t microsecond;
} test_case_t;

static const test_case_t TEST_CASES[] = {
    {
        "pre_epoch_year_0001",
        "Proleptic Gregorian year 1 (negative WebKit timestamp)",
        1, 1, 1, 0, 0, 0, 0,
    },
    {
        "pre_epoch_1600",
        "Year 1600 before WebKit epoch (1600-01-01 00:00:00.000000 UTC)",
        1600, 1, 1, 0, 0, 0, 0,
    },
    {
        "pre_epoch_one_us_past_second",
        "1600-12-31 23:59:59.000001 UTC (-999999, negative modulo edge case)",
        1600, 12, 31, 23, 59, 59, 1,
    },
    {
        "pre_epoch_one_microsecond",
        "One microsecond before WebKit epoch (1600-12-31 23:59:59.999999 UTC)",
        1600, 12, 31, 23, 59, 59, 999999,
    },
    {
        "webkit_epoch",
        "WebKit / Windows epoch (1601-01-01 00:00:00.000000 UTC)",
        1601, 1, 1, 0, 0, 0, 0,
    },
    {
        "one_microsecond_after_epoch",
        "One microsecond after WebKit epoch (+1)",
        1601, 1, 1, 0, 0, 0, 1,
    },
    {
        "day_after_epoch",
        "One day after WebKit epoch (1601-01-02 00:00:00.000000 UTC)",
        1601, 1, 2, 0, 0, 0, 0,
    },
    {
        "non_leap_year_1900_feb28",
        "End of Feb 28 in non-leap century year 1900",
        1900, 2, 28, 23, 59, 59, 999999,
    },
    {
        "non_leap_year_1900_mar01",
        "Day after Feb 28 in non-leap century year 1900",
        1900, 3, 1, 0, 0, 0, 0,
    },
    {
        "pre_posix_epoch_one_us",
        "One microsecond before POSIX epoch (1969-12-31 23:59:59.999999 UTC)",
        1969, 12, 31, 23, 59, 59, 999999,
    },
    {
        "posix_epoch",
        "POSIX epoch (1970-01-01 00:00:00.000000 UTC)",
        1970, 1, 1, 0, 0, 0, 0,
    },
    {
        "leap_day_2000",
        "Leap day in year 2000 (2000-02-29 12:34:56.789012 UTC)",
        2000, 2, 29, 12, 34, 56, 789012,
    },
    {
        "typical_timestamp",
        "Typical Chrome/WebKit timestamp (2013-07-08 21:30:45.546875 UTC)",
        2013, 7, 8, 21, 30, 45, 546875,
    },
    {
        "leap_day_2024",
        "Leap day in 2024 (2024-02-29 23:59:59.999999 UTC)",
        2024, 2, 29, 23, 59, 59, 999999,
    },
    {
        "y2038_boundary",
        "Signed 32-bit POSIX max (2038-01-19 03:14:07.000000 UTC)",
        2038, 1, 19, 3, 14, 7, 0,
    },
    {
        "y2038_overflow",
        "One second past signed 32-bit POSIX max (2038-01-19 03:14:08.000000 UTC)",
        2038, 1, 19, 3, 14, 8, 0,
    },
    {
        "non_leap_year_2100",
        "Day after Feb 28 in non-leap century year 2100",
        2100, 3, 1, 0, 0, 0, 0,
    },
    {
        "max_4digit_year",
        "End of year 9999 (9999-12-31 23:59:59.999999 UTC)",
        9999, 12, 31, 23, 59, 59, 999999,
    },
    {
        "year_10000",
        "First 5-digit year (10000-01-01 00:00:00.000000 UTC)",
        10000, 1, 1, 0, 0, 0, 0,
    },
};

static int encode_webkit(const test_case_t *tc, int64_t *out_us) {
#ifdef _WIN32
  if (tc->year >= 1601) {
    SYSTEMTIME st;
    memset(&st, 0, sizeof(st));
    st.wYear = (WORD)tc->year;
    st.wMonth = (WORD)tc->month;
    st.wDay = (WORD)tc->day;
    st.wHour = (WORD)tc->hour;
    st.wMinute = (WORD)tc->minute;
    st.wSecond = (WORD)tc->second;
    st.wMilliseconds = (WORD)(tc->microsecond / 1000);
    FILETIME ft;
    if (!SystemTimeToFileTime(&st, &ft)) {
      return -1;
    }
    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    *out_us = (int64_t)(uli.QuadPart / 10ULL) + (tc->microsecond % 1000);
    return 0;
  }
  return -1;
#else
  struct tm tm_in;
  memset(&tm_in, 0, sizeof(tm_in));
  tm_in.tm_year = tc->year - 1900;
  tm_in.tm_mon = tc->month - 1;
  tm_in.tm_mday = tc->day;
  tm_in.tm_hour = tc->hour;
  tm_in.tm_min = tc->minute;
  tm_in.tm_sec = tc->second;
  time_t secs = timegm(&tm_in);
  *out_us = ((int64_t)secs * kMicrosecondsPerSecond) + kTimeTToMicrosecondsOffset + tc->microsecond;
  return 0;
#endif
}

static int decode_webkit(int64_t us, int *year, int *month, int *day,
                         int *hour, int *minute, int *second, int32_t *microsecond) {
#ifdef _WIN32
  if (us < 0) {
    return -1;
  }
  ULARGE_INTEGER uli;
  uli.QuadPart = (ULONGLONG)us * 10ULL;
  FILETIME ft;
  ft.dwLowDateTime = uli.LowPart;
  ft.dwHighDateTime = uli.HighPart;
  SYSTEMTIME st;
  if (!FileTimeToSystemTime(&ft, &st)) {
    return -1;
  }
  *year = st.wYear;
  *month = st.wMonth;
  *day = st.wDay;
  *hour = st.wHour;
  *minute = st.wMinute;
  *second = st.wSecond;
  *microsecond = (int32_t)(us % kMicrosecondsPerSecond);
  return 0;
#else
  int64_t posix_us = us - kTimeTToMicrosecondsOffset;
  int64_t secs = posix_us / kMicrosecondsPerSecond;
  int64_t rem = posix_us % kMicrosecondsPerSecond;
  if (rem < 0) {
    rem += kMicrosecondsPerSecond;
    secs -= 1;
  }
  time_t t = (time_t)secs;
  struct tm tm_rt;
  if (!gmtime_r(&t, &tm_rt)) {
    return -1;
  }
  *year = tm_rt.tm_year + 1900;
  *month = tm_rt.tm_mon + 1;
  *day = tm_rt.tm_mday;
  *hour = tm_rt.tm_hour;
  *minute = tm_rt.tm_min;
  *second = tm_rt.tm_sec;
  *microsecond = (int32_t)rem;
  return 0;
#endif
}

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
#ifdef _WIN32
      if (!(strlen(buf) == 2 && buf[1] == ':')) {
        if (!CreateDirectoryA(buf, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
          return -1;
        }
      }
#else
      if (mkdir(buf, 0755) != 0 && errno != EEXIST) {
        return -1;
      }
#endif
      *p = sep;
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

  char platform[256] = "unknown";
  char ref_ver[128] = "Chromium base::Time compatible";
#ifdef _WIN32
  snprintf(platform, sizeof(platform), "windows");
  snprintf(ref_ver, sizeof(ref_ver), "Win32 SystemTimeToFileTime (Chromium base/time/time_win.cc)");
#else
  struct utsname uts;
  if (uname(&uts) == 0) {
    snprintf(platform, sizeof(platform), "%s/%s", uts.sysname, uts.machine);
  }
#ifdef __GLIBC__
  snprintf(ref_ver, sizeof(ref_ver), "glibc %s (Chromium base/time/time_exploded_posix.cc)",
           gnu_get_libc_version());
#endif
#endif

  fprintf(out, "{\n");
  fprintf(out, "  \"schema_version\": 1,\n");
  fprintf(out, "  \"format\": \"webkit_time\",\n");
  fprintf(out, "  \"dfdatetime_class\": \"WebKitTime\",\n");
  fprintf(out, "  \"precision\": \"1us\",\n");
  fprintf(out, "  \"epoch\": \"1601-01-01T00:00:00Z\",\n");
  fprintf(out, "  \"generator\": {\n");
  fprintf(out, "    \"name\": \"webkit_time_generator\",\n");
  fprintf(out, "    \"language\": \"c\",\n");
  fprintf(out, "    \"reference_implementation\": \"Chromium base::Time (kTimeTToMicrosecondsOffset + timegm / SystemTimeToFileTime)\",\n");
  fprintf(out, "    \"reference_version\": \"%s\",\n", ref_ver);
  fprintf(out, "    \"platform\": \"%s\"\n", platform);
  fprintf(out, "  },\n");
  fprintf(out, "  \"vectors\": [\n");

  size_t count = sizeof(TEST_CASES) / sizeof(TEST_CASES[0]);
  int first = 1;
  for (size_t i = 0; i < count; i++) {
    const test_case_t *tc = &TEST_CASES[i];
    int64_t encoded = 0;
    if (encode_webkit(tc, &encoded) != 0) {
      continue;
    }

    int rt_y, rt_m, rt_d, rt_H, rt_M, rt_S;
    int32_t rt_us;
    if (decode_webkit(encoded, &rt_y, &rt_m, &rt_d, &rt_H, &rt_M, &rt_S, &rt_us) != 0) {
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
    fprintf(out, "        \"year\": %d,\n", tc->year);
    fprintf(out, "        \"month\": %d,\n", tc->month);
    fprintf(out, "        \"day\": %d,\n", tc->day);
    fprintf(out, "        \"hour\": %d,\n", tc->hour);
    fprintf(out, "        \"minute\": %d,\n", tc->minute);
    fprintf(out, "        \"second\": %d,\n", tc->second);
    fprintf(out, "        \"microsecond\": %" PRId32 ",\n", tc->microsecond);
    fprintf(out, "        \"iso8601\": \"%04d-%02d-%02dT%02d:%02d:%02d.%06" PRId32 "+00:00\"\n",
            tc->year, tc->month, tc->day, tc->hour, tc->minute, tc->second, tc->microsecond);
    fprintf(out, "      },\n");
    uint64_t raw = (uint64_t)encoded;
    char bytes_le_hex[17];
    for (int b = 0; b < 8; b++) {
      snprintf(bytes_le_hex + (b * 2), 3, "%02x", (unsigned int)((raw >> (b * 8)) & 0xFF));
    }

    fprintf(out, "      \"encoded\": {\n");
    fprintf(out, "        \"timestamp\": %" PRId64 ",\n", encoded);
    fprintf(out, "        \"bytes_le_hex\": \"%s\"\n", bytes_le_hex);
    fprintf(out, "      },\n");
    fprintf(out, "      \"roundtrip\": {\n");
    fprintf(out, "        \"iso8601\": \"%04d-%02d-%02dT%02d:%02d:%02d.%06" PRId32 "+00:00\"\n",
            rt_y, rt_m, rt_d, rt_H, rt_M, rt_S, rt_us);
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
