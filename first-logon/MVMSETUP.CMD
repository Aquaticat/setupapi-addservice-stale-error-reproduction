@echo off
set mvm_cd=%~d0
mkdir C:\mvm
reg add HKLM\SYSTEM\CurrentControlSet\Control\Windows /v ErrorMode /t REG_DWORD /d 2 /f
copy /y %mvm_cd%\PROBE.EXE C:\mvm\probe.exe
copy /y %mvm_cd%\T.INF C:\mvm\t.inf
C:\mvm\probe.exe
copy /y C:\mvm\result.txt A:\RESULT.TXT
shutdown -s -t 0
