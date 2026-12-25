/*
 * OLE Automation date (VT_DATE / DATE) test vector generator.
 *
 * Uses the Win32 OLE Automation SystemTimeToVariantTime and
 * VariantTimeToSystemTime reference APIs (oleaut32.dll).
 *
 * Build (MSVC):
 *   cl /W4 /O2 ole_automation_date_generator.c oleaut32.lib
 * Build (MinGW):
 *   gcc -Wall -Wextra -O2 -o ole_automation_date_generator.exe ole_automation_date_generator.c -loleaut32
 */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <oleauto.h>

typedef struct {
  const char *identifier;
  const char *description;
  WORD year;
  WORD month;
  WORD day;
  WORD hour;
  WORD minute;
  WORD second;
} test_case_t;

static const test_case_t TEST_CASES[] = {
    {
        "min_variant_date",
        "Minimum Win32 VariantTime date (0100-01-01 00:00:00)",
        100, 1, 1, 0, 0, 0,
    },
    {
        "min_variant_date_235959",
        "End of minimum Win32 VariantTime date (largest negative magnitude)",
        100, 1, 1, 23, 59, 59,
    },
    {
        "filetime_epoch",
        "Windows FILETIME epoch in OLE Automation date (-109205.0)",
        1601, 1, 1, 0, 0, 0,
    },
    {
        "pre_epoch_1899_12_18_noon",
        "Negative OLE date -12.5 (1899-12-18 12:00:00)",
        1899, 12, 18, 12, 0, 0,
    },
    {
        "pre_epoch_1899_12_29_midnight",
        "One day before epoch: -1.0 (1899-12-29 00:00:00)",
        1899, 12, 29, 0, 0, 0,
    },
    {
        "pre_epoch_1899_12_29_000001",
        "One second after -1.0 goes more negative (-1.00001157...)",
        1899, 12, 29, 0, 0, 1,
    },
    {
        "pre_epoch_1899_12_29_0600",
        "Negative OLE date with fractional time: -1.25 (1899-12-29 06:00:00)",
        1899, 12, 29, 6, 0, 0,
    },
    {
        "pre_epoch_1899_12_29_1800",
        "Negative OLE date with fractional time: -1.75 (1899-12-29 18:00:00)",
        1899, 12, 29, 18, 0, 0,
    },
    {
        "pre_epoch_1899_12_29_235959",
        "One second before OLE epoch: -1.99998842... (OLE discontinuity across 0.0)",
        1899, 12, 29, 23, 59, 59,
    },
    {
        "ole_epoch",
        "OLE Automation date epoch: 0.0 (1899-12-30 00:00:00)",
        1899, 12, 30, 0, 0, 0,
    },
    {
        "ole_epoch_000001",
        "One second after OLE epoch (+0.00001157...)",
        1899, 12, 30, 0, 0, 1,
    },
    {
        "ole_epoch_0600",
        "Quarter day after OLE epoch: 0.25 (1899-12-30 06:00:00)",
        1899, 12, 30, 6, 0, 0,
    },
    {
        "ole_epoch_235959",
        "Last second of OLE epoch day (+0.99998842...)",
        1899, 12, 30, 23, 59, 59,
    },
    {
        "day_after_epoch",
        "One day after OLE epoch: 1.0 (1899-12-31 00:00:00)",
        1899, 12, 31, 0, 0, 0,
    },
    {
        "year_1900_start",
        "1900-01-01 00:00:00 (2.0)",
        1900, 1, 1, 0, 0, 0,
    },
    {
        "non_leap_year_1900_feb28",
        "End of Feb 28 in non-leap year 1900 (just before 61.0)",
        1900, 2, 28, 23, 59, 59,
    },
    {
        "non_leap_year_1900_mar01",
        "1900-03-01 00:00:00 (61.0, confirming 1900 is not a leap year in OLE)",
        1900, 3, 1, 0, 0, 0,
    },
    {
        "posix_epoch",
        "POSIX epoch: 25569.0 (1970-01-01 00:00:00)",
        1970, 1, 1, 0, 0, 0,
    },
    {
        "leap_day_2000",
        "Leap day in year 2000 (2000-02-29 12:34:56)",
        2000, 2, 29, 12, 34, 56,
    },
    {
        "typical_timestamp",
        "Typical OLE Automation date from dfdatetime tests (2017-11-05 11:32:00)",
        2017, 11, 5, 11, 32, 0,
    },
    {
        "leap_day_2024",
        "Leap day in 2024 (2024-02-29 23:59:59)",
        2024, 2, 29, 23, 59, 59,
    },
    {
        "non_leap_year_2100",
        "Day after Feb 28 in non-leap century year 2100",
        2100, 3, 1, 0, 0, 0,
    },
    {
        "max_variant_date",
        "Maximum Win32 VariantTime date (9999-12-31 23:59:59)",
        9999, 12, 31, 23, 59, 59,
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
  fprintf(out, "  \"format\": \"ole_automation_date\",\n");
  fprintf(out, "  \"dfdatetime_class\": \"OLEAutomationDate\",\n");
  fprintf(out, "  \"precision\": \"1s\",\n");
  fprintf(out, "  \"epoch\": \"1899-12-30T00:00:00Z\",\n");
  fprintf(out, "  \"generator\": {\n");
  fprintf(out, "    \"name\": \"ole_automation_date_generator\",\n");
  fprintf(out, "    \"language\": \"c\",\n");
  fprintf(out, "    \"reference_implementation\": \"Win32 OLE Automation SystemTimeToVariantTime / VariantTimeToSystemTime (oleaut32)\",\n");
  fprintf(out, "    \"reference_version\": \"Win32 oleaut32\",\n");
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

    double vtime = 0.0;
    if (!SystemTimeToVariantTime(&st, &vtime)) {
      fprintf(stderr, "SystemTimeToVariantTime failed for %s\n", tc->identifier);
      continue;
    }

    SYSTEMTIME rt;
    memset(&rt, 0, sizeof(rt));
    if (!VariantTimeToSystemTime(vtime, &rt)) {
      fprintf(stderr, "VariantTimeToSystemTime failed for %s\n", tc->identifier);
      continue;
    }

    uint64_t ieee754_bits = 0;
    memcpy(&ieee754_bits, &vtime, sizeof(ieee754_bits));
    char bytes_le_hex[17];
    for (int b = 0; b < 8; b++) {
      snprintf(bytes_le_hex + (b * 2), 3, "%02x",
               (unsigned int)((ieee754_bits >> (b * 8)) & 0xFF));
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
    fprintf(out, "        \"iso8601\": \"%04u-%02u-%02uT%02u:%02u:%02u+00:00\"\n",
            (unsigned)tc->year, (unsigned)tc->month, (unsigned)tc->day,
            (unsigned)tc->hour, (unsigned)tc->minute, (unsigned)tc->second);
    fprintf(out, "      },\n");
    fprintf(out, "      \"encoded\": {\n");
    fprintf(out, "        \"timestamp\": %.17g,\n", vtime);
    fprintf(out, "        \"ieee754_uint64_hex\": \"0x%016" PRIx64 "\",\n", ieee754_bits);
    fprintf(out, "        \"bytes_le_hex\": \"%s\"\n", bytes_le_hex);
    fprintf(out, "      },\n");
    fprintf(out, "      \"roundtrip\": {\n");
    fprintf(out, "        \"iso8601\": \"%04u-%02u-%02uT%02u:%02u:%02u+00:00\"\n",
            (unsigned)rt.wYear, (unsigned)rt.wMonth, (unsigned)rt.wDay,
            (unsigned)rt.wHour, (unsigned)rt.wMinute, (unsigned)rt.wSecond);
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
