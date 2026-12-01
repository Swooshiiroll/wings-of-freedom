# Draws the dashboard's lamps (design/dashboard.md) in the pixel art's own colours:
#
#   * the six status lamps (STL, ENG, FUEL, EDGE, DWN, BLST) as flat 15x6 bars with the corners
#     cut and a brass rim: assets/dashboard/lamp_<name>_on.png and _off.png;
#   * the runway (SOS) lamp as a 12 px round bulb: assets/dashboard/runway_lamp_<colour>.png;
#   * the broken glass shown over a bar once you are shot down: assets/damage/lamp_broken_bar.png
#     (the round bulb keeps assets/damage/lamp_broken.png).
#
# Their places are in assets/dashboard/layout.txt, and pixel-dashboard.psd has to carry the same
# layers before it is reconverted, or the converter's layout.txt will drop them back.
#
#   powershell -ExecutionPolicy Bypass -File tools/dashboard-art/lamps.ps1
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$dash = (Resolve-Path (Join-Path $PSScriptRoot '..\..\assets\dashboard')).Path
$dmg = (Resolve-Path (Join-Path $PSScriptRoot '..\..\assets\damage')).Path

function Rgb([int]$r, [int]$g, [int]$b) { [System.Drawing.Color]::FromArgb(255, $r, $g, $b) }
function Save($bitmap, $folder, $name) {
    $bitmap.Save((Join-Path $folder "$name.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    $bitmap.Dispose()
}

$outline = Rgb 0x1a 0x1a 0x14
$rim = Rgb 0x98 0x8b 0x61
$litGlint = Rgb 0xff 0xff 0xeb
$dimGlint = Rgb 0x80 0x7c 0x68
function Dark($c) { Rgb ([int][math]::Floor($c.R / 3)) ([int][math]::Floor($c.G / 3)) ([int][math]::Floor($c.B / 3)) }

# --- The status bars -------------------------------------------------------------------------
#  #############      # outline   = brass rim   o glass   * glint
# #=============#
# #=*oooooooooo=#
# #=ooooooooooo=#
# #=============#
#  #############
$bar = @(
    ' ############# ',
    '#=============#',
    '#=*oooooooooo=#',
    '#=ooooooooooo=#',
    '#=============#',
    ' ############# ')
$amber = Rgb 0xf0 0xbc 0x3c
$red = Rgb 0xde 0x46 0x32
$lamps = [ordered]@{ stall = $amber; engine = $red; fuel = $amber; edge = $amber; down = $red; blast = $red }
foreach ($name in $lamps.Keys) {
    foreach ($lit in $true, $false) {
        $glass = if ($lit) { $lamps[$name] } else { Dark $lamps[$name] }
        $glint = if ($lit) { $litGlint } else { $dimGlint }
        $b = New-Object System.Drawing.Bitmap 15, 6
        for ($y = 0; $y -lt 6; $y++) {
            for ($x = 0; $x -lt 15; $x++) {
                $c = switch ($bar[$y][$x]) {
                    '#' { $outline } '=' { $rim } 'o' { $glass } '*' { $glint } default { $null }
                }
                if ($c -ne $null) { $b.SetPixel($x, $y, $c) }
            }
        }
        Save $b $dash ("lamp_{0}_{1}" -f $name, $(if ($lit) { 'on' } else { 'off' }))
    }
}

# --- The runway bulb: 12 px round, lit in green, yellow or red --------------------------------
foreach ($bulb in @(@('green', (Rgb 0x6e 0xdc 0x5a)), @('yellow', $amber), @('red', (Rgb 0xe8 0x3c 0x2c)))) {
    $b = New-Object System.Drawing.Bitmap 12, 12
    for ($y = 0; $y -lt 12; $y++) {
        for ($x = 0; $x -lt 12; $x++) {
            $d = [math]::Sqrt([math]::Pow($x + 0.5 - 6, 2) + [math]::Pow($y + 0.5 - 6, 2))
            if ($d -gt 6.1) { continue }
            $c = if ($d -gt 5.1) { $outline } elseif ($d -gt 3.3) { $rim } else { $bulb[1] }
            $b.SetPixel($x, $y, $c)
        }
    }
    $b.SetPixel(4, 4, $litGlint)
    Save $b $dash ("runway_lamp_" + $bulb[0])
}

# --- Broken glass over a bar: dark cracks with grey and white glints --------------------------
$crack = @(
    '.......DD...L..',
    '.L.DD.DDD.DD...',
    '...DDDG...D.DD.',
    '..G...DDDDDD.L.',
    '......G.DD.DG..',
    '........G......')
$glassCrack = @{ 'D' = (Rgb 5 6 5); 'G' = (Rgb 0x8c 0x92 0x8e); 'L' = (Rgb 0xec 0xf0 0xec) }
$b = New-Object System.Drawing.Bitmap 15, 6
for ($y = 0; $y -lt 6; $y++) {
    for ($x = 0; $x -lt 15; $x++) {
        $k = [string]$crack[$y][$x]
        if ($glassCrack.ContainsKey($k)) { $b.SetPixel($x, $y, $glassCrack[$k]) }
    }
}
Save $b $dmg 'lamp_broken_bar'

Write-Output "lamps written to $dash and $dmg"
