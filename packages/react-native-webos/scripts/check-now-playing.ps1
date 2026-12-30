<#
Reads the panel in which Windows shows what plays, and uses its buttons. Fails when no app shows a
film there, or when the film does not go where the panel sends it, pause or play.

  powershell -File check-now-playing.ps1 <title of the film>

It needs Windows PowerShell: a later one does not read the runtime types of Windows.
#>
param([Parameter(Mandatory)] [string] $Title)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Add-Type -AssemblyName System.Runtime.WindowsRuntime

$managerType = [Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager, Windows.Media.Control, ContentType = WindowsRuntime]
$propertiesType = [Windows.Media.Control.GlobalSystemMediaTransportControlsSessionMediaProperties, Windows.Media.Control, ContentType = WindowsRuntime]
$asTask = [System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
  $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and
  $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1'
}

function Wait-Operation($Operation, [type] $Result) {
  $task = $asTask.MakeGenericMethod($Result).Invoke($null, @($Operation))
  if (-not $task.Wait(10000)) { throw 'Windows does not answer.' }
  $task.Result
}

function Wait-Until([scriptblock] $Condition, [string] $Problem) {
  for ($i = 0; -not (& $Condition); $i++) {
    if ($i -eq 20) { throw $Problem }
    Start-Sleep -Milliseconds 500
  }
}

function Get-Status {
  $session.GetPlaybackInfo().PlaybackStatus.ToString()
}

$manager = Wait-Operation ($managerType::RequestAsync()) $managerType
$session = $manager.GetCurrentSession()
if ($null -eq $session) { throw 'Windows shows nothing that plays.' }

$properties = Wait-Operation ($session.TryGetMediaPropertiesAsync()) $propertiesType
$timeline = $session.GetTimelineProperties()
Write-Output "$($session.SourceAppUserModelId): '$($properties.Title)', $(Get-Status), $($timeline.Position) of $($timeline.EndTime)"
if ($properties.Title -ne $Title) { throw "Windows does not show '$Title'." }

$asked = [timespan]::FromSeconds(5)
if (-not (Wait-Operation ($session.TryPauseAsync()) ([bool]))) { throw 'The panel cannot pause.' }
Wait-Until { (Get-Status) -eq 'Paused' } 'The film did not pause.'
if (-not (Wait-Operation ($session.TryChangePlaybackPositionAsync($asked.Ticks)) ([bool]))) { throw 'The panel cannot move the film.' }
Wait-Until { [math]::Abs(($session.GetTimelineProperties().Position - $asked).TotalSeconds) -lt 1 } 'The film did not move.'
if (-not (Wait-Operation ($session.TryPlayAsync()) ([bool]))) { throw 'The panel cannot play.' }
Wait-Until { (Get-Status) -eq 'Playing' } 'The film did not play again.'
Write-Output 'The panel pauses, moves and plays the film'
