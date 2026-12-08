# Draws the altimeter's own parts for the three-pointer (design/dashboard.md, #259) into
# assets/dashboard/:
#
#   * altimeter_markings_us.png: the imperial face's numbers as a 0-9 dial, one figure for all three
#     needles. The owner asked for it (2026-12-05: "Agent redraws it 0-9"; it was a 0-30 dial in
#     thousands of feet). It is the metric face (altimeter_markings_de.png) with FT in place of M, so
#     the two read alike, with the same ticks, figures and colours.
#   * altimeter_needle_third.png: the small third needle (tens of thousands). Like every needle it
#     is drawn by the game: this gives its colour and reach (its line in layout.txt), and shows the
#     3 px triangle at its tip that the game draws on its 1 px line.
#
# The owner must add both layers to pixel-dashboard.psd before it is next reconverted, or the
# converter brings back the old 0-30 numbers and its layout.txt drops the third needle.
#
#   powershell -ExecutionPolicy Bypass -File tools/dashboard-art/altimeter.ps1
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$out = (Resolve-Path (Join-Path $PSScriptRoot '..\..\assets\dashboard')).Path

function Color([int]$rgb) { [System.Drawing.Color]::FromArgb(255, ($rgb -shr 16) -band 255, ($rgb -shr 8) -band 255, $rgb -band 255) }
function Save($bitmap, $name) { $bitmap.Save((Join-Path $out "$name.png"), [System.Drawing.Imaging.ImageFormat]::Png); $bitmap.Dispose() }

$ink = Color 0xe6e2cc  # the figures and ticks, and the long needle
$grey = Color 0x807c68 # the half ticks and the unit

# --- The imperial face: the metric one, with FT for M -------------------------------------------
$metric = New-Object System.Drawing.Bitmap (Join-Path $out 'altimeter_markings_de.png')
$face = New-Object System.Drawing.Bitmap $metric
$metric.Dispose()
# The unit sits under the hub, centred on the dial's middle column (21 of 42).
$clear = [System.Drawing.Color]::FromArgb(0, 0, 0, 0)
for ($y = 24; $y -le 30; $y++) { for ($x = 17; $x -le 25; $x++) { $face.SetPixel($x, $y, $clear) } }
$unit = @(
    '###.###',
    '#....#.',
    '##...#.',
    '#....#.',
    '#....#.')
for ($row = 0; $row -lt $unit.Count; $row++) {
    for ($col = 0; $col -lt $unit[$row].Length; $col++) {
        if ($unit[$row][$col] -eq '#') { $face.SetPixel(18 + $col, 25 + $row, $grey) }
    }
}
Save $face 'altimeter_markings_us'

# --- The third needle: 1 px, 15 px from the dial's middle, a 3 px triangle at its tip ------------
$needle = New-Object System.Drawing.Bitmap 3, 15
$needle.SetPixel(1, 0, $ink)
foreach ($x in 0..2) { $needle.SetPixel($x, 1, $ink) }
foreach ($y in 2..14) { $needle.SetPixel(1, $y, $ink) }
Save $needle 'altimeter_needle_third'

Write-Output "altimeter parts written to $out"
