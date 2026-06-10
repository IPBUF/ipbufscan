# IPBufScan Build Script for MSVC 2022 on Windows
# Usage: .\build.ps1

$ErrorActionPreference = "Continue"

$ProjectRoot = "C:\ipbufscan"
Set-Location $ProjectRoot

$msvc_toolchain = "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.41.34120"
$winsdk = "C:\Program Files (x86)\Windows Kits\10\Include\10.0.22621.0"
$cl_exe = "$msvc_toolchain\bin\Hostx64\x64\cl.exe"
$link_exe = "$msvc_toolchain\bin\Hostx64\x64\link.exe"

# Create build directories
$null = New-Item -ItemType Directory -Force -Path "tmp", "bin"

# Compile SQLite amalgamation as a separate object file
Write-Host "Compiling SQLite amalgamation..." -ForegroundColor Cyan
$sqlite_flags = @(
    "/nologo",
    "/W3",
    "/O2",
    "/MT",
    "/EHsc",
    "/D_CRT_SECURE_NO_WARNINGS",
    "/DWIN32",
    "/D_WINDOWS",
    "/D_IPBUFSCAN",
    "/D_GNU_SOURCE",
    '/D_GIT="v1.6.0"',
    "/Fo:tmp\sqlite3.obj"
)
& $cl_exe $sqlite_flags /c "thirdparty/sqlite/sqlite-amalgamation-3450100/sqlite3.c" 2>&1
if ($LASTEXITCODE -ne 0) {
    Write-Host "SQLite compilation failed" -ForegroundColor Red
} else {
    Write-Host "SQLite compiled successfully" -ForegroundColor Green
}

# Get all source files
$source_files = Get-ChildItem -Path "src" -Filter "*.c" | ForEach-Object { $_.FullName }

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "IPBufScan Build Script - MSVC 2022" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Source files: $($source_files.Count)"
Write-Host ""

# Compile each source file separately
$failed_files = @()
$compiled_count = 0

foreach ($src in $source_files) {
    $src_relative = $src -replace [regex]::Escape($ProjectRoot + "\"), ""
    $obj_name = [System.IO.Path]::GetFileNameWithoutExtension($src) + ".obj"
    $obj_path = "tmp\$obj_name"

    $flags = @(
        "/nologo",
        "/W3",
        "/O2",
        "/MT",
        "/EHsc",
        "/I.",
        "/I`"$msvc_toolchain\include`"",
        "/I`"$winsdk\ucrt`"",
        "/I`"$winsdk\shared`"",
        "/I`"$winsdk\um`"",
        "/I`"$winsdk\winrt`"",
        "/D_CRT_SECURE_NO_WARNINGS",
        "/DWIN32",
        "/D_WINDOWS",
        "/D_CONSOLE",
        "/D_IPBUFSCAN",
        "/D_GNU_SOURCE",
        "/DUSE_EMBEDDED_SQLITE",
        '/D_GIT="v1.6.0"',
        "/Fo:$obj_path"
    )

    $result = & $cl_exe $flags /c $src 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[FAIL] $src_relative" -ForegroundColor Red
        $failed_files += $src_relative
    } else {
        $compiled_count++
        Write-Host "[OK]   $src_relative" -ForegroundColor Green
    }
}

Write-Host ""
Write-Host "Compiled: $compiled_count / $($source_files.Count)"
Write-Host ""

if ($failed_files.Count -gt 0) {
    Write-Host "Failed files:" -ForegroundColor Red
    foreach ($f in $failed_files) {
        Write-Host "  - $f" -ForegroundColor Red
    }
    Write-Host ""
}

# Linking phase
Write-Host "Linking..." -ForegroundColor Cyan

$obj_files = Get-ChildItem -Path "tmp" -Filter "*.obj" | ForEach-Object { $_.FullName }

$winsdk_lib = "C:\Program Files (x86)\Windows Kits\10\Lib\10.0.22621.0"

$link_flags = @(
    "/NOLOGO",
    "/SUBSYSTEM:CONSOLE",
    "/MACHINE:X64",
    "/LIBPATH:`"$msvc_toolchain\lib\x64`"",
    "/LIBPATH:`"$winsdk_lib\ucrt\x64`"",
    "/LIBPATH:`"$winsdk_lib\um\x64`"",
    "ws2_32.lib",
    "iphlpapi.lib",
    "advapi32.lib",
    "kernel32.lib",
    "user32.lib"
)

Write-Host "Object files: $($obj_files.Count)"
Write-Host "Link flags: $($link_flags -join ' ')"

& $link_exe $link_flags $obj_files /OUT:bin\ipbufscan.exe 2>&1

if ($LASTEXITCODE -ne 0) {
    Write-Host "Linking failed with exit code: $LASTEXITCODE" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "========================================" -ForegroundColor Green
Write-Host "Build successful!" -ForegroundColor Green
Write-Host "Output: bin\ipbufscan.exe" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green
