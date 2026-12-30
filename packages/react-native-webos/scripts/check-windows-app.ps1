<#
Installs a packaged app, one whose screen moves, starts it, takes a picture of the screen, closes
it and removes it. Fails when the app ends by itself, stands still, does not close when asked, or
leaves its program behind.

  check-windows-app.ps1 <setup.exe> <app id> <picture.png>
#>
param(
  [Parameter(Mandatory)] [string] $Installer,
  [Parameter(Mandatory)] [string] $AppId,
  [Parameter(Mandatory)] [string] $Picture
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Add-Type -AssemblyName System.Drawing, System.Windows.Forms

$secondsToStart = 25
$secondsToMove = 2

function Save-Screen([string] $File) {
  $screen = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
  $image = [System.Drawing.Bitmap]::new($screen.Width, $screen.Height)
  $graphics = [System.Drawing.Graphics]::FromImage($image)
  $graphics.CopyFromScreen($screen.Location, [System.Drawing.Point]::Empty, $screen.Size)
  $image.Save($File, [System.Drawing.Imaging.ImageFormat]::Png)
  $graphics.Dispose()
  $image.Dispose()
}

$uninstallKey = "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\$AppId"
$log = Join-Path $env:LOCALAPPDATA "$AppId\logs\log.txt"

$setup = Start-Process (Resolve-Path $Installer) -ArgumentList '/S' -Wait -PassThru
if ($setup.ExitCode -ne 0) { throw "The installer ended with $($setup.ExitCode)." }
$installed = Get-ItemProperty $uninstallKey
Write-Output "Installed $($installed.DisplayName) $($installed.DisplayVersion) in $($installed.InstallLocation)"

$app = Start-Process $installed.DisplayIcon -PassThru
Start-Sleep -Seconds $secondsToStart
Get-Content $log -ErrorAction Continue
if ($app.HasExited) { throw "The app ended by itself with $($app.ExitCode)." }
$Picture = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Picture)
$before = [System.IO.Path]::GetTempFileName()
Save-Screen $before
Start-Sleep -Seconds $secondsToMove
Save-Screen $Picture
if ((Get-FileHash $before).Hash -eq (Get-FileHash $Picture).Hash) { throw 'The screen of the app stands still.' }

if (-not $app.CloseMainWindow()) { throw 'The app has no window.' }
if (-not $app.WaitForExit(10000)) { throw 'The app did not close.' }

$uninstaller = Join-Path $installed.InstallLocation 'uninstall.exe'
Start-Process $uninstaller -ArgumentList '/S' -Wait
$left = { (Test-Path $installed.DisplayIcon) -or (Test-Path $uninstallKey) }
for ($i = 0; (& $left) -and $i -lt 20; $i++) { Start-Sleep -Milliseconds 500 }
if (& $left) { throw 'The app is still installed.' }
Write-Output 'Removed'
