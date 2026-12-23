@echo off

@REM Arguments passed: Project name to build, and deploy location
SET "PROJECT=%~1"
SET "DEPLOY_LOCATION=%~2"

@REM Check arguments validity
if "%PROJECT%" NEQ "NewVegasReloaded" (
    if "%PROJECT%" NEQ "OblivionReloaded" (
        echo "Project %PROJECT% invalid. Use 'NewVegasReloaded' or 'OblivionReloaded'."
        PAUSE
        exit /b %ERRORLEVEL%
    )
)

@REM build project
if "%PROJECT%" == "NewVegasReloaded" (
    msbuild NewVegasReloaded\NewVegasReloaded.vcxproj "/p:SolutionDir=%CD%\\" /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143 /p:PreferredToolArchitecture=x64 -m
) else (
    msbuild -target:%PROJECT% /property:Configuration=Release /property:Platform=x86 -m
)

if %ERRORLEVEL% NEQ 0 (
    echo Build has failed. Deploy aborted.
    PAUSE
    exit /b %ERRORLEVEL%
)

@REM Cleanup in case of previous build
if exist "build\%PROJECT%" rmdir "build\%PROJECT%" /s /q

if "%PROJECT%" == "NewVegasReloaded" (
    SET "FOLDER=nvse"
)
if "%PROJECT%" == "OblivionReloaded" (
    SET "FOLDER=obse"
)

@REM Copy dll & pdb
xcopy "%PROJECT%\Release\%PROJECT%.dll" "build\%PROJECT%\%FOLDER%\Plugins\" /y /d
xcopy "%PROJECT%\Release\%PROJECT%.pdb" "build\%PROJECT%\%FOLDER%\Plugins\" /y /d

if "%PROJECT%" == "NewVegasReloaded" (
    xcopy "Configurator\target\release\Configurator.dll" "build\%PROJECT%\%FOLDER%\Plugins\" /y /d
    if errorlevel 1 exit /b 1
)

@REM Copy config
xcopy "Extra\%PROJECT%.dll.config" "build\%PROJECT%\%FOLDER%\Plugins\" /y /d
if /i "%PROJECT%"=="NewVegasReloaded" xcopy "Extra\ClassicDayNight.ini" "build\%PROJECT%\%FOLDER%\Plugins\" /y /d

@REM Copy Shaders
robocopy /mir .\Extra\Shaders\%PROJECT%\ .\build\%PROJECT%\Shaders\%PROJECT%\

@REM Copy Textures
robocopy /mir .\Extra\Textures\ .\build\%PROJECT%\Textures\

@REM Copy to deploy if 2nd arg was passed
if "%DEPLOY_LOCATION%" NEQ "" (
    echo deploying to "%DEPLOY_LOCATION%"
    robocopy /mir "build\%PROJECT%\." "%DEPLOY_LOCATION%"
) else (
    echo "No deploy stage."
)

PAUSE

@REM handle Robocopy weird error codes
if (%ERRORLEVEL% LSS 8) exit /b 0
exit /b %ERRORLEVEL%
