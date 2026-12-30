@echo off
rem Regenerates the bitmap fonts compiled into the .xbe from the TrueType
rem fonts in fonts\, using the XDK's makefont.exe.
rem
rem Run from anywhere: tools\makefonts.bat
rem If makefont.exe is not on the PATH, set MAKEFONT to its full path first, e.g.
rem   set MAKEFONT=C:\Program Files\Microsoft Xbox SDK\xbox\bin\makefont.exe
rem
rem fontchars.txt lists the characters to include, one hex code per line
rem (makefont does not accept ranges): Latin-1's.

setlocal
if "%MAKEFONT%"=="" set MAKEFONT=makefont.exe

rem Font, size in pixels, rows for accents above it (both as in ui.cpp), name

rem 480i/480p (640x480)
call :make DejaVuSans      18 4  font_text  || goto :error
call :make DejaVuSans-Bold 32 7  font_title || goto :error
call :make DejaVuSansMono  18 4  font_table || goto :error

rem 720p (1280x720): 1.5x the 480 line sizes, since 720 = 480 * 1.5
call :make DejaVuSans      27 6  font_text_720  || goto :error
call :make DejaVuSans-Bold 48 11 font_title_720 || goto :error
call :make DejaVuSansMono  27 6  font_table_720 || goto :error

rem Large text: titles and tables stay as they are, or they wouldn't fit
call :make DejaVuSans 22 5 font_text_large     || goto :error
call :make DejaVuSans 33 7 font_text_720_large || goto :error

echo Fonts generated.
exit /b 0

:make
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0makefont_with_accents.ps1" -MakeFont "%MAKEFONT%" -Font "%~dp0..\fonts\%1.ttf" ^
    -Size %2 -Above %3 -Name %4 -Characters "%~dp0fontchars.txt" -Output "%~dp0..\src\ui\%4.h"
exit /b %ERRORLEVEL%

:error
echo Font generation failed.
exit /b 1
