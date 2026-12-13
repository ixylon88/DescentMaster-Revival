@echo off
setlocal EnableExtensions DisableDelayedExpansion

rem ============================================================
rem Descent version inventory - Windows XP (cmd.exe, 32-bit XP)
rem 1. Put this BAT in the parent directory of the installations,
rem    or change ROOT below, e.g. set "ROOT=D:\Spiele\Descent"
rem 2. Edit the CALL lines below for different installation paths.
rem    Absolute paths are also allowed. REM disables an entry.
rem 3. Exit each game normally. The next game starts afterwards.
rem ============================================================

set "ROOT=%~dp0."
set "LOG=%~dp0Descent-Versionen.log"

rem 1 = redirect standard output/error to log, 0 = show in console.
set "CAPTURE_OUTPUT=1"
rem 1 = optional manual version note after each game, 0 = no prompt.
set "ASK_BANNER=1"

set "RUNS=0"
set "SKIPPED=0"

rem Check that the log can be opened before starting any game.
>>"%LOG%" echo ============================================================
if errorlevel 1 goto log_error
>>"%LOG%" echo SESSION START: %DATE% %TIME%
>>"%LOG%" echo ROOT: "%ROOT%"
>>"%LOG%" echo CAPTURE_OUTPUT: %CAPTURE_OUTPUT%
>>"%LOG%" echo ASK_BANNER: %ASK_BANNER%
>>"%LOG%" echo ============================================================

echo Log: "%LOG%"
echo Exit each game normally before continuing.
echo.

rem ---------------- Descent I - Shareware ----------------
call :run "%ROOT%\D1DEMO10\DESCENT.EXE"
call :run "%ROOT%\D1DEMO11\DESCENT.EXE"
call :run "%ROOT%\D1DEMO12\DESCENT.EXE"
call :run "%ROOT%\D1DEMO13\DESCENT.EXE"
call :run "%ROOT%\D1DEMO14\DCNTSHR.EXE"
call :run "%ROOT%\Descent-TestFlight\DCNTSHR.EXE"

rem ---------------- Descent I - Registered / OEM ----------------
call :run "%ROOT%\Descent-10\DESCENTR.EXE"
call :run "%ROOT%\Descent-14\DESCENTR.EXE"
call :run "%ROOT%\Descent-14a\DESCENTR.EXE"
call :run "%ROOT%\Descent-Venture-14a\DESCENTR.EXE"
call :run "%ROOT%\DescentAnniversary-14a\DESCENTR.EXE"
call :run "%ROOT%\DescentSaturn-10\DESCENT.EXE"
call :run "%ROOT%\Descent-15\DESCENTR.EXE"

rem Optional level-collection launcher, not a separate game engine:
rem call :run "%ROOT%\Descent-LevelsOfTheWorld\DLOW.EXE"

rem ---------------- Descent II - DOS ----------------
call :run "%ROOT%\D2DEMO10\D2DEMO.EXE"
call :run "%ROOT%\Descent2-10\DESCENT2.EXE"
call :run "%ROOT%\Descent2-11\DESCENT2.EXE"
call :run "%ROOT%\Descent2-Abyss-11\DESCENT2.EXE"
call :run "%ROOT%\Descent2-12\DESCENT2.EXE"
call :run "%ROOT%\Descent2Vertigo-Venture-12\DESCENT2.EXE"

rem ---------------- Descent II - Windows ----------------
call :run "%ROOT%\Descent2-12\Descent II v1.2.exe"
call :run "%ROOT%\Descent2Vertigo-Venture-12\Descent II Win95.exe"

rem Add more entries here, e.g.:
rem call :run "E:\Other Games\DESCENT.EXE"

>>"%LOG%" echo ============================================================
>>"%LOG%" echo SESSION END: %DATE% %TIME%
>>"%LOG%" echo Finished invocations: %RUNS%   Skipped: %SKIPPED%
>>"%LOG%" echo ============================================================

echo.
echo Finished invocations: %RUNS%   Skipped: %SKIPPED%
echo Log: "%LOG%"
pause
endlocal
exit /b 0

:log_error
echo ERROR: Cannot write "%LOG%".
echo Copy the BAT to a writable folder or change LOG.
pause
endlocal
exit /b 1

:run
rem Resolve the full path BEFORE changing the working directory.
set "EXE=%~f1"
set "WORKDIR=%~dp1"
>>"%LOG%" echo.
>>"%LOG%" echo ------------------------------------------------------------
>>"%LOG%" echo EXE: "%EXE%"
>>"%LOG%" echo WORKDIR: "%WORKDIR%"
>>"%LOG%" echo START: %DATE% %TIME%
if not exist "%EXE%" goto missing
pushd "%WORKDIR%" >nul 2>&1
if errorlevel 1 goto cwd_error

echo.
echo Starting: "%EXE%"
>>"%LOG%" echo --- PROGRAM OUTPUT BEGIN ---

rem Direct invocation from a BAT waits for the program to return.
rem No START without /WAIT and no parallel execution.
if "%CAPTURE_OUTPUT%"=="1" goto captured
"%EXE%"
set "RC=%ERRORLEVEL%"
goto record_end

:captured
"%EXE%" >>"%LOG%" 2>&1
set "RC=%ERRORLEVEL%"

:record_end
popd
rem Preserve output boundaries even if the program omitted its final newline.
>>"%LOG%" echo.
>>"%LOG%" echo --- PROGRAM OUTPUT END ---
>>"%LOG%" echo END: %DATE% %TIME%
>>"%LOG%" echo EXIT CODE: %RC%
set /a RUNS+=1 >nul
echo Returned from game. Exit code: %RC%

if not "%ASK_BANNER%"=="1" goto run_done
set "NOTE="
set /p "NOTE=Version banner (optional, ENTER to skip): "
if not defined NOTE goto run_done
rem Delayed expansion prevents typed shell metacharacters being executed.
setlocal EnableDelayedExpansion
>>"%LOG%" echo MANUAL BANNER: !NOTE!
endlocal

:run_done
exit /b 0

:missing
>>"%LOG%" echo SKIPPED: EXE not found.
echo Skipped, not found: "%EXE%"
set /a SKIPPED+=1 >nul
exit /b 0

:cwd_error
>>"%LOG%" echo SKIPPED: Cannot enter working directory.
echo Skipped, cannot enter: "%WORKDIR%"
set /a SKIPPED+=1 >nul
exit /b 0
