@echo off
setlocal
cd /d "%~dp0"
if not exist "%~dp0project.godot" goto missing
set "engine=%~1"
if defined engine goto launch
for %%F in ("Godot*.exe") do if exist "%%~fF" set "engine=%%~fF"
if defined engine goto launch
echo Select your Godot 4 executable.
for /f "usebackq delims=" %%F in (`powershell.exe -NoProfile -STA -Command "Add-Type -AssemblyName System.Windows.Forms; $d=New-Object System.Windows.Forms.OpenFileDialog; $d.Title='Select Godot 4.exe'; $d.Filter='Godot executable (*.exe)|*.exe'; if ($d.ShowDialog() -eq 'OK') { $d.FileName }"`) do set "engine=%%F"
if not defined engine goto help
:launch
if not exist "%engine%" goto help
"%engine%" --path "%~dp0."
if errorlevel 1 pause
exit /b
:missing
echo Extract all files to the same folder.
pause
exit /b 1
:help
echo Drag your Godot 4 executable onto Start.cmd.
pause
