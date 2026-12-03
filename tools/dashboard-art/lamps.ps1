# Draws the dashboard's lamps (design/dashboard.md) in the pixel art's own colours:
#
#   * the six status lamps (STL, ENG, FUEL, EDGE, DWN, BLST) as flat 15x6 bars with the corners
#     cut and a brass rim: assets/dashboard/lamp_<name>_on.png and _off.png;
#   * the runway (SOS) lamp as the same bar, always lit, in green, yellow or red:
#     assets/dashboard/runway_lamp_<colour>.png, and its word SOS under it, runway_lamp_label.png;
#   * the weapons box (#228): the box, a drum, a name's sample, and the heavy weapons' lamps (a 7x7
#     physical lamp, a 3x3 dot, the 3x7 selected lamp, each lit and out): weapons_*.png;
#   * the broken glass shown over a bar once you are shot down: assets/damage/lamp_broken_bar.png
#     (the jet panel's own round runway lamp keeps assets/damage/lamp_broken.png).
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

# --- The runway lamp: the same bar, always lit, in green, yellow or red -----------------------
foreach ($lamp in @(@('green', (Rgb 0x6e 0xdc 0x5a)), @('yellow', $amber), @('red', (Rgb 0xe8 0x3c 0x2c)))) {
    $b = New-Object System.Drawing.Bitmap 15, 6
    for ($y = 0; $y -lt 6; $y++) {
        for ($x = 0; $x -lt 15; $x++) {
            $c = switch ($bar[$y][$x]) {
                '#' { $outline } '=' { $rim } 'o' { $lamp[1] } '*' { $litGlint } default { $null }
            }
            if ($c -ne $null) { $b.SetPixel($x, $y, $c) }
        }
    }
    Save $b $dash ("runway_lamp_" + $lamp[0])
}

# The word under it, like the status lamps' labels: the game's 3x5 letters, one pixel apart.
$sos = @(
    '.XX..X...XX',
    'X...X.X.X..',
    '.X..X.X..X.',
    '..X.X.X...X',
    'XX...X..XX.')
$ink = Rgb 0xe6 0xe2 0xcc
$b = New-Object System.Drawing.Bitmap 11, 5
for ($y = 0; $y -lt 5; $y++) {
    for ($x = 0; $x -lt 11; $x++) {
        if ($sos[$y][$x] -eq 'X') { $b.SetPixel($x, $y, $ink) }
    }
}
Save $b $dash 'runway_lamp_label'

# --- The weapons box (issue #228): the box, the drums and the heavy weapons' lamps -------------
# The box: the other boxes' look, 64 x 62: fill, a dark top and left edge, a light bottom and right.
$boxFill = Rgb 52 55 37
$boxDark = Rgb 26 26 20
$boxLight = Rgb 104 108 74
$b = New-Object System.Drawing.Bitmap 64, 62
for ($y = 0; $y -lt 62; $y++) {
    for ($x = 0; $x -lt 64; $x++) {
        $c = $boxFill
        if ($y -eq 0 -or $x -eq 0) { $c = $boxDark }
        elseif ($y -eq 61 -or $x -eq 63) { $c = $boxLight }
        $b.SetPixel($x, $y, $c)
    }
}
Save $b $dash 'weapons_background'

# A drum: 7 x 7 and dark; the game draws its digit.
$b = New-Object System.Drawing.Bitmap 7, 7
for ($y = 0; $y -lt 7; $y++) { for ($x = 0; $x -lt 7; $x++) { $b.SetPixel($x, $y, (Rgb 18 19 16)) } }
Save $b $dash 'weapons_drum'

# A name's sample, 100LB, in the game's 3x5 letters: the game draws the names, from the colour.
$sample = @(
    '.X..XXX.XXX.X...XX.',
    'XX..X.X.X.X.X...X.X',
    '.X..X.X.X.X.X...XX.',
    '.X..X.X.X.X.X...X.X',
    'XXX.XXX.XXX.XXX.XX.')
$b = New-Object System.Drawing.Bitmap 19, 5
for ($y = 0; $y -lt 5; $y++) {
    for ($x = 0; $x -lt 19; $x++) {
        if ($sample[$y][$x] -eq 'X') { $b.SetPixel($x, $y, $ink) }
    }
}
Save $b $dash 'weapons_label'

# One lamp per round, 7 x 7, in the status lamps' style: an outline with the corners cut, a 1 px
# brass rim, and 3 x 3 glass with a glint; dull when the round is gone.
$round = @(
    ' ##### ',
    '#=====#',
    '#=*oo=#',
    '#=ooo=#',
    '#=ooo=#',
    '#=====#',
    ' ##### ')
# The same in 3 x 3, for 5 to 16 rounds: glass and a glint, nothing else.
$dot = @('*oo', 'ooo', 'ooo')
# The selected lamp, 3 x 7 and upright: an outline with the corners cut round a column of glass.
$pick = @(' # ', '#*#', '#o#', '#o#', '#o#', '#o#', ' # ')
function Draw-Lamp($rows, $glass, $glint, $name) {
    $h = $rows.Count
    $w = $rows[0].Length
    $b = New-Object System.Drawing.Bitmap $w, $h
    for ($y = 0; $y -lt $h; $y++) {
        for ($x = 0; $x -lt $w; $x++) {
            $c = switch ($rows[$y][$x]) {
                '#' { $outline } '=' { $rim } 'o' { $glass } '*' { $glint } default { $null }
            }
            if ($c -ne $null) { $b.SetPixel($x, $y, $c) }
        }
    }
    Save $b $dash $name
}
foreach ($lit in $true, $false) {
    $glass = if ($lit) { $amber } else { Dark $amber }
    $glint = if ($lit) { $litGlint } else { $dimGlint }
    $state = if ($lit) { 'on' } else { 'off' }
    Draw-Lamp $round $glass $glint "weapons_lamp_$state"
    Draw-Lamp $dot $glass $glint "weapons_dot_$state"
    Draw-Lamp $pick $glass $glint "weapons_pick_$state"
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
