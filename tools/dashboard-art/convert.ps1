# Turns a dashboard design (PSD) into assets/dashboard (Windows; see Convert.cs):
#   powershell -File tools/dashboard-art/convert.ps1 path\to\design.psd
param([Parameter(Mandatory = $true)][string]$Psd)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$out = Join-Path (Split-Path -Parent (Split-Path -Parent $here)) 'assets\dashboard'
Add-Type -Path (Join-Path $here 'Convert.cs') -ReferencedAssemblies System.Drawing
[DashboardArt]::Run((Resolve-Path $Psd).Path, $out)
