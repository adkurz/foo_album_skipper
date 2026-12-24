#requires -Version 5.1
$ErrorActionPreference = 'Stop'

$header = Get-Content -LiteralPath "$PSScriptRoot\src\version.h" -Raw
if ($header -cnotmatch '(?m)^#define\s+ALBUM_SKIPPER_VERSION\s+"([0-9]+(?:\.[0-9]+){1,2})"\s*$') {
    throw 'Set ALBUM_SKIPPER_VERSION in src/version.h to major.minor or major.minor.patch.'
}
$version = $Matches[1]
$parts = $version.Split('.')
foreach ($part in $parts) {
    if ($part -notmatch '^(0|[1-9][0-9]{0,4})$' -or [int]$part -gt 65535) {
        throw "Invalid version '$version'. Use numbers from 0 to 65535 without leading zeros."
    }
}
$numericVersion = ($parts + @('0', '0'))[0..3] -join '.'

$msbuild = (Get-Command MSBuild.exe -ErrorAction SilentlyContinue).Source
if (-not $msbuild) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path -LiteralPath $vswhere) {
        $msbuild = & $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\Current\Bin\MSBuild.exe'
    }
}
if (-not $msbuild) {
    throw 'MSBuild was not found. Run this script from a Visual Studio 2026 Developer PowerShell.'
}

$options = '/nologo', '/verbosity:minimal', '/p:Configuration=Release'
foreach ($platform in 'Win32', 'x64') {
    & $msbuild "$PSScriptRoot\tests\navigation_tests.vcxproj" /t:Test "/p:Platform=$platform" @options
    if ($LASTEXITCODE -ne 0) { throw "The $platform navigation tests failed." }
}

# foobar2000 expects the 32-bit DLL at the archive root.
$entries = [ordered]@{
    Win32   = 'foo_album_skipper.dll'
    x64     = 'x64/foo_album_skipper.dll'
    ARM64EC = 'arm64ec/foo_album_skipper.dll'
}
$files = [ordered]@{}
foreach ($platform in $entries.Keys) {
    & $msbuild "$PSScriptRoot\foo_album_skipper.vcxproj" /t:Build "/p:Platform=$platform" @options
    if ($LASTEXITCODE -ne 0) { throw "The $platform Release build failed." }

    $entryName = $entries[$platform]
    $files[$entryName] = "$PSScriptRoot\build\$platform\Release\foo_album_skipper.dll"
    $info = [System.Diagnostics.FileVersionInfo]::GetVersionInfo($files[$entryName])
    $fileVersion = $info.FileMajorPart, $info.FileMinorPart, $info.FileBuildPart, $info.FilePrivatePart
    $productVersion = $info.ProductMajorPart, $info.ProductMinorPart, $info.ProductBuildPart, $info.ProductPrivatePart
    if ($info.FileVersion -ne $version -or $info.ProductVersion -ne $version -or
        ($fileVersion -join '.') -ne $numericVersion -or ($productVersion -join '.') -ne $numericVersion) {
        throw "The $platform DLL does not match version $version from src/version.h."
    }
}

Add-Type -AssemblyName System.IO.Compression.FileSystem
$dist = "$PSScriptRoot\dist"
$package = "$dist\foo_album_skipper-$version.fb2k-component"
[void][System.IO.Directory]::CreateDirectory($dist)
$temporary = Join-Path $dist ([System.IO.Path]::GetRandomFileName())

# Publish only after reading back the exact payload foobar2000 will install.
try {
    $zip = [System.IO.Compression.ZipFile]::Open($temporary, 'Create')
    try {
        foreach ($file in $files.GetEnumerator()) {
            [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $file.Value, $file.Key)
        }
    } finally {
        $zip.Dispose()
    }

    $zip = [System.IO.Compression.ZipFile]::OpenRead($temporary)
    try {
        if ($zip.Entries.Count -ne $files.Count) {
            throw "Expected exactly $($files.Count) package entries."
        }
        foreach ($file in $files.GetEnumerator()) {
            $entry = $zip.GetEntry($file.Key)
            if ($null -eq $entry) { throw "Missing package entry: $($file.Key)" }
            $stream = $entry.Open()
            try {
                $payload = Get-FileHash -InputStream $stream -Algorithm SHA256
            } finally {
                $stream.Dispose()
            }
            if ($payload.Hash -ne (Get-FileHash -LiteralPath $file.Value -Algorithm SHA256).Hash) {
                throw "Packaged $($file.Key) differs from its Release build."
            }
        }
    } finally {
        $zip.Dispose()
    }
    Move-Item -LiteralPath $temporary -Destination $package -Force
    Write-Host "Verified package: $package"
} finally {
    if (Test-Path -LiteralPath $temporary) {
        Remove-Item -LiteralPath $temporary
    }
}
