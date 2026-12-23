@echo off
setlocal enabledelayedexpansion

rem ===========================================================================
rem  build.bat - configure and build this repository
rem
rem  usage: build.bat [arch] [type] [options]
rem    arch    x64 (default) / x86
rem    type    debug (default) / release / relwithdebinfo
rem
rem  options:
rem    -a, --arch <arch>      same as positional 1
rem    -t, --type <type>      same as positional 2
rem    -m, --target <name>    build one target only
rem    -j, --jobs <n>         parallel jobs
rem    -c, --configure        configure only
rem    -clean                 delete this build dir before configuring
rem    -h, --help             show this help
rem    -- <args>              pass the rest to cmake configure
rem
rem  examples:
rem    build.bat
rem    build.bat x64 release
rem    build.bat x86 debug -j 4
rem    build.bat x64 release -- -DCMAKE_VERBOSE_MAKEFILE=ON
rem ===========================================================================

set "ROOT=%~dp0"
cd /d "%ROOT%."

set "ARCH="
set "TYPE="
set "TARGET="
set "JOBS="
set "CONFIGURE_ONLY="
set "DO_CLEAN="
set "PASS="

rem ---- positional: [arch] [type] --------------------------------------------
if "%~1"=="" goto :flags
set "FIRST=%~1"
if "!FIRST:~0,1!"=="-" goto :flags

set "ARCH=%~1"
shift
if "%~1"=="" goto :flags
set "FIRST=%~1"
if "!FIRST:~0,1!"=="-" goto :flags
set "TYPE=%~1"
shift

rem ---- options --------------------------------------------------------------
:flags
if "%~1"=="" goto :validate
if /i "%~1"=="-h" goto :help
if /i "%~1"=="--help" goto :help
if /i "%~1"=="--" goto :passthrough

if /i "%~1"=="-c" (
    set "CONFIGURE_ONLY=1"
    shift
    goto :flags
)
if /i "%~1"=="--configure" (
    set "CONFIGURE_ONLY=1"
    shift
    goto :flags
)
if /i "%~1"=="-clean" (
    set "DO_CLEAN=1"
    shift
    goto :flags
)
if /i "%~1"=="-a" (
    if "%~2"=="" goto :missing_value
    set "ARCH=%~2"
    shift
    shift
    goto :flags
)
if /i "%~1"=="--arch" (
    if "%~2"=="" goto :missing_value
    set "ARCH=%~2"
    shift
    shift
    goto :flags
)
if /i "%~1"=="-t" (
    if "%~2"=="" goto :missing_value
    set "TYPE=%~2"
    shift
    shift
    goto :flags
)
if /i "%~1"=="--type" (
    if "%~2"=="" goto :missing_value
    set "TYPE=%~2"
    shift
    shift
    goto :flags
)
if /i "%~1"=="-m" (
    if "%~2"=="" goto :missing_value
    set "TARGET=%~2"
    shift
    shift
    goto :flags
)
if /i "%~1"=="--target" (
    if "%~2"=="" goto :missing_value
    set "TARGET=%~2"
    shift
    shift
    goto :flags
)
if /i "%~1"=="-j" (
    if "%~2"=="" goto :missing_value
    set "JOBS=%~2"
    shift
    shift
    goto :flags
)
if /i "%~1"=="--jobs" (
    if "%~2"=="" goto :missing_value
    set "JOBS=%~2"
    shift
    shift
    goto :flags
)

echo [ERROR] unknown option: %~1
goto :usage_error

:passthrough
shift
:collect
if "%~1"=="" goto :validate
set "PASS=!PASS! %1"
shift
goto :collect

rem ---- validate -------------------------------------------------------------
:validate
if not defined ARCH set "ARCH=x64"
if not defined TYPE set "TYPE=debug"

if /i "%ARCH%"=="x64" (
    set "VCAUX=64"
) else if /i "%ARCH%"=="x86" (
    set "VCAUX=32"
) else (
    echo [ERROR] bad arch: %ARCH% ^(x64 / x86^)
    goto :usage_error
)

if /i "%TYPE%"=="debug" (
    set "TYPE_LC=debug"
    set "CFG_TYPE=Debug"
) else if /i "%TYPE%"=="release" (
    set "TYPE_LC=release"
    set "CFG_TYPE=Release"
) else if /i "%TYPE%"=="relwithdebinfo" (
    set "TYPE_LC=relwithdebinfo"
    set "CFG_TYPE=RelWithDebInfo"
) else (
    echo [ERROR] bad type: %TYPE% ^(debug / release / relwithdebinfo^)
    goto :usage_error
)

rem ---- toolchain ------------------------------------------------------------
rem  vswhere lives under <Program Files>\Microsoft Visual Studio\Installer.
rem  Program Files may be on another drive and env vars may be incomplete,
rem  so probe several candidates instead of trusting a single path.
set "VSWHERE="
for /f "delims=" %%I in ('where vswhere 2^>nul') do if not defined VSWHERE set "VSWHERE=%%I"
call :probe "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
call :probe "%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
call :probe "%SystemDrive%\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
call :probe "%SystemDrive%\Program Files\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined VSWHERE (
    echo [ERROR] vswhere not found; Visual Studio 2019/2022 with C++ tools is required
    exit /b 1
)

rem  dump to a temp file first: for /f on a quoted exe path makes cmd split at spaces
set "VSWHERE_TMP=%TEMP%\vswhere_%RANDOM%%RANDOM%.txt"
rem 优先 VS2019（本地沿用原环境），找不到时回退 VS2022 及更新版本（CI 用）
set "VS_PATH="
for %%V in ("[16.0,17.0)" "[17.0,18.0)" "[18.0,19.0)") do (
    if not defined VS_PATH (
        "%VSWHERE%" -version %%V -products * -property installationPath > "%VSWHERE_TMP%" 2>nul
        for /f "usebackq delims=" %%I in ("%VSWHERE_TMP%") do (
            if not defined VS_PATH set "VS_PATH=%%I"
        )
    )
)
del "%VSWHERE_TMP%" >nul 2>nul

set "VCVARS=%VS_PATH%\VC\Auxiliary\Build\vcvars%VCAUX%.bat"
if not exist "%VCVARS%" (
    echo [ERROR] Visual Studio 2019/2022 with C++ tools not found
    echo         vswhere: !VSWHERE!
    exit /b 1
)

echo [INFO] vcvars: %VCVARS%
call "%VCVARS%" >nul
if errorlevel 1 (
    echo [ERROR] vcvars failed
    exit /b 1
)

rem  fall back to the ninja that ships with Visual Studio
where ninja >nul 2>nul
if errorlevel 1 (
    if exist "%VS_PATH%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" (
        set "PATH=%VS_PATH%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;!PATH!"
    )
)
where ninja >nul 2>nul
if errorlevel 1 (
    echo [ERROR] ninja not found in PATH
    exit /b 1
)

rem ---- build dir ------------------------------------------------------------
set "BUILD_DIR=%ROOT%build\msvc2019-ninja-%ARCH%-%TYPE_LC%"
if defined DO_CLEAN (
    if exist "%BUILD_DIR%" (
        echo [INFO] clean: %BUILD_DIR%
        rmdir /s /q "%BUILD_DIR%"
    )
)
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"

rem ---- configure ------------------------------------------------------------
echo [INFO] configure: cmake -S . -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=%CFG_TYPE%
cmake -S "%ROOT%." -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=%CFG_TYPE% -DCMAKE_INSTALL_PREFIX="%BUILD_DIR%\install" %PASS%
if errorlevel 1 (
    echo [ERROR] configure failed
    exit /b 1
)
if defined CONFIGURE_ONLY goto :done

rem ---- build ----------------------------------------------------------------
set "PARALLEL="
if defined JOBS set "PARALLEL=--parallel %JOBS%"

if defined TARGET (
    echo [INFO] build: cmake --build "%BUILD_DIR%" --target %TARGET% %PARALLEL%
    cmake --build "%BUILD_DIR%" --target %TARGET% %PARALLEL%
) else (
    echo [INFO] build: cmake --build "%BUILD_DIR%" %PARALLEL%
    cmake --build "%BUILD_DIR%" %PARALLEL%
)
if errorlevel 1 (
    echo [ERROR] build failed
    exit /b 1
)

:done
echo [INFO] ok: %BUILD_DIR%
exit /b 0

rem ---- help / errors --------------------------------------------------------
:help
echo usage: build.bat [arch] [type] [options]
echo.
echo   arch    x64 (default) / x86
echo   type    debug (default) / release / relwithdebinfo
echo.
echo   -a, --arch ^<arch^>      same as positional 1
echo   -t, --type ^<type^>      same as positional 2
echo   -m, --target ^<name^>    build one target only
echo   -j, --jobs ^<n^>         parallel jobs
echo   -c, --configure        configure only
echo   -clean                 delete this build dir before configuring
echo   -h, --help             show this help
echo   -- ^<args^>              pass the rest to cmake configure
exit /b 0

:missing_value
echo [ERROR] option %~1 needs a value
goto :usage_error

:usage_error
echo.
echo run "build.bat -h" for help
exit /b 2

:probe
if defined VSWHERE goto :eof
if "%~1"=="" goto :eof
if exist "%~1" set "VSWHERE=%~1"
goto :eof
