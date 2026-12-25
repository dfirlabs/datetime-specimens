{
  Delphi / Free Pascal TDateTime test vector generator.

  Uses the Object Pascal RTL SysUtils / DateUtils (EncodeDateTime,
  DecodeDateTime) reference implementations to generate Delphi TDateTime
  IEEE 754 double test vectors.

  Build (Free Pascal):
    fpc -O2 delphi_date_time_generator.pas
}
program DelphiDateTimeGenerator;

{$mode objfpc}{$H+}

uses
  SysUtils,
  DateUtils;

type
  TTestCase = record
    Identifier: string;
    Description: string;
    Year: Word;
    Month: Word;
    Day: Word;
    Hour: Word;
    Minute: Word;
    Second: Word;
    Millisecond: Word;
  end;

const
  TEST_CASES: array[0..21] of TTestCase = (
    (Identifier: 'min_delphi_date'; Description: 'Minimum Delphi TDateTime (0001-01-01 00:00:00.000)';
     Year: 1; Month: 1; Day: 1; Hour: 0; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'min_delphi_date_235959_999'; Description: 'End of minimum Delphi date (largest negative magnitude -693593.999999988...)';
     Year: 1; Month: 1; Day: 1; Hour: 23; Minute: 59; Second: 59; Millisecond: 999),
    (Identifier: 'filetime_epoch'; Description: 'Windows FILETIME epoch in Delphi TDateTime (-109205.0)';
     Year: 1601; Month: 1; Day: 1; Hour: 0; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'pre_epoch_1899_12_18_noon'; Description: 'Negative TDateTime -12.5 (1899-12-18 12:00:00.000)';
     Year: 1899; Month: 12; Day: 18; Hour: 12; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'pre_epoch_1899_12_29_midnight'; Description: 'One day before epoch: -1.0 (1899-12-29 00:00:00.000)';
     Year: 1899; Month: 12; Day: 29; Hour: 0; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'pre_epoch_1899_12_29_000000_001'; Description: 'One millisecond after -1.0 goes more negative';
     Year: 1899; Month: 12; Day: 29; Hour: 0; Minute: 0; Second: 0; Millisecond: 1),
    (Identifier: 'pre_epoch_1899_12_29_0600'; Description: 'Negative TDateTime with fractional time: -1.25 (1899-12-29 06:00:00.000)';
     Year: 1899; Month: 12; Day: 29; Hour: 6; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'pre_epoch_1899_12_29_1800'; Description: 'Negative TDateTime with fractional time: -1.75 (1899-12-29 18:00:00.000)';
     Year: 1899; Month: 12; Day: 29; Hour: 18; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'pre_epoch_1899_12_29_235959_999'; Description: 'One millisecond before epoch: -1.999999988... (discontinuity across 0.0)';
     Year: 1899; Month: 12; Day: 29; Hour: 23; Minute: 59; Second: 59; Millisecond: 999),
    (Identifier: 'delphi_epoch'; Description: 'Delphi TDateTime epoch: 0.0 (1899-12-30 00:00:00.000)';
     Year: 1899; Month: 12; Day: 30; Hour: 0; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'delphi_epoch_plus_1ms'; Description: 'One millisecond after Delphi epoch';
     Year: 1899; Month: 12; Day: 30; Hour: 0; Minute: 0; Second: 0; Millisecond: 1),
    (Identifier: 'delphi_epoch_0600'; Description: 'Quarter day after epoch: 0.25 (1899-12-30 06:00:00.000)';
     Year: 1899; Month: 12; Day: 30; Hour: 6; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'day_after_epoch'; Description: 'One day after epoch: 1.0 (1899-12-31 00:00:00.000)';
     Year: 1899; Month: 12; Day: 31; Hour: 0; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'non_leap_year_1900_feb28'; Description: 'End of Feb 28 in non-leap century year 1900';
     Year: 1900; Month: 2; Day: 28; Hour: 23; Minute: 59; Second: 59; Millisecond: 999),
    (Identifier: 'non_leap_year_1900_mar01'; Description: '1900-03-01 00:00:00.000 (non-leap century year)';
     Year: 1900; Month: 3; Day: 1; Hour: 0; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'posix_epoch'; Description: 'POSIX epoch: 25569.0 (1970-01-01 00:00:00.000)';
     Year: 1970; Month: 1; Day: 1; Hour: 0; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'leap_day_2000'; Description: 'Leap day in year 2000 (2000-02-29 12:34:56.789)';
     Year: 2000; Month: 2; Day: 29; Hour: 12; Minute: 34; Second: 56; Millisecond: 789),
    (Identifier: 'typical_timestamp'; Description: 'Typical Delphi TDateTime from dfdatetime tests (2013-06-18 19:50:00.000)';
     Year: 2013; Month: 6; Day: 18; Hour: 19; Minute: 50; Second: 0; Millisecond: 0),
    (Identifier: 'typical_timestamp_ms'; Description: 'Typical Delphi TDateTime with milliseconds (2013-06-18 19:50:00.554)';
     Year: 2013; Month: 6; Day: 18; Hour: 19; Minute: 50; Second: 0; Millisecond: 554),
    (Identifier: 'leap_day_2024'; Description: 'Leap day in 2024 (2024-02-29 23:59:59.999)';
     Year: 2024; Month: 2; Day: 29; Hour: 23; Minute: 59; Second: 59; Millisecond: 999),
    (Identifier: 'non_leap_year_2100'; Description: 'Day after Feb 28 in non-leap century year 2100';
     Year: 2100; Month: 3; Day: 1; Hour: 0; Minute: 0; Second: 0; Millisecond: 0),
    (Identifier: 'max_delphi_date'; Description: 'Maximum Delphi TDateTime (9999-12-31 23:59:59.999)';
     Year: 9999; Month: 12; Day: 31; Hour: 23; Minute: 59; Second: 59; Millisecond: 999)
  );

function DoubleToLeHex(Value: Double): string;
var
  Bytes: array[0..7] of Byte absolute Value;
  I: Integer;
begin
  Result := '';
  for I := 0 to 7 do
    Result := Result + LowerCase(IntToHex(Bytes[I], 2));
end;

function DoubleToUInt64Hex(Value: Double): string;
var
  Bits: QWord absolute Value;
begin
  Result := '0x' + LowerCase(IntToHex(Bits, 16));
end;

var
  OutFile: TextFile;
  UseFile: Boolean;
  OutDir: string;
  FS: TFormatSettings;
  I: Integer;
  TC: TTestCase;
  DT: TDateTime;
  RtY, RtM, RtD, RtH, RtMin, RtS, RtMs: Word;
  Comma: string;
begin
  FS := DefaultFormatSettings;
  FS.DecimalSeparator := '.';

  UseFile := ParamCount >= 1;
  if UseFile then
  begin
    OutDir := ExtractFilePath(ExpandFileName(ParamStr(1)));
    if (OutDir <> '') and not DirectoryExists(OutDir) then
      ForceDirectories(OutDir);
    AssignFile(OutFile, ParamStr(1));
    Rewrite(OutFile);
  end;

  if UseFile then
  begin
    WriteLn(OutFile, '{');
    WriteLn(OutFile, '  "schema_version": 1,');
    WriteLn(OutFile, '  "format": "delphi_date_time",');
    WriteLn(OutFile, '  "dfdatetime_class": "DelphiDateTime",');
    WriteLn(OutFile, '  "precision": "1ms",');
    WriteLn(OutFile, '  "epoch": "1899-12-30T00:00:00Z",');
    WriteLn(OutFile, '  "generator": {');
    WriteLn(OutFile, '    "name": "delphi_date_time_generator",');
    WriteLn(OutFile, '    "language": "pascal",');
    WriteLn(OutFile, '    "reference_implementation": "Object Pascal / Free Pascal RTL DateUtils.EncodeDateTime / DecodeDateTime",');
    WriteLn(OutFile, '    "reference_version": "FPC ' + {$I %FPCVERSION%} + '",');
    WriteLn(OutFile, '    "platform": "' + {$I %FPCTARGETOS%} + '/' + {$I %FPCTARGETCPU%} + '"');
    WriteLn(OutFile, '  },');
    WriteLn(OutFile, '  "vectors": [');
  end
  else
  begin
    WriteLn('{');
    WriteLn('  "schema_version": 1,');
    WriteLn('  "format": "delphi_date_time",');
    WriteLn('  "dfdatetime_class": "DelphiDateTime",');
    WriteLn('  "precision": "1ms",');
    WriteLn('  "epoch": "1899-12-30T00:00:00Z",');
    WriteLn('  "generator": {');
    WriteLn('    "name": "delphi_date_time_generator",');
    WriteLn('    "language": "pascal",');
    WriteLn('    "reference_implementation": "Object Pascal / Free Pascal RTL DateUtils.EncodeDateTime / DecodeDateTime",');
    WriteLn('    "reference_version": "FPC ' + {$I %FPCVERSION%} + '",');
    WriteLn('    "platform": "' + {$I %FPCTARGETOS%} + '/' + {$I %FPCTARGETCPU%} + '"');
    WriteLn('  },');
    WriteLn('  "vectors": [');
  end;

  for I := Low(TEST_CASES) to High(TEST_CASES) do
  begin
    TC := TEST_CASES[I];
    DT := EncodeDateTime(TC.Year, TC.Month, TC.Day, TC.Hour, TC.Minute, TC.Second, TC.Millisecond);
    DecodeDateTime(DT, RtY, RtM, RtD, RtH, RtMin, RtS, RtMs);

    if I < High(TEST_CASES) then
      Comma := ','
    else
      Comma := '';

    if UseFile then
    begin
      WriteLn(OutFile, '    {');
      WriteLn(OutFile, '      "identifier": "' + TC.Identifier + '",');
      WriteLn(OutFile, '      "description": "' + TC.Description + '",');
      WriteLn(OutFile, '      "input": {');
      WriteLn(OutFile, Format('        "year": %d,', [TC.Year]));
      WriteLn(OutFile, Format('        "month": %d,', [TC.Month]));
      WriteLn(OutFile, Format('        "day": %d,', [TC.Day]));
      WriteLn(OutFile, Format('        "hour": %d,', [TC.Hour]));
      WriteLn(OutFile, Format('        "minute": %d,', [TC.Minute]));
      WriteLn(OutFile, Format('        "second": %d,', [TC.Second]));
      WriteLn(OutFile, Format('        "millisecond": %d,', [TC.Millisecond]));
      WriteLn(OutFile, Format('        "iso8601": "%.4d-%.2d-%.2dT%.2d:%.2d:%.2d.%.3d+00:00"',
        [TC.Year, TC.Month, TC.Day, TC.Hour, TC.Minute, TC.Second, TC.Millisecond]));
      WriteLn(OutFile, '      },');
      WriteLn(OutFile, '      "encoded": {');
      WriteLn(OutFile, '        "timestamp": ' + FormatFloat('0.#################', DT, FS) + ',');
      WriteLn(OutFile, '        "ieee754_uint64_hex": "' + DoubleToUInt64Hex(DT) + '",');
      WriteLn(OutFile, '        "bytes_le_hex": "' + DoubleToLeHex(DT) + '"');
      WriteLn(OutFile, '      },');
      WriteLn(OutFile, '      "roundtrip": {');
      WriteLn(OutFile, Format('        "iso8601": "%.4d-%.2d-%.2dT%.2d:%.2d:%.2d.%.3d+00:00"',
        [RtY, RtM, RtD, RtH, RtMin, RtS, RtMs]));
      WriteLn(OutFile, '      }');
      WriteLn(OutFile, '    }' + Comma);
    end
    else
    begin
      WriteLn('    {');
      WriteLn('      "identifier": "' + TC.Identifier + '",');
      WriteLn('      "description": "' + TC.Description + '",');
      WriteLn('      "input": {');
      WriteLn(Format('        "year": %d,', [TC.Year]));
      WriteLn(Format('        "month": %d,', [TC.Month]));
      WriteLn(Format('        "day": %d,', [TC.Day]));
      WriteLn(Format('        "hour": %d,', [TC.Hour]));
      WriteLn(Format('        "minute": %d,', [TC.Minute]));
      WriteLn(Format('        "second": %d,', [TC.Second]));
      WriteLn(Format('        "millisecond": %d,', [TC.Millisecond]));
      WriteLn(Format('        "iso8601": "%.4d-%.2d-%.2dT%.2d:%.2d:%.2d.%.3d+00:00"',
        [TC.Year, TC.Month, TC.Day, TC.Hour, TC.Minute, TC.Second, TC.Millisecond]));
      WriteLn('      },');
      WriteLn('      "encoded": {');
      WriteLn('        "timestamp": ' + FormatFloat('0.#################', DT, FS) + ',');
      WriteLn('        "ieee754_uint64_hex": "' + DoubleToUInt64Hex(DT) + '",');
      WriteLn('        "bytes_le_hex": "' + DoubleToLeHex(DT) + '"');
      WriteLn('      },');
      WriteLn('      "roundtrip": {');
      WriteLn(Format('        "iso8601": "%.4d-%.2d-%.2dT%.2d:%.2d:%.2d.%.3d+00:00"',
        [RtY, RtM, RtD, RtH, RtMin, RtS, RtMs]));
      WriteLn('      }');
      WriteLn('    }' + Comma);
    end;
  end;

  if UseFile then
  begin
    WriteLn(OutFile, '  ]');
    WriteLn(OutFile, '}');
    CloseFile(OutFile);
  end
  else
  begin
    WriteLn('  ]');
    WriteLn('}');
  end;
end.
