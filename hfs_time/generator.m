/*
 * Apple HFS / HFS+ timestamp test vector generator.
 *
 * Uses Apple CoreFoundation kCFAbsoluteTimeIntervalSince1904 and Foundation
 * NSDate / NSCalendar reference implementations to generate unsigned 32-bit
 * HFS/HFS+ timestamps (seconds since 1904-01-01 00:00:00).
 *
 * Build (macOS):
 *   clang -Wall -Wextra -O2 -fobjc-arc -framework Foundation -framework CoreFoundation \
 *     -o hfs_time_generator hfs_time_generator.m
 */

#import <CoreFoundation/CoreFoundation.h>
#import <Foundation/Foundation.h>
#include <inttypes.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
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
} test_case_t;

static const test_case_t TEST_CASES[] = {
    {
        "hfs_epoch",
        "HFS / Classic Mac OS epoch (1904-01-01 00:00:00)",
        1904, 1, 1, 0, 0, 0,
    },
    {
        "one_second_after_epoch",
        "One second after HFS epoch (timestamp = 1)",
        1904, 1, 1, 0, 0, 1,
    },
    {
        "day_after_epoch",
        "One day after HFS epoch (1904-01-02 00:00:00)",
        1904, 1, 2, 0, 0, 0,
    },
    {
        "leap_day_1904",
        "Leap day in 1904 (1904-02-29 12:00:00)",
        1904, 2, 29, 12, 0, 0,
    },
    {
        "pre_posix_epoch_one_second",
        "One second before POSIX epoch in HFS time (2082844799)",
        1969, 12, 31, 23, 59, 59,
    },
    {
        "posix_epoch",
        "POSIX epoch in HFS time: 2082844800 (1970-01-01 00:00:00)",
        1970, 1, 1, 0, 0, 0,
    },
    {
        "hfs_int32_max",
        "Maximum signed 32-bit HFS value: 2147483647 (0x7fffffff, 1972-01-20 03:14:07)",
        1972, 1, 20, 3, 14, 7,
    },
    {
        "hfs_int32_overflow",
        "First HFS value with sign bit set: 2147483648 (0x80000000, 1972-01-20 03:14:08)",
        1972, 1, 20, 3, 14, 8,
    },
    {
        "leap_day_2000",
        "Leap day in year 2000 (2000-02-29 12:34:56)",
        2000, 2, 29, 12, 34, 56,
    },
    {
        "cocoa_epoch",
        "Cocoa epoch in HFS time: 3061152000 (2001-01-01 00:00:00)",
        2001, 1, 1, 0, 0, 0,
    },
    {
        "typical_timestamp",
        "Typical HFS+ timestamp from dfdatetime tests (2013-07-08 21:30:45)",
        2013, 7, 8, 21, 30, 45,
    },
    {
        "leap_day_2024",
        "Leap day in 2024 (2024-02-29 23:59:59)",
        2024, 2, 29, 23, 59, 59,
    },
    {
        "y2038_boundary",
        "Signed 32-bit POSIX max (2038-01-19 03:14:07)",
        2038, 1, 19, 3, 14, 7,
    },
    {
        "y2038_overflow",
        "One second past signed 32-bit POSIX max (2038-01-19 03:14:08)",
        2038, 1, 19, 3, 14, 8,
    },
    {
        "hfs_uint32_max_minus_one",
        "One second before unsigned 32-bit HFS max: 4294967294 (2040-02-06 06:28:14)",
        2040, 2, 6, 6, 28, 14,
    },
    {
        "hfs_uint32_max",
        "Maximum unsigned 32-bit HFS timestamp: 4294967295 (2040-02-06 06:28:15)",
        2040, 2, 6, 6, 28, 15,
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

      NSDate *date = [calendar dateFromComponents:comps];
      CFAbsoluteTime cfTime = [date timeIntervalSinceReferenceDate];
      double hfsSeconds = round(cfTime + kCFAbsoluteTimeIntervalSince1904);
      uint32_t hfsTs = (uint32_t)hfsSeconds;

      CFAbsoluteTime rtCfTime = (CFAbsoluteTime)hfsTs - kCFAbsoluteTimeIntervalSince1904;
      NSDate *rtDate = [NSDate dateWithTimeIntervalSinceReferenceDate:rtCfTime];
      NSCalendarUnit units = NSCalendarUnitYear | NSCalendarUnitMonth | NSCalendarUnitDay |
                             NSCalendarUnitHour | NSCalendarUnitMinute | NSCalendarUnitSecond;
      NSDateComponents *rt = [calendar components:units fromDate:rtDate];

      NSString *inIso = [NSString stringWithFormat:@"%04ld-%02ld-%02ldT%02ld:%02ld:%02ld+00:00",
          (long)tc->year, (long)tc->month, (long)tc->day,
          (long)tc->hour, (long)tc->minute, (long)tc->second];
      NSString *rtIso = [NSString stringWithFormat:@"%04ld-%02ld-%02ldT%02ld:%02ld:%02ld+00:00",
          (long)rt.year, (long)rt.month, (long)rt.day,
          (long)rt.hour, (long)rt.minute, (long)rt.second];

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
          @"iso8601": inIso,
        },
        @"encoded": @{
          @"timestamp": @(hfsTs),
          @"bytes_be_hex": [NSString stringWithFormat:@"%08" PRIx32, hfsTs],
        },
        @"roundtrip": @{
          @"iso8601": rtIso,
        },
      }];
    }

    NSDictionary *specimen = @{
      @"schema_version": @1,
      @"format": @"hfs_time",
      @"dfdatetime_class": @"HFSTime",
      @"precision": @"1s",
      @"epoch": @"1904-01-01T00:00:00Z",
      @"generator": @{
        @"name": @"hfs_time_generator",
        @"language": @"objective-c",
        @"reference_implementation": @"Apple CoreFoundation kCFAbsoluteTimeIntervalSince1904 + NSDate / NSCalendar",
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
