/*
 * Apple File System (APFS) timestamp test vector generator.
 *
 * Designed to run on macOS (on an APFS volume): creates a temporary file on
 * APFS, applies timestamps via utimensat(2), reads back the stored APFS
 * nanosecond timestamp via stat(2) (st_mtimespec), and converts the
 * timespec into the signed 64-bit APFS nanosecond integer.
 *
 * Build (macOS):
 *   clang -Wall -Wextra -O2 -std=c11 -o apfs_time_generator apfs_time_generator.c
 */

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>

#ifdef __APPLE__
#include <sys/mount.h>
#include <sys/param.h>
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
        "apfs_min_int64",
        "Minimum signed 64-bit nanosecond APFS timestamp (1677-09-21 00:12:43.145224192 UTC)",
        1677, 9, 21, 0, 12, 43, 145224192,
    },
    {
        "apfs_min_int64_plus_one",
        "INT64_MIN + 1 nanosecond (1677-09-21 00:12:43.145224193 UTC)",
        1677, 9, 21, 0, 12, 43, 145224193,
    },
    {
        "non_leap_year_1900",
        "Day after Feb 28 in non-leap century year 1900",
        1900, 3, 1, 0, 0, 0, 0,
    },
    {
        "int32_min_seconds",
        "Signed 32-bit POSIX minimum in APFS nanoseconds (1901-12-13 20:45:52 UTC)",
        1901, 12, 13, 20, 45, 52, 0,
    },
    {
        "pre_epoch_one_second",
        "One second before APFS/POSIX epoch (-1000000000)",
        1969, 12, 31, 23, 59, 59, 0,
    },
    {
        "pre_epoch_one_ns_past_second",
        "1969-12-31 23:59:59.000000001 UTC (-999999999, negative modulo edge case)",
        1969, 12, 31, 23, 59, 59, 1,
    },
    {
        "pre_epoch_one_nanosecond",
        "One nanosecond before POSIX/APFS epoch (1969-12-31 23:59:59.999999999 UTC)",
        1969, 12, 31, 23, 59, 59, 999999999,
    },
    {
        "apfs_epoch",
        "APFS / POSIX epoch (1970-01-01 00:00:00.000000000 UTC)",
        1970, 1, 1, 0, 0, 0, 0,
    },
    {
        "post_epoch_one_nanosecond",
        "One nanosecond after APFS/POSIX epoch (+1)",
        1970, 1, 1, 0, 0, 0, 1,
    },
    {
        "leap_day_2000",
        "Leap day in year 2000 with nanosecond precision",
        2000, 2, 29, 12, 34, 56, 789012345,
    },
    {
        "typical_timestamp",
        "Typical APFS inode timestamp with nanosecond precision",
        2019, 10, 7, 17, 0, 0, 123456789,
    },
    {
        "leap_day_2024",
        "Leap day in 2024 with maximum nanosecond fraction",
        2024, 2, 29, 23, 59, 59, 999999999,
    },
    {
        "y2038_boundary",
        "Signed 32-bit POSIX max (2038-01-19 03:14:07.000000000 UTC)",
        2038, 1, 19, 3, 14, 7, 0,
    },
    {
        "y2038_overflow",
        "One second past signed 32-bit POSIX max (2038-01-19 03:14:08.000000000 UTC)",
        2038, 1, 19, 3, 14, 8, 0,
    },
    {
        "non_leap_year_2100",
        "Day after Feb 28 in non-leap century year 2100",
        2100, 3, 1, 0, 0, 0, 0,
    },
    {
        "apfs_max_int64_minus_one",
        "INT64_MAX - 1 nanosecond (2262-04-11 23:47:16.854775806 UTC)",
        2262, 4, 11, 23, 47, 16, 854775806,
    },
    {
        "apfs_max_int64",
        "Maximum signed 64-bit nanosecond APFS timestamp (2262-04-11 23:47:16.854775807 UTC)",
        2262, 4, 11, 23, 47, 16, 854775807,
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

  const char *tmpdir = getenv("TMPDIR");
  if (!tmpdir || tmpdir[0] == '\0') {
    tmpdir = "/tmp";
  }

  char tmpl[512];
  snprintf(tmpl, sizeof(tmpl), "%s/apfs_specimen_XXXXXX", tmpdir);
  int fd = mkstemp(tmpl);
  if (fd < 0) {
    perror("mkstemp");
    if (out != stdout) {
      fclose(out);
    }
    return 1;
  }
  close(fd);

  char fstype[64] = "unknown";
#ifdef __APPLE__
  struct statfs sfs;
  if (statfs(tmpl, &sfs) == 0) {
    snprintf(fstype, sizeof(fstype), "%s", sfs.f_fstypename);
  }
#endif

  struct utsname uts;
  char platform[256] = "darwin";
  char ref_ver[256] = "macOS APFS";
  if (uname(&uts) == 0) {
    snprintf(platform, sizeof(platform), "%s/%s", uts.sysname, uts.machine);
    snprintf(ref_ver, sizeof(ref_ver), "%s %s (filesystem: %s)",
             uts.sysname, uts.release, fstype);
  }

  fprintf(out, "{\n");
  fprintf(out, "  \"schema_version\": 1,\n");
  fprintf(out, "  \"format\": \"apfs_time\",\n");
  fprintf(out, "  \"dfdatetime_class\": \"APFSTime\",\n");
  fprintf(out, "  \"precision\": \"1ns\",\n");
  fprintf(out, "  \"epoch\": \"1970-01-01T00:00:00Z\",\n");
  fprintf(out, "  \"generator\": {\n");
  fprintf(out, "    \"name\": \"apfs_time_generator\",\n");
  fprintf(out, "    \"language\": \"c\",\n");
  fprintf(out, "    \"reference_implementation\": \"macOS APFS utimensat(2) / stat(2) st_mtimespec\",\n");
  fprintf(out, "    \"reference_version\": \"%s\",\n", ref_ver);
  fprintf(out, "    \"platform\": \"%s\"\n", platform);
  fprintf(out, "  },\n");
  fprintf(out, "  \"vectors\": [\n");

  size_t count = sizeof(TEST_CASES) / sizeof(TEST_CASES[0]);
  int first = 1;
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

    struct timespec times[2];
    times[0].tv_sec = secs;
    times[0].tv_nsec = tc->nanosecond;
    times[1].tv_sec = secs;
    times[1].tv_nsec = tc->nanosecond;

    if (utimensat(AT_FDCWD, tmpl, times, 0) != 0) {
      fprintf(stderr, "utimensat skipped %s: %s\n", tc->identifier, strerror(errno));
      continue;
    }

    struct stat st;
    if (stat(tmpl, &st) != 0) {
      fprintf(stderr, "stat failed for %s: %s\n", tc->identifier, strerror(errno));
      continue;
    }

#ifdef __APPLE__
    struct timespec mtime = st.st_mtimespec;
#else
    struct timespec mtime = st.st_mtim;
#endif

    __int128 ns128 = ((__int128)mtime.tv_sec * 1000000000) + mtime.tv_nsec;
    int64_t apfs_ns = (int64_t)ns128;

    uint64_t raw = (uint64_t)apfs_ns;
    char bytes_le_hex[17];
    for (int b = 0; b < 8; b++) {
      snprintf(bytes_le_hex + (b * 2), 3, "%02x",
               (unsigned int)((raw >> (b * 8)) & 0xFF));
    }

    struct tm tm_rt;
    gmtime_r(&mtime.tv_sec, &tm_rt);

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
    fprintf(out, "        \"nanosecond\": %" PRId32 ",\n", tc->nanosecond);
    fprintf(out, "        \"iso8601\": \"%04d-%02d-%02dT%02d:%02d:%02d.%09" PRId32 "+00:00\"\n",
            tc->year, tc->month, tc->day, tc->hour, tc->minute, tc->second,
            tc->nanosecond);
    fprintf(out, "      },\n");
    fprintf(out, "      \"encoded\": {\n");
    fprintf(out, "        \"timestamp\": %" PRId64 ",\n", apfs_ns);
    fprintf(out, "        \"bytes_le_hex\": \"%s\"\n", bytes_le_hex);
    fprintf(out, "      },\n");
    fprintf(out, "      \"roundtrip\": {\n");
    fprintf(out, "        \"tv_sec\": %" PRId64 ",\n", (int64_t)mtime.tv_sec);
    fprintf(out, "        \"tv_nsec\": %" PRId64 ",\n", (int64_t)mtime.tv_nsec);
    fprintf(out, "        \"iso8601\": \"%04d-%02d-%02dT%02d:%02d:%02d.%09" PRId64 "+00:00\"\n",
            tm_rt.tm_year + 1900, tm_rt.tm_mon + 1, tm_rt.tm_mday,
            tm_rt.tm_hour, tm_rt.tm_min, tm_rt.tm_sec, (int64_t)mtime.tv_nsec);
    fprintf(out, "      }\n");
    fprintf(out, "    }");
  }

  fprintf(out, "\n  ]\n");
  fprintf(out, "}\n");

  unlink(tmpl);
  if (out != stdout) {
    fclose(out);
  }
  return 0;
}
