@Echo Off
SetLocal EnableDelayedExpansion

Set VF_EXE=..\src\x64\Release\vf.exe
Set FLAGS=-v0
Set LOG_FILE=test.log
Set VIEWER=Start ""

:ParseArgs
Set "Args=For %%A In (" & Set "Do=) Do If /I "%%~A"=="^^!arg^^!" Set "parsed=yes" & " & Set "Help=Rem "

:arg_loop
	If "%~1"=="" GoTo :End_ParseArgs
	Set "arg=%~1" & Set "parsed=no"

	%Help%Run the ViviFire test suite.
	%Help%
	%Help%options:

	%Args% -e, --exe=^<FILE^> %Do% (
		If "%~2"=="" (Set "parsed=partial") Else (
			Set "VF_EXE=%~2" & If "!VF_EXE:~0,1!"=="-" (Set "parsed=partial") Else (
				If /I "%~x2"==".exe" (Shift /1) Else Set "parsed=invalid"
			)
		)
	)
	%Help%     Use a different program file

	%Args% -h, --help %Do% (
		Set "Args=Echo(" & Set "Do= & If 1==0 " & Set "Help=Echo("
		GoTo :arg_loop
	)
	%Help%     Show this help message and exit

	%Args% -n, --no-open %Do% (
		set "no_open=1"
	)
	%Help%     Never ask to open the log file when tests fail

	:: If in HELP mode, exit script
	If "!Help!"=="Echo(" Exit /B 0

	If "!parsed!" NEQ "yes" (
			if "!parsed!"=="no" (
			:: Here is a place for positional args. After, `GoTo :arg_loop`
			Echo Error: Unrecognized option '!arg!' >&2
		)
		If "!parsed!"=="partial" (
			Echo Error: Missing argument after '!arg!' >&2
		)
		If "!parsed!"=="invalid" (
			Echo Error: Argument after '!arg!' must be a .exe, but is %~nx2 >&2
		)
		Echo Try '%~n0 --help' for more information. >&2
		Exit /B 1
	)
	Shift /1
	GoTo :arg_loop
:End_ParseArgs

If Not Exist %VF_EXE% (
	Echo FATAL ERROR: ViviFire is not at %VF_EXE% >&2
	Exit /B 1
)

:: Number of failed test.
Set fails=0

:: All stdout gets written to a new log file with each run.
> %LOG_FILE% (
	:: Recursively test each file with the extensions '.vfire' and '.vflib'.
	For /R %%f In (*.vfire *.vflib) Do Call :Test "%%~f"
)

:: Show success, or if failures, ask to show the log file.
If %fails%==0 (
	Echo All tests passed.
	:: If run from Windows Explorer...
	If %~0 NEQ %0 Pause
) Else If Defined no_open (
	Echo %fails% failed. See %LOG_FILE% for details.
	:: If run from Windows Explorer...
	If %~0 NEQ %0 Pause
) Else (
	:: Wait a maximum of 10 seconds.
	Choice /M "%fails% failed. Open test log" /T:10 /D:N
	If !ErrorLevel!==1 %VIEWER% %LOG_FILE%
)
GoTo :EOF

:Test (%1 -> file)
	Call :GetRunOutput %1
	:: If test file does not have an associated '.err' file, test must have no errors.
	If Not Exist "%~p1%~n1.err" (
		If "!raw_output!" NEQ "-- 0 errors" (
			Set "absolute=%~1"
			:: Show relative path and output.
			Echo "!absolute:%CD%\=!" failed with {{!raw_output!}}.
			Set /A fails+=1
		)
	) Else (
		:: Compare output to '.err' file. FindStr has a limit of 511 chars.
		FindStr /B /L /C:"!output:~0,511!" "%~p1%~n1.err" > NUL
		If !ErrorLevel! NEQ 0 If !ErrorLevel! NEQ 1 Echo WARNING: FindStr returned !ErrorLevel! >&2
		:: If they are different...
		If !ErrorLevel!==1 (
			Set "absolute=%~1"
			:: Show relative path and output.
			Echo "!absolute:%CD%\=!" failed with {{!raw_output!}}.
			:: Show expected output on one line.
			Set /P=Expected output is {{< NUL & Type "%~p1%~n1.err" & Echo }}.
			Set /A fails+=1
		)
	)
	GoTo :EOF

:GetRunOutput (%1 -> file) -> %output%, %raw_output%
	:: Run 'vf.exe' and record stdout to %output%.
	:: Workaround to convert UTF-16 to ASCII/ANSI also removes control chars.
	Set "raw_output="
	For /F "usebackq tokens=* delims=" %%a In (`
		%VF_EXE% %FLAGS% %1 ^| Find /V ""
	`) Do Set "raw_output=!raw_output!%%a"
	Set "output=!raw_output!"
	If Defined output (
		:: Escape chars that can cause problems in FindStr.
		Set "output=!output:\=\\!"
		Set "output=!output:"=\"!"
	)
	GoTo :EOF
