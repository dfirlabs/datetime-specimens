/*
 * POSIX timestamp test vector generator.
 *
 * Uses the POSIX/glibc <time.h> reference functions (timegm, gmtime_r,
 * struct timeval, struct timespec) to generate test vectors for PosixTime,
 * PosixTimeInMilliseconds, PosixTimeInMicroseconds, and PosixTimeInNanoseconds.
 */

#define _GNU_SOURCE
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/utsname.h>
#include <time.h>

#ifdef __GLIBC__
#include <gnu/libc-version.h>
#endif

typedef struct {
  const char *identifier;
  const char *description;
  int year;
  int month;
  int day;
  int hour;
  int minute;
  int second;
  int32_t nanosecond;
} test_case_t;

static const test_case_t TEST_CASES[] = {
    {
        "year_0001",
        "Proleptic Gregorian year 1 (0001-01-01 00:00:00 UTC)",
        1, 1, 1, 0, 0, 0, 0,
    },
    {
        "filetime_epoch",
        "Windows FILETIME epoch (1601-01-01 00:00:00 UTC)",
        1601, 1, 1, 0, 0, 0, 0,
    },
    {
        "int64_ns_min",
        "Minimum signed 64-bit nanosecond timestamp (-9223372036854775808)",
        1677, 9, 21, 0, 12, 43, 145224192,
    },
    {
        "non_leap_year_1900_feb28",
        "End of Feb 28 in non-leap century year 1900",
        1900, 2, 28, 23, 59, 59, 999999999,
    },
    {
        "non_leap_year_1900_mar01",
        "Day after Feb 28 in non-leap century year 1900",
        1900, 3, 1, 0, 0, 0, 0,
    },
    {
        "int32_min_minus_one",
        "One second below signed 32-bit POSIX minimum (-2147483649)",
        1901, 12, 13, 20, 45, 51, 0,
    },
    {
        "int32_min",
        "Minimum signed 32-bit POSIX timestamp (1901-12-13 20:45:52 UTC)",
        1901, 12, 13, 20, 45, 52, 0,
    },
    {
        "pre_epoch_fractional",
        "Pre-epoch timestamp with non-dyadic fractional seconds",
        1969, 12, 31, 23, 59, 58, 123456789,
    },
    {
        "pre_epoch_one_second",
        "One second before POSIX epoch (1969-12-31 23:59:59 UTC)",
        1969, 12, 31, 23, 59, 59, 0,
    },
    {
        "pre_epoch_one_ns_past_second",
        "1969-12-31 23:59:59.000000001 UTC (tests negative sub-second truncation vs floor)",
        1969, 12, 31, 23, 59, 59, 1,
    },
    {
        "pre_epoch_quarter_second",
        "Quarter second before POSIX epoch (1969-12-31 23:59:59.750000000 UTC)",
        1969, 12, 31, 23, 59, 59, 750000000,
    },
    {
        "pre_epoch_subsecond",
        "One nanosecond before POSIX epoch (1969-12-31 23:59:59.999999999 UTC)",
        1969, 12, 31, 23, 59, 59, 999999999,
    },
    {
        "posix_epoch",
        "POSIX epoch (1970-01-01 00:00:00 UTC)",
        1970, 1, 1, 0, 0, 0, 0,
    },
    {
        "post_epoch_one_nanosecond",
        "One nanosecond after POSIX epoch (1970-01-01 00:00:00.000000001 UTC)",
        1970, 1, 1, 0, 0, 0, 1,
    },
    {
        "leap_day_2000",
        "Leap day in century year divisible by 400 (2000-02-29)",
        2000, 2, 29, 12, 34, 56, 789012345,
    },
    {
        "typical_timestamp",
        "Typical modern timestamp with sub-second precision",
        2010, 8, 12, 21, 6, 31, 546875000,
    },
    {
        "leap_day_2024",
        "Leap day in 2024 with nanosecond precision",
        2024, 2, 29, 23, 59, 59, 987654321,
    },
    {
        "int32_max",
        "Maximum signed 32-bit POSIX timestamp / Y2038 boundary (2038-01-19 03:14:07 UTC)",
        2038, 1, 19, 3, 14, 7, 0,
    },
    {
        "int32_overflow",
        "One second past signed 32-bit POSIX maximum (2038-01-19 03:14:08 UTC)",
        2038, 1, 19, 3, 14, 8, 0,
    },
    {
        "non_leap_year_2100_feb28",
        "End of Feb 28 in non-leap century year 2100",
        2100, 2, 28, 23, 59, 59, 999999999,
    },
    {
        "non_leap_year_2100_mar01",
        "Day after Feb 28 in non-leap century year 2100",
        2100, 3, 1, 0, 0, 0, 0,
    },
    {
        "uint32_max",
        "Maximum unsigned 32-bit POSIX timestamp (2106-02-07 06:28:15 UTC)",
        2106, 2, 7, 6, 28, 15, 0,
    },
    {
        "uint32_overflow",
        "One second past unsigned 32-bit POSIX maximum (2106-02-07 06:28:16 UTC)",
        2106, 2, 7, 6, 28, 16, 0,
    },
    {
        "int64_ns_max",
        "Maximum signed 64-bit nanosecond timestamp (9223372036854775807)",
        2262, 4, 11, 23, 47, 16, 854775807,
    },
    {
        "leap_day_2400",
        "Leap day in century year divisible by 400 (2400-02-29)",
        2400, 2, 29, 12, 0, 0, 0,
    },
    {
        "max_4digit_year",
        "End of year 9999 (9999-12-31 23:59:59.999999999 UTC)",
        9999, 12, 31, 23, 59, 59, 999999999,
    },
    {
        "year_10000",
        "First 5-digit year (10000-01-01 00:00:00 UTC)",
        10000, 1, 1, 0, 0, 0, 0,
    },
};

static int format_int128(__int128 value, char *buffer, size_t buffer_size) {
  char digits[64];
  size_t pos = 0;
  int negative = 0;
  unsigned __int128 abs_val;

  if (value < 0) {
    negative = 1;
    abs_val = (unsigned __int128)(-(value + 1)) + 1;
  } else {
    abs_val = (unsigned __int128)value;
  }

  if (abs_val == 0) {
    digits[pos++] = '0';
  } else {
    while (abs_val > 0 && pos < sizeof(digits) - 1) {
      digits[pos++] = (char)('0' + (abs_val % 10));
      abs_val /= 10;
    }
  }

  size_t needed = pos + (negative ? 1 : 0) + 1;
  if (needed > buffer_size) {
    return -1;
  }

  size_t out = 0;
  if (negative) {
    buffer[out++] = '-';
  }
  while (pos > 0) {
    buffer[out++] = digits[--pos];
  }
  buffer[out] = '\0';
  return 0;
}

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
  char platform[256] = "posix";
  if (uname(&uts) == 0) {
    snprintf(platform, sizeof(platform), "%s/%s", uts.sysname, uts.machine);
  }

  char libc_ver[128] = "POSIX libc";
#ifdef __GLIBC__
  snprintf(libc_ver, sizeof(libc_ver), "glibc %s", gnu_get_libc_version());
#endif

  fprintf(out, "{\n");
  fprintf(out, "  \"schema_version\": 1,\n");
  fprintf(out, "  \"format\": \"posix_time\",\n");
  fprintf(out, "  \"dfdatetime_classes\": [\n");
  fprintf(out, "    \"PosixTime\",\n");
  fprintf(out, "    \"PosixTimeInMilliseconds\",\n");
  fprintf(out, "    \"PosixTimeInMicroseconds\",\n");
  fprintf(out, "    \"PosixTimeInNanoseconds\"\n");
  fprintf(out, "  ],\n");
  fprintf(out, "  \"epoch\": \"1970-01-01T00:00:00Z\",\n");
  fprintf(out, "  \"generator\": {\n");
  fprintf(out, "    \"name\": \"posix_time_generator\",\n");
  fprintf(out, "    \"language\": \"c\",\n");
  fprintf(out, "    \"reference_implementation\": \"POSIX/glibc timegm, gmtime_r, struct timeval, struct timespec\",\n");
  fprintf(out, "    \"reference_version\": \"%s\",\n", libc_ver);
  fprintf(out, "    \"platform\": \"%s\"\n", platform);
  fprintf(out, "  },\n");
  fprintf(out, "  \"vectors\": [\n");

  size_t count = sizeof(TEST_CASES) / sizeof(TEST_CASES[0]);
  for (size_t i = 0; i < count; i++) {
    const test_case_t *tc = &TEST_CASES[i];

    struct tm tm_in;
    memset(&tm_in, 0, sizeof(tm_in));
    tm_in.tm_year = tc->year - 1900;
    tm_in.tm_mon = tc->month - 1;
    tm_in.tm_mday = tc->day;
    tm_in.tm_hour = tc->hour;
    tm_in.tm_min = tc->minute;
    tm_in.tm_sec = tc->second;

    time_t secs = timegm(&tm_in);

    struct timespec ts;
    ts.tv_sec = secs;
    ts.tv_nsec = tc->nanosecond;

    struct timeval tv;
    tv.tv_sec = secs;
    tv.tv_usec = tc->nanosecond / 1000;

    int32_t ms_part = tc->nanosecond / 1000000;
    int32_t us_part = (int32_t)tv.tv_usec;

    __int128 total_ms = ((__int128)secs * 1000) + ms_part;
    __int128 total_us = ((__int128)secs * 1000000) + us_part;
    __int128 total_ns = ((__int128)secs * 1000000000) + ts.tv_nsec;

    char ms_str[64], us_str[64], ns_str[64];
    format_int128(total_ms, ms_str, sizeof(ms_str));
    format_int128(total_us, us_str, sizeof(us_str));
    format_int128(total_ns, ns_str, sizeof(ns_str));

    struct tm tm_rt;
    gmtime_r(&secs, &tm_rt);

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
    fprintf(out, "        \"nanosecond\": %" PRId32 ",\n", tc->nanosecond);
    fprintf(out, "        \"iso8601\": \"%04d-%02d-%02dT%02d:%02d:%02d.%09" PRId32 "+00:00\"\n",
            tc->year, tc->month, tc->day, tc->hour, tc->minute, tc->second,
            tc->nanosecond);
    fprintf(out, "      },\n");
    fprintf(out, "      \"encoded\": {\n");
    fprintf(out, "        \"seconds\": %" PRId64 ",\n", (int64_t)secs);
    fprintf(out, "        \"milliseconds\": %s,\n", ms_str);
    fprintf(out, "        \"microseconds\": %s,\n", us_str);
    fprintf(out, "        \"nanoseconds\": %s,\n", ns_str);
    fprintf(out, "        \"timespec\": {\n");
    fprintf(out, "          \"tv_sec\": %" PRId64 ",\n", (int64_t)ts.tv_sec);
    fprintf(out, "          \"tv_nsec\": %" PRId64 "\n", (int64_t)ts.tv_nsec);
    fprintf(out, "        },\n");
    fprintf(out, "        \"timeval\": {\n");
    fprintf(out, "          \"tv_sec\": %" PRId64 ",\n", (int64_t)tv.tv_sec);
    fprintf(out, "          \"tv_usec\": %" PRId64 "\n", (int64_t)tv.tv_usec);
    fprintf(out, "        }\n");
    fprintf(out, "      },\n");
    fprintf(out, "      \"roundtrip\": {\n");
    fprintf(out, "        \"year\": %d,\n", tm_rt.tm_year + 1900);
    fprintf(out, "        \"month\": %d,\n", tm_rt.tm_mon + 1);
    fprintf(out, "        \"day\": %d,\n", tm_rt.tm_mday);
    fprintf(out, "        \"hour\": %d,\n", tm_rt.tm_hour);
    fprintf(out, "        \"minute\": %d,\n", tm_rt.tm_min);
    fprintf(out, "        \"second\": %d,\n", tm_rt.tm_sec);
    fprintf(out, "        \"iso8601\": \"%04d-%02d-%02dT%02d:%02d:%02d+00:00\"\n",
            tm_rt.tm_year + 1900, tm_rt.tm_mon + 1, tm_rt.tm_mday,
            tm_rt.tm_hour, tm_rt.tm_min, tm_rt.tm_sec);
    fprintf(out, "      }\n");
    fprintf(out, "    }%s\n", (i + 1 < count) ? "," : "");
  }

  fprintf(out, "  ]\n");
  fprintf(out, "}\n");

  if (out != stdout) {
    fclose(out);
  }
  return 0;
}
