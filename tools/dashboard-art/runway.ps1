# Draws the runway timer dial and lamp (design/base.md) into assets/dashboard/, in the same
# colours as the other dials and lamps. Add them to pixel-dashboard.psd before reconverting it, or
# the converter's layout.txt will drop them.
#
#   powershell -ExecutionPolicy Bypass -File tools/dashboard-art/runway.ps1
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$out = (Resolve-Path (Join-Path $PSScriptRoot '..\..\assets\dashboard')).Path

function Color([int]$rgb) { [System.Drawing.Color]::FromArgb(255, ($rgb -shr 16) -band 255, ($rgb -shr 8) -band 255, $rgb -band 255) }
function Save($bitmap, $name) { $bitmap.Save((Join-Path $out "$name.png"), [System.Drawing.Imaging.ImageFormat]::Png); $bitmap.Dispose() }

# The dial: dark outline, brass rim lit from the upper left, dark face, four marks.
$face = New-Object System.Drawing.Bitmap 16, 16
foreach ($y in 0..15) {
    foreach ($x in 0..15) {
        $dx = $x + 0.5 - 8; $dy = $y + 0.5 - 8
        $d = [Math]::Sqrt($dx * $dx + $dy * $dy)
        if ($d -gt 8.0) { continue }
        if ($d -gt 7.0) { $face.SetPixel($x, $y, (Color 0x1a1a14)) }
        elseif ($d -gt 5.8) { $face.SetPixel($x, $y, (Color $(if ($dx + $dy -lt 0) { 0xc4b684 } else { 0x988b61 }))) }
        else { $face.SetPixel($x, $y, (Color 0x121310)) }
    }
}
foreach ($mark in @(@(7, 3), @(8, 3), @(12, 7), @(12, 8), @(7, 12), @(8, 12), @(3, 7), @(3, 8))) {
    $face.SetPixel($mark[0], $mark[1], (Color 0x807c68))
}
Save $face 'runway_face'

# The needle is drawn by the game: this gives its colour and reach.
$needle = New-Object System.Drawing.Bitmap 1, 6
foreach ($y in 0..5) { $needle.SetPixel(0, $y, (Color 0xe6e2cc)) }
Save $needle 'runway_needle'

$hub = New-Object System.Drawing.Bitmap 2, 2
foreach ($y in 0..1) { foreach ($x in 0..1) { $hub.SetPixel($x, $y, (Color 0x988b61)) } }
Save $hub 'runway_hub'

# The lamps: the warning lamps' shape in green, yellow and red.
$base = New-Object System.Drawing.Bitmap (Join-Path $out 'lamp_stall_on.png')
foreach ($lamp in @(@('green', 0x6edc5a), @('yellow', 0xf0bc3c), @('red', 0xe83c2c))) {
    $b = New-Object System.Drawing.Bitmap $base.Width, $base.Height
    foreach ($y in 0..($base.Height - 1)) {
        foreach ($x in 0..($base.Width - 1)) {
            $c = $base.GetPixel($x, $y)
            if ($c.A -ne 0 -and $c.R -eq 0xf0 -and $c.G -eq 0xbc) { $b.SetPixel($x, $y, (Color $lamp[1])) }
            else { $b.SetPixel($x, $y, $c) }
        }
    }
    Save $b "runway_lamp_$($lamp[0])"
}
$base.Dispose()
Write-Output "runway parts written to $out"
