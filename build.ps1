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

$options = '/nologo', '/verbosity:minimal', '/p:Configuration=Release'
& $msbuild "$PSScriptRoot\tests\navigation_tests.vcxproj" /t:Test /p:Platform=x64 @options
if ($LASTEXITCODE -ne 0) { throw 'Navigation tests failed.' }

$files = [ordered]@{}
foreach ($platform in 'x64', 'ARM64EC') {
    & $msbuild "$PSScriptRoot\foo_album_skipper.vcxproj" /t:Build "/p:Platform=$platform" @options
    if ($LASTEXITCODE -ne 0) { throw "The $platform Release build failed." }

    $entryName = $platform.ToLowerInvariant() + '/foo_album_skipper.dll'
    $files[$entryName] = "$PSScriptRoot\build\$platform\Release\foo_album_skipper.dll"
}

Add-Type -AssemblyName System.IO.Compression.FileSystem
$dist = "$PSScriptRoot\dist"
$package = "$dist\foo_album_skipper.fb2k-component"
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
