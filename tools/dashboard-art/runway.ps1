# Draws the runway timer dial (design/base.md) into assets/dashboard/, in the same colours as the
# other dials. Add it to pixel-dashboard.psd before reconverting it, or the converter's layout.txt
# will drop it. Its lamp (the 12 px bulb between this dial and the tachometer) is drawn by
# lamps.ps1, along with the status lamps.
#
#   powershell -ExecutionPolicy Bypass -File tools/dashboard-art/runway.ps1
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$out = (Resolve-Path (Join-Path $PSScriptRoot '..\..\assets\dashboard')).Path

function Color([int]$rgb) { [System.Drawing.Color]::FromArgb(255, ($rgb -shr 16) -band 255, ($rgb -shr 8) -band 255, $rgb -band 255) }
function Save($bitmap, $name) { $bitmap.Save((Join-Path $out "$name.png"), [System.Drawing.Imaging.ImageFormat]::Png); $bitmap.Dispose() }

# The dial: the tachometer's own face, so the two match, with four marks.
$tach = New-Object System.Drawing.Bitmap (Join-Path $out 'tach_face.png')
$face = New-Object System.Drawing.Bitmap $tach
$tach.Dispose()
foreach ($near in 3, 4, 19, 20) {
    foreach ($mid in 11, 12) {
        $face.SetPixel($mid, $near, (Color 0x807c68))
        $face.SetPixel($near, $mid, (Color 0x807c68))
    }
}
Save $face 'runway_face'

# The needle is drawn by the game: this gives its colour and reach.
$needle = New-Object System.Drawing.Bitmap 1, 8
foreach ($y in 0..7) { $needle.SetPixel(0, $y, (Color 0xe6e2cc)) }
Save $needle 'runway_needle'

Copy-Item (Join-Path $out 'tach_hub.png') (Join-Path $out 'runway_hub.png') -Force
Write-Output "runway parts written to $out"
