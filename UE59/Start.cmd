@echo off
setlocal
cd /d "%~dp0"
set "UE=%UE59_ROOT%"
if not defined UE for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.9" /v InstalledDirectory 2^>nul') do if "%%A"=="REG_SZ" set "UE=%%B"
if not defined UE if exist "E:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" set "UE=E:\UE_5.9"
if not defined UE set "UE=%ProgramFiles%\Epic Games\UE_5.9"
if exist "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" goto found
if /i "%~1"=="--build-only" goto missing
echo Enter the UE_5.9 installation folder, without quotes.
set /p "UE=UE_5.9: "
:found
if not exist "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" goto missing
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" goto missing
if not exist "Content\Runtime\walk.m37" goto extract
if not exist "Minus37.uproject" goto extract
if not exist "Content\Scene_Warehouse\Assets\MS\3D\Ind_Fac_Container_Drum_Metal_Worn_01\SM_Ind_Fac_Container_Drum_Metal_Worn_01.uasset" (
  "%UE%\Engine\Binaries\ThirdParty\Python3\3.13\Win64\python.exe" Tools\restore_drum.py
  if errorlevel 1 goto extract
)
echo Building MINUS 37. The first build can take several minutes.
echo See Build.log in this folder for details.
call "%UE%\Engine\Build\BatchFiles\Build.bat" Minus37Editor Win64 Development -Project="%~dp0Minus37.uproject" -WaitMutex -NoHotReloadFromIDE > "%~dp0Build.log" 2>&1
if errorlevel 1 goto failed
if /i "%~1"=="--build-only" exit /b 0
set "DISPLAY_MODE=-fullscreen"
if /i "%~1"=="--windowed" set "DISPLAY_MODE=-windowed -ResX=1600 -ResY=900"
if /i "%~1"=="--1440p" set "DISPLAY_MODE=-fullscreen -ResX=2560 -ResY=1440 -ExecCmds="r.ScreenPercentage 100,r.Lumen.Reflections.AsyncCompute 1,r.SceneDepthHZBAsyncCompute 1,r.VolumetricRenderTarget.PreferAsyncCompute 1,r.VolumetricCloud.ApplyFogLate 1""
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Minus37.uproject" -game %DISPLAY_MODE% -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False
exit /b 0
:failed
type "%~dp0Build.log"
echo Build failed. Check C++ game development tools and Windows SDK. See Build.log.
if /i not "%~1"=="--build-only" pause
exit /b 1
:missing
echo Unreal Engine 5.9 not found. Set UE59_ROOT to the installation directory.
if /i not "%~1"=="--build-only" pause
exit /b 2
:extract
echo Extract the complete archive to a new folder before running.
if /i not "%~1"=="--build-only" pause
exit /b 3
