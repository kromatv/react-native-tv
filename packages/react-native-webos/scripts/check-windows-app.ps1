<#
Installs a packaged app, one whose screen moves, starts it and takes a picture of the screen, then
has it update itself to another build of the same app, starts that, takes its picture and removes
it. Fails when the app ends by itself, stands still, shows a test picture for a film, does not close
when asked, does not update, does not obey the panel in which Windows shows what plays, or leaves
its program behind.

  check-windows-app.ps1 <setup.exe> <update.exe> <update.pub> <app id> <directory of the pictures> <title>

`<update.exe>.minisig` signs the update as version 99.0.0, an app that plays the film `<title>`.
#>
param(
  [Parameter(Mandatory)] [string] $Installer,
  [Parameter(Mandatory)] [string] $Update,
  [Parameter(Mandatory)] [string] $PublicKey,
  [Parameter(Mandatory)] [string] $AppId,
  [Parameter(Mandatory)] [string] $Pictures,
  [Parameter(Mandatory)] [string] $FilmTitle
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Add-Type -AssemblyName System.Drawing, System.Windows.Forms

$updateVersion = '99.0.0'
$port = 8917
$uninstallKey = "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\$AppId"
$data = Join-Path $env:LOCALAPPDATA $AppId
$log = Join-Path $data 'logs\log.txt'
$Update = Resolve-Path $Update
$Pictures = Resolve-Path $Pictures

function Save-Screen([string] $File) {
  $screen = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
  $image = [System.Drawing.Bitmap]::new($screen.Width, $screen.Height)
  $graphics = [System.Drawing.Graphics]::FromImage($image)
  $graphics.CopyFromScreen($screen.Location, [System.Drawing.Point]::Empty, $screen.Size)
  $image.Save($File, [System.Drawing.Imaging.ImageFormat]::Png)
  $graphics.Dispose()
  $image.Dispose()
}

function Wait-Until([scriptblock] $Condition, [int] $Seconds, [string] $Problem) {
  for ($i = 0; -not (& $Condition); $i++) {
    if ($i -eq 2 * $Seconds) {
      Get-Content $log -ErrorAction Continue
      throw $Problem
    }
    Start-Sleep -Milliseconds 500
  }
}

function Close-App([System.Diagnostics.Process] $App) {
  if (-not $App.CloseMainWindow()) { throw 'The app has no window.' }
  if (-not $App.WaitForExit(10000)) { throw 'The app did not close.' }
}

function Test-NowPlaying {
  powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'check-now-playing.ps1') $FilmTitle
  if ($LASTEXITCODE -ne 0) { throw 'The panel of Windows does not follow the film.' }
}

function Show-App([string] $Program, [string] $Picture, [scriptblock] $Then = {}) {
  $app = Start-Process $Program -PassThru
  Start-Sleep -Seconds 25
  Get-Content $log -ErrorAction Continue
  if ($app.HasExited) { throw "The app ended by itself with $($app.ExitCode)." }
  if (Select-String -Path $log -Pattern 'test picture' -Quiet) { throw 'The film does not play.' }
  $before = [System.IO.Path]::GetTempFileName()
  Save-Screen $before
  Start-Sleep -Seconds 2
  Save-Screen (Join-Path $Pictures $Picture)
  if ((Get-FileHash $before).Hash -eq (Get-FileHash (Join-Path $Pictures $Picture)).Hash) {
    throw 'The screen of the app stands still.'
  }
  & $Then
  Close-App $app
}

function Publish-Update([string] $Directory) {
  Copy-Item $Update (Join-Path $Directory 'setup.exe')
  $signature = [System.IO.File]::ReadAllBytes("$Update.minisig")
  @{
    version   = $updateVersion
    platforms = @{
      'windows-x86_64' = @{
        url       = "http://127.0.0.1:$port/setup.exe"
        signature = [System.Convert]::ToBase64String($signature)
      }
    }
  } | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $Directory 'latest.json')
}

function Set-Updates([string] $Location, [string] $Version) {
  $file = Join-Path $Location 'res\react-native-webos.json'
  $config = Get-Content $file -Raw | ConvertFrom-Json -AsHashtable
  $config['updates'] = @{
    feed      = "http://127.0.0.1:$port/latest.json"
    publicKey = (Get-Content $PublicKey)[1]
    version   = $Version
  }
  $config | ConvertTo-Json -Depth 4 | Set-Content $file
}

$setup = Start-Process (Resolve-Path $Installer) -ArgumentList '/S' -Wait -PassThru
if ($setup.ExitCode -ne 0) { throw "The installer ended with $($setup.ExitCode)." }
$installed = Get-ItemProperty $uninstallKey
Write-Output "Installed $($installed.DisplayName) $($installed.DisplayVersion) in $($installed.InstallLocation)"
Show-App $installed.DisplayIcon 'installed.png'

$served = New-Item -ItemType Directory (Join-Path ([System.IO.Path]::GetTempPath()) ([guid]::NewGuid()))
Publish-Update $served
Set-Updates $installed.InstallLocation $installed.DisplayVersion
$arguments = '-m', 'http.server', $port, '--bind', '127.0.0.1', '--directory', "`"$served`""
$server = Start-Process python -ArgumentList $arguments -PassThru -WindowStyle Hidden
try {
  $app = Start-Process $installed.DisplayIcon -PassThru
  Wait-Until { Test-Path (Join-Path $data "updates\$updateVersion.exe") } 60 'The app did not download its update.'
} finally {
  Stop-Process $server
}
$bundle = Join-Path $installed.InstallLocation 'res\index.windows.hbc'
$old = (Get-FileHash $bundle).Hash
Close-App $app
$isUpdated = {
  -not (Get-Process $updateVersion -ErrorAction Ignore) -and (Test-Path $bundle) -and (Get-FileHash $bundle).Hash -ne $old
}
Wait-Until $isUpdated 60 'The app did not install its update.'
Write-Output 'Updated'
Show-App $installed.DisplayIcon 'updated.png' { Test-NowPlaying }

Start-Process (Join-Path $installed.InstallLocation 'uninstall.exe') -ArgumentList '/S' -Wait
Wait-Until { -not ((Test-Path $installed.DisplayIcon) -or (Test-Path $uninstallKey)) } 10 'The app is still installed.'
if (Test-Path (Join-Path $data 'updates')) { throw 'The app left its update behind.' }
Write-Output 'Removed'
