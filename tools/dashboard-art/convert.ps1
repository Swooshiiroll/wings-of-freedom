# Turns a dashboard design (PSD) into assets/dashboard, or with -To another folder under assets (the
# jet panel's is dashboard_jet) (Windows; see Convert.cs):
#   powershell -File tools/dashboard-art/convert.ps1 path\to\design.psd [-To dashboard_jet]
param([Parameter(Mandatory = $true)][string]$Psd, [string]$To = 'dashboard')
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$out = Join-Path (Split-Path -Parent (Split-Path -Parent $here)) "assets\$To"
if (-not (Test-Path $out)) { New-Item -ItemType Directory $out | Out-Null }
Add-Type -Path (Join-Path $here 'Convert.cs') -ReferencedAssemblies System.Drawing
[DashboardArt]::Run((Resolve-Path $Psd).Path, $out)
