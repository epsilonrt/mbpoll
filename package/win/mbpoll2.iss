; Copyright (c) 2015-2026 Pascal JEAN aka epsilonRT, All rights reserved.
;
; Installs next to mbpoll 1. The files come from:
;   cmake --install build --config Release --prefix package/win/files
; then: iscc /DVERSION=2.0.0 mbpoll2.iss

#ifndef VERSION
  #error Give the version: iscc /DVERSION=2.0.0 mbpoll2.iss
#endif

[Setup]
; Identifies this application: never change it, and do not use the one of mbpoll 1
AppId={{B7788B5D-2980-4260-B486-5DBE81E410D0}
AppName=mbpoll2
AppVerName=mbpoll2 {#VERSION}
AppVersion={#VERSION}
AppPublisher=Pascal Jean aka epsilonRT
AppPublisherURL=https://github.com/epsilonrt/mbpoll
AppSupportURL=https://github.com/epsilonrt/mbpoll
AppUpdatesURL=https://github.com/epsilonrt/mbpoll
DefaultDirName={autopf}\mbpoll2
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
SetupIconFile=mbpoll.ico
DisableDirPage=yes
AlwaysShowDirOnReadyPage=yes
DisableProgramGroupPage=yes
OutputDir=installer
OutputBaseFilename=mbpoll2-setup-{#VERSION}
Compression=lzma
SolidCompression=yes
ChangesEnvironment=true

[Languages]
Name: en; MessagesFile: compiler:Default.isl; LicenseFile: license.txt

[Tasks]
Name: modifypath; Description: Add the application directory to your path; Flags: checkedonce

[Files]
Source: files\bin\*.exe; DestDir: {app}; Flags: ignoreversion
Source: files\share\doc\mbpoll2\*; DestDir: {app}\licenses; Flags: ignoreversion

; Used by modpath.iss
[Code]
const
    ModPathName = 'modifypath';
    ModPathType = 'system';
function ModPathDir(): TArrayOfString;
begin
    setArrayLength(Result, 1)
    Result[0] := ExpandConstant('{app}');
end;
#include "modpath.iss"
