#requires -Version 5.1
$ErrorActionPreference = 'Stop'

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

$options = '/nologo', '/verbosity:minimal', '/p:Configuration=Release', '/p:Platform=x64'
& $msbuild "$PSScriptRoot\tests\navigation_tests.vcxproj" /t:Test @options
if ($LASTEXITCODE -ne 0) { throw 'Navigation tests failed.' }

& $msbuild "$PSScriptRoot\foo_album_skipper.vcxproj" /t:Build @options
if ($LASTEXITCODE -ne 0) { throw 'The x64 Release build failed.' }

Add-Type -AssemblyName System.IO.Compression.FileSystem
$dll = "$PSScriptRoot\build\x64\Release\foo_album_skipper.dll"
$entryName = 'x64/foo_album_skipper.dll'
$dist = "$PSScriptRoot\dist"
$package = "$dist\foo_album_skipper.fb2k-component"
[void][System.IO.Directory]::CreateDirectory($dist)
$temporary = Join-Path $dist ([System.IO.Path]::GetRandomFileName())

# Publish only after reading back the exact payload foobar2000 will install.
try {
    $zip = [System.IO.Compression.ZipFile]::Open($temporary, 'Create')
    try {
        [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $dll, $entryName)
    } finally {
        $zip.Dispose()
    }

    $zip = [System.IO.Compression.ZipFile]::OpenRead($temporary)
    try {
        if ($zip.Entries.Count -ne 1 -or $zip.Entries[0].FullName -cne $entryName) {
            throw "Expected exactly one package entry: $entryName"
        }
        $stream = $zip.Entries[0].Open()
        try {
            $payload = Get-FileHash -InputStream $stream -Algorithm SHA256
        } finally {
            $stream.Dispose()
        }
        if ($payload.Hash -ne (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash) {
            throw 'The packaged DLL differs from the x64 Release build.'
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
