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

{DOWNLOADS}

## Notes

- **Windows:** unzip and run `Chess++GUI.exe`. If SmartScreen warns, click **More info**, then **Run anyway**.
- **macOS 13.3+:** unzip and open `Chess++GUI.app`. It isn't notarized, so the first time go to **System Settings > Privacy & Security** and click **Open Anyway**. For the engine, run `xattr -dr com.apple.quarantine Chess++UCI` in Terminal.
- **Android 8 or newer (ARM64):** download the APK on your phone and open it. The first time, Android asks you to allow installs from your browser. It may also offer to scan the app because it hasn't seen it before, which is normal outside the Play Store.
- **Linux (Ubuntu 24.04 or newer):** make the AppImage executable (**Properties > Permissions**, or `chmod +x` on the file), then double-click it.
- The UCI engine is for chess programs such as Arena or Cute Chess: add it there as a new engine.
- Found a bug? Please open an [issue](../../issues).
'@

function Get-Downloads([string]$version) {
    $repo = "$(& gh repo view --json url --jq '.url')".Trim()
    if ($LASTEXITCODE -ne 0 -or -not $repo) { throw "Could not read the repository URL with gh." }
    $systems = @(
        @("Windows 64-bit",      "windows-x86_64", "zip",      "exe"),
        @("Linux x86-64",        "linux-x86_64",   "AppImage", "tar.gz"),
        @("Linux ARM64",         "linux-arm64",    "AppImage", "tar.gz"),
        @("macOS Apple Silicon", "macos-arm64",    "zip",      "zip"),
        @("macOS Intel",         "macos-x86_64",   "zip",      "zip"),
        @("Android ARM64",       "android-arm64",  "apk",      "")
    )
    $rows = @("## Downloads", "", "| System | GUI | UCI engine |", "| --- | --- | --- |")
    foreach ($s in $systems) {
        $files = @("chess-gui-$version-$($s[1]).$($s[2])")
        $files += if ($s[3]) { "chess-uci-$version-$($s[1]).$($s[3])" } else { "" }
        $cells = foreach ($f in $files) {
            if ($f) { "[$f]($repo/releases/download/$version/$f)" } else { "-" }
        }
        $rows += "| $($s[0]) | $($cells[0]) | $($cells[1]) |"
    }
    return $rows -join "`n"
}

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

function Start-Build {
    Invoke-Checked gh @("workflow", "run", "release.yml", "--ref", $Version, "-f", "tag=$Version")
    Write-Host "`nBuilding on GitHub. Follow it with: gh run watch"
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

    $moveTag = $false
    if ($doAssets) {
        $moveTag = (Read-Host "Also move tag $Version to your current commit ($($sha.Substring(0,7)))? (y/N)") -match '^[yY]'
    }

    $notesText = ""
    if ($doNotes) {
        $current = (& gh release view $Version --json body --jq ".body") -join "`n"
        if ($moveTag) {
            $table = (Get-Downloads $Version) + "`n`n"
            $current = [regex]::Replace($current, '(?ms)^## Downloads.*?(?=^## |\z)', { $table })
        }
        $notesText = Edit-Notes $current
        if (-not $notesText) {
            Write-Host "Notes came back empty, so the existing notes will be left alone." -ForegroundColor Yellow
            $doNotes = $false
        }
    }

    if (-not $doNotes -and -not $doAssets) {
        Write-Host "Nothing to do."
        exit 0
    }

    Write-Host "`nReady to update $Version" -ForegroundColor Yellow
    if ($doNotes) { Write-Host "  - replace release notes" }
    if ($doAssets) { Write-Host "  - rebuild and replace the files" }
    if ($moveTag) { Write-Host "  - move tag $Version to $($sha.Substring(0,7))" }
    Write-Host ""
    if ((Read-Host "Apply? (y/N)") -notmatch '^[yY]') {
        Write-Host "Aborted. Nothing changed."
        exit 0
    }

    if ($moveTag) {
        Invoke-Checked git @("push", "origin", $branch)
        Invoke-Checked git @("tag", "-f", $Version, $sha)
        Invoke-Checked git @("push", "-f", "origin", "refs/tags/$Version")
    }
    if ($doNotes) { Invoke-Checked gh @("release", "edit", $Version, "--notes-file", $script:notesFile) }
    if ($doAssets) { Start-Build }

    Remove-Item $script:notesFile -Force -ErrorAction SilentlyContinue
    Write-Host "`nDone: $Version updated." -ForegroundColor Green
    exit 0
}

$Prerelease = $Prerelease -or ((Read-Host "Pre-release? (y/N)") -match '^[yY]')

$notesText = Edit-Notes ($NotesTemplate.Replace("vX.X.X", $Version).Replace("{DOWNLOADS}", (Get-Downloads $Version)))
if (-not $notesText) { Write-Host "Notes are empty; GitHub will auto-generate them from commits." -ForegroundColor Yellow }

Write-Host "`nReady to publish $Version from $($sha.Substring(0,7))" -ForegroundColor Yellow
Write-Host "  - GitHub builds Windows, Linux, macOS and Android"
Write-Host "  - the release stays a draft until all of them succeed"
Write-Host ""
if ((Read-Host "Publish? (y/N)") -notmatch '^[yY]') {
    Write-Host "Aborted. Nothing published."
    exit 0
}

Invoke-Checked git @("push", "origin", $branch)
Invoke-Checked git @("tag", "-f", $Version, $sha)
Invoke-Checked git @("push", "-f", "origin", "refs/tags/$Version")

$ghArgs = @("release", "create", $Version, "--draft", "--verify-tag", "--title", "Chess++ $Version")
if ($notesText) { $ghArgs += @("--notes-file", $script:notesFile) } else { $ghArgs += "--generate-notes" }
if ($Prerelease) { $ghArgs += "--prerelease" }
Invoke-Checked gh $ghArgs
Start-Build

Remove-Item $script:notesFile -Force -ErrorAction SilentlyContinue
