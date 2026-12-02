# Draws a plane's reference drawing in the layout of the game's --model-views, from a plain-text
# reference (the format is at the top of Draw.cs; example.txt shows it). With -Overlay, a
# --model-views PNG of the same scale and size is laid over it, to check the model (Windows):
#   powershell -ExecutionPolicy Bypass -File tools/plane-ref/draw.ps1 reference.txt reference.png
#   powershell -ExecutionPolicy Bypass -File tools/plane-ref/draw.ps1 reference.txt check.png -Overlay views.png
param(
    [Parameter(Mandatory = $true)][string]$Reference,
    [Parameter(Mandatory = $true)][string]$Out,
    [string]$Overlay = ''
)
$ErrorActionPreference = 'Stop'
Add-Type -Path (Join-Path $PSScriptRoot 'Draw.cs') -ReferencedAssemblies System.Drawing
$resolve = { param($p) $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($p) }
$over = if ($Overlay) { & $resolve $Overlay } else { $null }
[PlaneRef]::Run((& $resolve $Reference), (& $resolve $Out), $over)
