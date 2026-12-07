param(
    [string]$Version,
    [switch]$Prerelease
)

$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")

$NotesTemplate = @'
<!--
  Delete the sections you don't need.
  Leave empty to use commit message instead.
-->
## What's new in vX.X.X

### Added
-

### Improved
-

### Fixed
-

## Downloads

- **chess-gui-vX.X.X-windows.zip**: extract it and run `Chess++.exe`.
- **UCI engine** (single exe): add it to any UCI-compatible GUI such as Arena or Cute Chess. No install needed.

## Notes

- Windows 64-bit only. No installer or extra DLLs needed.
- Windows SmartScreen may warn about an unrecognized app because the exe isn't code-signed. Click **More info**, then **Run anyway**.
- Found a bug? Please open an [issue](../../issues).
'@

function Invoke-Checked([string]$exe, [string[]]$arguments) {
    & $exe @arguments
    if ($LASTEXITCODE -ne 0) { throw "'$exe $($arguments -join ' ')' failed (exit $LASTEXITCODE)" }
}

function Test-ReleaseExists([string]$tag) {
    $previous = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    & gh release view $tag *> $null
    $ok = ($LASTEXITCODE -eq 0)
    $ErrorActionPreference = $previous
    return $ok
}

$script:notesFile = Join-Path $env:TEMP "chesspp-release-notes.md"
function Edit-Notes([string]$seed) {
    [System.IO.File]::WriteAllText($script:notesFile, $seed)
    $editor = if ($env:EDITOR) { $env:EDITOR }
              elseif (Get-Command code -ErrorAction SilentlyContinue) { "code" }
              else { "notepad" }
    $quoted = "`"$($script:notesFile)`""
    $editorArgs = if ($editor -match '(^|[\\/])code(\.cmd)?$') { @("--wait", $quoted) } else { @($quoted) }
    Write-Host "`nOpening release notes in $editor. Save and close it to continue."
    Start-Process -FilePath $editor -ArgumentList $editorArgs -Wait
    $text = ([System.IO.File]::ReadAllText($script:notesFile) -replace '(?s)<!--.*?-->', '').Trim()
    [System.IO.File]::WriteAllText($script:notesFile, $text)
    return $text
}

function Build-Assets {
    $make = if (Get-Command mingw32-make -ErrorAction SilentlyContinue) { "mingw32-make" } else { "make" }
    Write-Host "`n==> Building..." -ForegroundColor Cyan
    Invoke-Checked $make @("clean")
    Invoke-Checked $make @("release")

    foreach ($p in @($script:uciExe, "$($script:guiDir)\Chess++.exe", "$($script:guiDir)\Resources")) {
        if (-not (Test-Path $p)) { throw "Expected build output missing: $p" }
    }
    if (Test-Path $script:guiZip) { Remove-Item $script:guiZip -Force }
    Compress-Archive -Path "$($script:guiDir)\*" -DestinationPath $script:guiZip
}

if (-not $Version) {
    $latest = git tag --sort=-v:refname | Where-Object { $_ -match '^v\d+\.\d+\.\d+$' } | Select-Object -First 1
    $suggest = ""
    if ($latest) {
        $p = $latest.TrimStart('v').Split('.')
        $suggest = "v$($p[0]).$($p[1]).$([int]$p[2] + 1)"
        Write-Host "Latest release tag: $latest   (type it again to update that release)"
    }
    $prompt = if ($suggest) { "Version [$suggest]" } else { "Version (e.g. v1.0.0)" }
    $Version = Read-Host $prompt
    if (-not $Version) { $Version = $suggest }
    if (-not $Version) { throw "No version given." }
}
if ($Version -notmatch '^v') { $Version = "v$Version" }

$script:uciExe = "dist\Chess++.exe"
$script:guiDir = "dist\GUI"
$script:guiZip = Join-Path $env:TEMP "chess-gui-$Version-windows.zip"

$branch = (git rev-parse --abbrev-ref HEAD).Trim()
$sha = (git rev-parse HEAD).Trim()

if (Test-ReleaseExists $Version) {
    Write-Host "`n$Version already exists on GitHub. What do you want to update?" -ForegroundColor Yellow
    Write-Host "  [1] Release notes only"
    Write-Host "  [2] Rebuild and replace the files only"
    Write-Host "  [3] Both"
    $choice = Read-Host "Choose 1/2/3 (Enter = cancel)"
    if ($choice -notin @("1", "2", "3")) {
        Write-Host "Cancelled. Nothing changed."
        exit 0
    }
    $doNotes = $choice -in @("1", "3")
    $doAssets = $choice -in @("2", "3")

    $notesText = ""
    if ($doNotes) {
        $current = (& gh release view $Version --json body --jq ".body") -join "`n"
        $notesText = Edit-Notes $current
        if (-not $notesText) {
            Write-Host "Notes came back empty, so the existing notes will be left alone." -ForegroundColor Yellow
            $doNotes = $false
        }
    }

    $moveTag = $false
    if ($doAssets) {
        $moveTag = (Read-Host "Also move tag $Version to your current commit ($($sha.Substring(0,7)))? (y/N)") -match '^[yY]'
        Build-Assets
    }
    if (-not $doNotes -and -not $doAssets) {
        Write-Host "Nothing to do."
        exit 0
    }

    Write-Host "`nReady to update $Version" -ForegroundColor Yellow
    if ($doNotes) { Write-Host "  - replace release notes" }
    if ($doAssets) { Write-Host "  - replace files: $(Split-Path $script:uciExe -Leaf), $(Split-Path $script:guiZip -Leaf)" }
    if ($moveTag) { Write-Host "  - move tag $Version to $($sha.Substring(0,7))" }
    Write-Host ""
    if ((Read-Host "Apply? (y/N)") -notmatch '^[yY]') {
        Write-Host "Aborted. Nothing changed."
        exit 0
    }

    if ($doAssets) {
        if ($moveTag) {
            Invoke-Checked git @("push", "origin", $branch)
            Invoke-Checked git @("tag", "-f", $Version, $sha)
            Invoke-Checked git @("push", "-f", "origin", "refs/tags/$Version")
        }
        foreach ($name in (& gh release view $Version --json assets --jq ".assets[].name")) {
            if ($name) { Invoke-Checked gh @("release", "delete-asset", $Version, $name, "--yes") }
        }
        Invoke-Checked gh @("release", "upload", $Version, $script:uciExe, $script:guiZip)
    }
    if ($doNotes) { Invoke-Checked gh @("release", "edit", $Version, "--notes-file", $script:notesFile) }

    Remove-Item $script:guiZip, $script:notesFile -Force -ErrorAction SilentlyContinue
    Write-Host "`nDone: $Version updated." -ForegroundColor Green
    exit 0
}

$Prerelease = $Prerelease -or ((Read-Host "Pre-release? (y/N)") -match '^[yY]')

$notesText = Edit-Notes ($NotesTemplate.Replace("vX.X.X", $Version))
if (-not $notesText) { Write-Host "Notes are empty; GitHub will auto-generate them from commits." -ForegroundColor Yellow }

Build-Assets

Write-Host "`nReady to publish $Version" -ForegroundColor Yellow
Write-Host "  - $(Split-Path $script:uciExe -Leaf)"
Write-Host "  - $(Split-Path $script:guiZip -Leaf)"
Write-Host ""
if ((Read-Host "Publish? (y/N)") -notmatch '^[yY]') {
    Write-Host "Aborted. Nothing published."
    exit 0
}

Invoke-Checked git @("push", "origin", $branch)

$ghArgs = @("release", "create", $Version, $script:uciExe, $script:guiZip,
            "--target", $sha, "--title", "Chess++ $Version")
if ($notesText) { $ghArgs += @("--notes-file", $script:notesFile) } else { $ghArgs += "--generate-notes" }
if ($Prerelease) { $ghArgs += "--prerelease" }
Invoke-Checked gh $ghArgs

Remove-Item $script:guiZip, $script:notesFile -Force -ErrorAction SilentlyContinue
Invoke-Checked git @("fetch", "--tags", "origin")
Write-Host "`nDone: $Version published." -ForegroundColor Green
