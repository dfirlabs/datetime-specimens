/*
 * Apple Cocoa / CoreFoundation timestamp test vector generator.
 *
 * Uses Apple Foundation NSDate / NSCalendar and CoreFoundation CFAbsoluteTime
 * reference implementations to generate 64-bit (double) and 32-bit (float)
 * Cocoa timestamp test vectors.
 *
 * Build (macOS):
 *   clang -Wall -Wextra -O2 -fobjc-arc -framework Foundation -framework CoreFoundation \
 *     -o cocoa_time_generator cocoa_time_generator.m
 */

#import <CoreFoundation/CoreFoundation.h>
#import <Foundation/Foundation.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>

typedef struct {
  const char *identifier;
  const char *description;
  NSInteger year;
  NSInteger month;
  NSInteger day;
  NSInteger hour;
  NSInteger minute;
  NSInteger second;
  NSInteger microsecond;
} test_case_t;

static const test_case_t TEST_CASES[] = {
    {
        "non_leap_year_1900",
        "Day after Feb 28 in non-leap century year 1900",
        1900, 3, 1, 0, 0, 0, 0,
    },
    {
        "hfs_epoch",
        "Classic Mac / HFS epoch (1904-01-01 00:00:00.000000 UTC)",
        1904, 1, 1, 0, 0, 0, 0,
    },
    {
        "posix_epoch",
        "POSIX epoch: -978307200.0 (1970-01-01 00:00:00.000000 UTC)",
        1970, 1, 1, 0, 0, 0, 0,
    },
    {
        "leap_day_2000",
        "Leap day before Cocoa epoch (2000-02-29 12:34:56.000000 UTC)",
        2000, 2, 29, 12, 34, 56, 0,
    },
    {
        "pre_epoch_non_binary_fraction",
        "Negative Cocoa timestamp with non-dyadic fraction (2000-12-31 23:59:58.123456 UTC)",
        2000, 12, 31, 23, 59, 58, 123456,
    },
    {
        "pre_epoch_one_second",
        "One second before Cocoa epoch: -1.0 (2000-12-31 23:59:59.000000 UTC)",
        2000, 12, 31, 23, 59, 59, 0,
    },
    {
        "pre_epoch_quarter_second",
        "Quarter second before Cocoa epoch: -0.25 (2000-12-31 23:59:59.750000 UTC)",
        2000, 12, 31, 23, 59, 59, 750000,
    },
    {
        "pre_epoch_one_microsecond",
        "One microsecond before Cocoa epoch: -0.000001 (2000-12-31 23:59:59.999999 UTC)",
        2000, 12, 31, 23, 59, 59, 999999,
    },
    {
        "cocoa_epoch",
        "Cocoa / CoreFoundation epoch (2001-01-01 00:00:00.000000 UTC)",
        2001, 1, 1, 0, 0, 0, 0,
    },
    {
        "post_epoch_one_microsecond",
        "One microsecond after Cocoa epoch: +0.000001 (2001-01-01 00:00:00.000001 UTC)",
        2001, 1, 1, 0, 0, 0, 1,
    },
    {
        "day_after_epoch",
        "One day after Cocoa epoch (2001-01-02 00:00:00.000000 UTC)",
        2001, 1, 2, 0, 0, 0, 0,
    },
    {
        "typical_timestamp_whole",
        "Typical Cocoa timestamp from dfdatetime tests (2013-07-08 21:30:45.000000 UTC)",
        2013, 7, 8, 21, 30, 45, 0,
    },
    {
        "typical_timestamp_fractional",
        "Typical Cocoa timestamp with exact binary fraction (2013-07-08 21:30:45.546875 UTC)",
        2013, 7, 8, 21, 30, 45, 546875,
    },
    {
        "leap_day_2024",
        "Leap day in 2024 (2024-02-29 23:59:59.500000 UTC)",
        2024, 2, 29, 23, 59, 59, 500000,
    },
    {
        "float32_precision_loss",
        "Modern timestamp illustrating 32-bit float quantization vs exact 64-bit double",
        2025, 6, 15, 12, 34, 57, 0,
    },
    {
        "y2038_boundary",
        "Signed 32-bit POSIX max (2038-01-19 03:14:07.000000 UTC)",
        2038, 1, 19, 3, 14, 7, 0,
    },
    {
        "non_leap_year_2100",
        "Day after Feb 28 in non-leap century year 2100",
        2100, 3, 1, 0, 0, 0, 0,
    },
    {
        "max_4digit_year",
        "End of year 9999 (9999-12-31 23:59:59.000000 UTC)",
        9999, 12, 31, 23, 59, 59, 0,
    },
};

int main(int argc, char **argv) {
  @autoreleasepool {
    NSCalendar *calendar = [[NSCalendar alloc] initWithCalendarIdentifier:NSCalendarIdentifierGregorian];
    calendar.timeZone = [NSTimeZone timeZoneForSecondsFromGMT:0];

    NSProcessInfo *procInfo = [NSProcessInfo processInfo];
    struct utsname uts;
    NSString *platform = @"Darwin";
    if (uname(&uts) == 0) {
      platform = [NSString stringWithFormat:@"%s/%s", uts.sysname, uts.machine];
    }

    NSMutableArray *vectors = [NSMutableArray array];
    size_t count = sizeof(TEST_CASES) / sizeof(TEST_CASES[0]);
    for (size_t i = 0; i < count; i++) {
      const test_case_t *tc = &TEST_CASES[i];

      NSDateComponents *comps = [[NSDateComponents alloc] init];
      comps.year = tc->year;
      comps.month = tc->month;
      comps.day = tc->day;
      comps.hour = tc->hour;
      comps.minute = tc->minute;
      comps.second = tc->second;
      comps.nanosecond = tc->microsecond * 1000;

      NSDate *date = [calendar dateFromComponents:comps];
      NSTimeInterval interval = [date timeIntervalSinceReferenceDate];
      double dval = (double)interval;
      float fval = (float)interval;

      uint64_t bits64 = 0;
      memcpy(&bits64, &dval, sizeof(bits64));
      uint32_t bits32 = 0;
      memcpy(&bits32, &fval, sizeof(bits32));

      char le64[17];
      for (int b = 0; b < 8; b++) {
        snprintf(le64 + (b * 2), 3, "%02x", (unsigned int)((bits64 >> (b * 8)) & 0xFF));
      }

      NSDate *rtDate = [NSDate dateWithTimeIntervalSinceReferenceDate:interval];
      NSCalendarUnit units = NSCalendarUnitYear | NSCalendarUnitMonth | NSCalendarUnitDay |
                             NSCalendarUnitHour | NSCalendarUnitMinute | NSCalendarUnitSecond |
                             NSCalendarUnitNanosecond;
      NSDateComponents *rt = [calendar components:units fromDate:rtDate];
      long rtMicros = (long)((rt.nanosecond + 500) / 1000);
      if (rtMicros >= 1000000) {
        rtMicros = 999999;
      }

      NSString *inIso = [NSString stringWithFormat:@"%04ld-%02ld-%02ldT%02ld:%02ld:%02ld.%06ld+00:00",
          (long)tc->year, (long)tc->month, (long)tc->day,
          (long)tc->hour, (long)tc->minute, (long)tc->second, (long)tc->microsecond];
      NSString *rtIso = [NSString stringWithFormat:@"%04ld-%02ld-%02ldT%02ld:%02ld:%02ld.%06ld+00:00",
          (long)rt.year, (long)rt.month, (long)rt.day,
          (long)rt.hour, (long)rt.minute, (long)rt.second, rtMicros];

      [vectors addObject:@{
        @"identifier": [NSString stringWithUTF8String:tc->identifier],
        @"description": [NSString stringWithUTF8String:tc->description],
        @"input": @{
          @"year": @(tc->year),
          @"month": @(tc->month),
          @"day": @(tc->day),
          @"hour": @(tc->hour),
          @"minute": @(tc->minute),
          @"second": @(tc->second),
          @"microsecond": @(tc->microsecond),
          @"iso8601": inIso,
        },
        @"encoded": @{
          @"timestamp": @(dval),
          @"timestamp_float32": @(fval),
          @"ieee754_uint64_hex": [NSString stringWithFormat:@"0x%016" PRIx64, bits64],
          @"ieee754_uint32_hex": [NSString stringWithFormat:@"0x%08" PRIx32, bits32],
          @"bytes_le_hex": [NSString stringWithUTF8String:le64],
        },
        @"roundtrip": @{
          @"iso8601": rtIso,
        },
      }];
    }

    NSDictionary *specimen = @{
      @"schema_version": @1,
      @"format": @"cocoa_time",
      @"dfdatetime_class": @"CocoaTime",
      @"precision": @"1s",
      @"epoch": @"2001-01-01T00:00:00Z",
      @"generator": @{
        @"name": @"cocoa_time_generator",
        @"language": @"objective-c",
        @"reference_implementation": @"Apple Foundation NSDate / NSCalendar (timeIntervalSinceReferenceDate)",
        @"reference_version": [NSString stringWithFormat:@"macOS %@", procInfo.operatingSystemVersionString],
        @"platform": platform,
      },
      @"vectors": vectors,
    };

    NSError *error = nil;
    NSJSONWritingOptions opts = NSJSONWritingPrettyPrinted | NSJSONWritingSortedKeys;
    NSData *jsonData = [NSJSONSerialization dataWithJSONObject:specimen options:opts error:&error];
    if (!jsonData) {
      fprintf(stderr, "NSJSONSerialization failed: %s\n", error.localizedDescription.UTF8String);
      return 1;
    }

    NSMutableData *outData = [jsonData mutableCopy];
    [outData appendBytes:"\n" length:1];

    if (argc > 1) {
      NSString *path = [NSString stringWithUTF8String:argv[1]];
      NSString *parentDir = [path stringByDeletingLastPathComponent];
      if (parentDir.length > 0) {
        if (![[NSFileManager defaultManager] createDirectoryAtPath:parentDir
                                       withIntermediateDirectories:YES
                                                        attributes:nil
                                                             error:&error]) {
          fprintf(stderr, "Failed to create directory %s: %s\n",
                  parentDir.UTF8String, error.localizedDescription.UTF8String);
          return 1;
        }
      }
      if (![outData writeToFile:path atomically:YES]) {
        fprintf(stderr, "Failed to write %s\n", argv[1]);
        return 1;
      }
    } else {
      fwrite(outData.bytes, 1, outData.length, stdout);
    }
  }
  return 0;
}
