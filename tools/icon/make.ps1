# Draws the game's app icon (#249): the wing of a Supermarine Spitfire Mk Vb seen from above, in
# the green and grey day-fighter paint of 1941, its roundel in the middle, before a sunburst. Our
# own art. Writes the PNGs and the .ico into assets/icon/.
#   powershell -ExecutionPolicy Bypass -File tools/icon/make.ps1 [-Sky gold|white] [-Out DIR]
#       [-Preview FILE.png]
param(
    [ValidateSet('gold', 'white')][string]$Sky = 'gold',
    [string]$Out = (Join-Path $PSScriptRoot '..\..\assets\icon'),
    [string]$Preview
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

function Rgb([int]$rgb) {
    [Drawing.Color]::FromArgb(255, ($rgb -shr 16) -band 255, ($rgb -shr 8) -band 255, $rgb -band 255)
}

# The wing's colours by map character. A .NET dictionary, since 'G' and 'g' differ.
$ink = New-Object 'System.Collections.Generic.Dictionary[char,System.Drawing.Color]'
foreach ($pair in @(
        @('k', 0x14161c), # outline
        @('F', 0x6b7a5c), @('G', 0x4d5a42), @('f', 0x333c2d), # dark green: lit, flat, panel line
        @('O', 0x9aa7b2), @('o', 0x74818c), @('g', 0x505a64), # ocean grey: lit, flat, panel line
        @('Y', 0xffdc62), @('y', 0xe6a921), # the yellow stripe on the outer leading edge
        @('B', 0x2d4fa6), @('b', 0x1a2d63), @('R', 0xd23d31), @('r', 0x98271f), # the roundel and the gun-port patches
        @('m', 0x858c99), @('n', 0x2b2e36))) { # the cannon barrel
    $ink.Add([char]$pair[0], (Rgb $pair[1]))
}

# The skies: top and bottom of the gradient, the rays' colour and how strong they are.
$skies = @{
    gold  = @{ Top = 0x2561b0; Bottom = 0x6fb4ea; Ray = 0xffe38a; Near = 0.96; Far = 0.78 }
    white = @{ Top = 0x0f2a63; Bottom = 0x3f7cc6; Ray = 0xf2f8ff; Near = 0.48; Far = 0.20 }
}
# How many rays each separately drawn size gets: fewer and wider as it shrinks, and none at 16 px,
# where they would swallow the wing.
$rayCount = @{ 16 = 0; 32 = 8; 48 = 10; 64 = 12 }

# The wing, one map for each size drawn on its own; '.' lets the sky through. The rounded tip is
# at the left edge and the cannon is inboard, to the right.
$maps = @{}
$maps[16] = @(
    '............knk.',
    '............knk.',
    '............knk.',
    '.......kkkkkknkk',
    '..kkkkkYYYYOOOFF',
    'kkYYYYbbbbYOOOGG',
    'YYFGGbBBBBboGGGo',
    'OooobBBRRBBboooo',
    'gooGbBRRRRBboooo',
    'kgfGbBRRRRBboooo',
    '.kkfbBBrrBBbGooo',
    '...kkbBBBBbfGooo',
    '.....kbbbbkkffgg',
    '......kkkk..kkkk',
    '................',
    '................'
)
$maps[32] = @(
    '..........................k.....',
    '.........................knk....',
    '.........................knk....',
    '.........................knk....',
    '.........................knk....',
    '........................kmnk....',
    '........................kmnkkkkk',
    '..............kkkkkkkkkkOmnOFFOO',
    '.........kkkkkYYYYYYYYYOOmnFFFFF',
    '.....kkkkYYYYYyyyyyyFOOooooGGGGG',
    '...kkYYYRyyyFbbbbbbFFOOooooGGGGG',
    '.kkYRyyFFFFbbBBBBBBbbooooOooGGGG',
    'kYYyFFFFFGGbBBBBBBBBbooooOogGGGG',
    'YyOOOoGGGGbBBBRRRRBBBbooOOogoGGG',
    'OOOooooGGGbBBRRRRRRBBbooOOogoooG',
    'OooooooGGGbBBRRRRRRBBbooOOogoooo',
    'ggoooooGGGbBBrRRRRrBBbooOOogoooo',
    'kgggooGGGGbBBrrRRrrBBboooOogoooo',
    '.kgogfffGGbBBBrrrrBBBboooOogoooo',
    '..kgfGGGfffbBBBBBBBBbGGooOoooooo',
    '...kkffGGGGbbBBBBBBbbGGGoogooooo',
    '.....kkfffGGGbbbbbbGfGGffggggggg',
    '.......kkkffffGGGGGGfGGGGGoooooo',
    '..........kkkkfffffGfGGGGGGooooo',
    '..............kkkkkfffffffffgggg',
    '...................kkkkkkkkkkkkk',
    '................................',
    '................................',
    '................................',
    '................................',
    '................................',
    '................................'
)
$maps[48] = @(
    '.......................................k........',
    '......................................knk.......',
    '......................................knk.......',
    '......................................knk.......',
    '......................................knk.......',
    '......................................knk.......',
    '......................................knk.......',
    '......................................knk.......',
    '.....................................kmnnk......',
    '.....................................kmnnk......',
    '................................kkkkkkmnnkkkkkkk',
    '.......................kkkkkkkkkYYOOOOmnnFFFFFOO',
    '.................kkkkkkYYYYYYYYYyyOOOOmnnFFFFFFF',
    '............kkkkkYYYYYYyyyyyyyyyyyOOOOOOOFFFGGGG',
    '........kkkkRYYYYyyyyybbbbyFFFFFOOoooooooGGGGGGG',
    '.....kkkYYYRryyyyyybbbBBBBbbbFFOOOoooooooGGGGGGG',
    '...kkYRRyyyrryFFFFbBBBBBBBBBBbooooooooOooGGGGGGG',
    '..kYYyrryyFFFFFFFbBBBBBBBBBBBBbooooooOOoooGGGGGG',
    'kkYyyyrFFFFFFFGGbBBBBBBBBBBBBBBboooooOOoogGGGGGG',
    'YYyyOOOFFFGGGGGbBBBBBBBBBBBBBBBBbooooOOoogoGGGGG',
    'yyOOOOOoofGGGGGbBBBBBBRRRRBBBBBBbooooOOoogooGGGG',
    'yOOOooooogGGGGGbBBBBBRRRRRRBBBBBboooOOOoogoooGGG',
    'OOooooooogoGGGbBBBBBRRRRRRRRBBBBBbooOOOoogoooooo',
    'goooooooogoGGGbBBBBBRRRRRRRRBBBBBbooOOOoogoooooo',
    'ggooooooogGGGGbBBBBBrRRRRRRrBBBBBboooOOoogoooooo',
    'koggooooogGGGGbBBBBBrRRRRRRrBBBBBboooOOoggoooooo',
    'kggogggoofGGGGGbBBBBBrRRRRrBBBBBbooooOOoggoooooo',
    '.kkgooogffGGGGGbBBBBBBrrrrBBBBBBbooooOOoggoooooo',
    '...kgooGGGffffGbBBBBBBBBBBBBBBBBbGooooOogooooooo',
    '....kggGGGGGGGffbBBBBBBBBBBBBBBbGGooooOogooooooo',
    '.....kkffGGGGGGGGbBBBBBBBBBBBBbGGGGoooOgoooooooo',
    '.......kkfffGGGGGGbBBBBBBBBBBbffGGGGooogoooooooo',
    '.........kkkffGGGGGbbbBBBBbbbGGfGGfffggggggggggg',
    '............kkffffGGGGbbbbGGGGGfGGGGGGoooooooooo',
    '..............kkkkffffGGGGGGGGGfGGGGGGGGoooooooo',
    '..................kkkkfffffGGGGfGGGGGGGGGooooooo',
    '......................kkkkkffffffffGGGGGGGoooooo',
    '...........................kkkkkkkkffffffffggggg',
    '...................................kkkkkkkkkkkkk',
    '................................................',
    '................................................',
    '................................................',
    '................................................',
    '................................................',
    '................................................',
    '................................................',
    '................................................',
    '................................................'
)
$maps[64] = @(
    '................................................................',
    '...................................................kk...........',
    '..................................................kmnk..........',
    '..................................................kmnk..........',
    '..................................................kmnk..........',
    '..................................................kmnk..........',
    '..................................................kmnk..........',
    '..................................................kmnk..........',
    '..................................................kmnk..........',
    '..................................................kmnk..........',
    '.................................................kmmnnk.........',
    '.................................................kmmnnk.........',
    '.................................................kmmnnk.........',
    '.................................................kmmnnk...kkkkkk',
    '.........................................kkkkkkkkkmmnnkkkkFFOOOO',
    '...............................kkkkkkkkkkYYYYYOOOOmmnnOFFFFFFFOO',
    '.........................kkkkkkYYYYYYYYYYyyyyyOOOOmmnnFFFFFFFFFO',
    '....................kkkkkYYYYYYyyyyyyyyyyyyyyyOOOOOOOOFFFFFFFFFF',
    '...............kkkkkYYYYYyyyyyyyyyyyyyyyyyyyyyOoooooooGGGGGGGGGG',
    '............kkkRRRYYyyyyyyyybbbbbbbbFFFFFFOOOOooooooooGGGGGGGGGG',
    '.........kkkYYYrrryyyyyyyybbbBBBBBBbbbFFFFOOOOooooooooGGGGGGGGGG',
    '......kkkRRYyyyrrryyyFFFbbBBBBBBBBBBBBbbFooooooooooooooGGGGGGGGG',
    '....kkYYRrryyyyrrFFFFFFbbBBBBBBBBBBBBBBbboooooooooOooogGGGGGGGGG',
    '..kkYYyyrrryyFFFFFFFFFbbBBBBBBBBBBBBBBBBbbooooooooOooogGGGGGGGGG',
    '.kYYyyyyrrFFFFFFFFFFGbbBBBBBBBBBBBBBBBBBBbbooooooOOoooggGGGGGGGG',
    'kYyyyyyOOFFFFFFGGGGGGbBBBBBBBBBBBBBBBBBBBBbooooooOOoooggoGGGGGGG',
    'YyyyyOOOOOFFfGGGGGGGbBBBBBBBBBBBBBBBBBBBBBBboooooOOoooggooGGGGGG',
    'yyyOOOOOOooofGGGGGGGbBBBBBBBBRRRRRRBBBBBBBBboooooOOoooggoooGGGGG',
    'yyOOOOoooooogGGGGGGbbBBBBBBBRRRRRRRRBBBBBBBbbooooOOoooggooooGGGG',
    'OOOOoooooooogoGGGGGbBBBBBBBRRRRRRRRRRBBBBBBBbooooOOoooggooooooGG',
    'OOoooooooooogoGGGGGbBBBBBBBRRRRRRRRRRBBBBBBBbooooOOoooggoooooooo',
    'gooooooooooogoGGGGGbBBBBBBBRRRRRRRRRRBBBBBBBbooooOOoooggoooooooo',
    'ggoooooooooogoGGGGGbBBBBBBBRRRRRRRRRRBBBBBBBbooooOOOooggoooooooo',
    'koggoooooooogGGGGGGbBBBBBBBrRRRRRRRRrBBBBBBBbooooOOOooggoooooooo',
    'kgooggoooooofGGGGGGbBBBBBBBrRRRRRRRRrBBBBBBBbooooOOOooggoooooooo',
    '.kgooogggooGfGGGGGGbbBBBBBBBrRRRRRRrBBBBBBBbbooooOOOooggoooooooo',
    '..kgoooooggffGGGGGGGbBBBBBBBBrrrrrrBBBBBBBBbooooooOOoogooooooooo',
    '...kggooooGGffffGGGGbBBBBBBBBBBBBBBBBBBBBBBbooooooOOoogooooooooo',
    '....kkgooGGGGGGGfffffbBBBBBBBBBBBBBBBBBBBBbGGoooooOOoogooooooooo',
    '......kggGGGGGGGGGGGGbbBBBBBBBBBBBBBBBBBBbbGGGoooooOoooooooooooo',
    '.......kkffGGGGGGGGGGGbbBBBBBBBBBBBBBBBBbbGGGGGooooOoooooooooooo',
    '.........kkffGGGGGGGGGGbbBBBBBBBBBBBBBBbbfGGGGGooooOggoooooooooo',
    '...........kkfffGGGGGGGGbbBBBBBBBBBBBBbbGfGGGffGoooogooooooooooo',
    '.............kkkfffGGGGGGGbbbBBBBBBbbbGGGfGGGGGfffgggggggggggggg',
    '................kkkfffGGGGGGbbbbbbbbGGGGGfGGGGGGGGGooooooooooooo',
    '...................kkkffffGGGGGGGGGGGGGGGfGGGGGGGGGGoooooooooooo',
    '......................kkkkffffGGGGGGGGGGGfGGGGGGGGGGGGoooooooooo',
    '..........................kkkkffffffGGGGGfGGGGGGGGGGGGGooooooooo',
    '..............................kkkkkkffffffGGGGGGGGGGGGGGoooooooo',
    '....................................kkkkkkfffffffffffGGGGooooooo',
    '..........................................kkkkkkkkkkkfffffgggggg',
    '.....................................................kkkkkkkkkkk',
    '................................................................',
    '................................................................',
    '................................................................',
    '................................................................',
    '................................................................',
    '................................................................',
    '................................................................',
    '................................................................',
    '................................................................',
    '................................................................',
    '................................................................',
    '................................................................'
)

function Mix([int]$a, [int]$b, [double]$t) {
    $r = 0
    foreach ($shift in 16, 8, 0) {
        $from = ($a -shr $shift) -band 255
        $to = ($b -shr $shift) -band 255
        $r = $r -bor ([int][Math]::Round($from + ($to - $from) * $t) -shl $shift)
    }
    $r
}

# The sky in flat bands with an ordered dither between them, and rays from behind the roundel, one
# pointing straight up.
function SkyPixel($sky, [int]$size, [int]$x, [int]$y) {
    $bayer = @(0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5)
    $dither = ($bayer[($y % 4) * 4 + ($x % 4)] + 0.5) / 16.0
    $bands = 6
    $level = [Math]::Floor(($y / ($size - 1.0)) * $bands + $dither)
    $rgb = Mix $sky.Top $sky.Bottom ([Math]::Min(1.0, $level / $bands))
    $dx = $x + 0.5 - $size / 2.0
    $dy = $y + 0.5 - $size / 2.0
    $fromUp = [Math]::Atan2($dx, -$dy)
    if ($rayCount[$size] -gt 0 -and [Math]::Cos($rayCount[$size] * $fromUp) -gt 0.15) {
        $out = [Math]::Min(1.0, [Math]::Sqrt($dx * $dx + $dy * $dy) / ($size * 0.7))
        $step = [Math]::Floor($out * 4 + $dither) / 4.0
        $rgb = Mix $rgb $sky.Ray ($sky.Near + ($sky.Far - $sky.Near) * [Math]::Min(1.0, $step))
    }
    Rgb $rgb
}

function Draw([int]$size, $sky) {
    $map = $maps[$size]
    if ($map.Count -ne $size) { throw "the $size map has $($map.Count) rows" }
    $bitmap = New-Object Drawing.Bitmap $size, $size, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
    for ($y = 0; $y -lt $size; $y++) {
        if ($map[$y].Length -ne $size) { throw "row $y of the $size map is $($map[$y].Length) wide" }
        for ($x = 0; $x -lt $size; $x++) {
            $char = $map[$y][$x]
            if ($char -ceq '.') { $colour = SkyPixel $sky $size $x $y }
            elseif ($ink.ContainsKey($char)) { $colour = $ink[$char] }
            else { throw "the $size map has an unknown character '$char' in row $y" }
            $bitmap.SetPixel($x, $y, $colour)
        }
    }
    $bitmap
}

# A whole-number scale, so every art pixel stays square.
function Scale($source, [int]$by) {
    $w = $source.Width * $by
    $bitmap = New-Object Drawing.Bitmap $w, $w, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
    for ($y = 0; $y -lt $w; $y++) {
        for ($x = 0; $x -lt $w; $x++) {
            $bitmap.SetPixel($x, $y, $source.GetPixel([Math]::Floor($x / $by), [Math]::Floor($y / $by)))
        }
    }
    $bitmap
}

function PngBytes($bitmap) {
    $stream = New-Object IO.MemoryStream
    $bitmap.Save($stream, [Drawing.Imaging.ImageFormat]::Png)
    , $stream.ToArray()
}

# An .ico is a small directory followed by the pictures; Windows takes each one as a PNG.
function WriteIco([string]$path, [int[]]$sizes, $pngs) {
    $stream = New-Object IO.MemoryStream
    $writer = New-Object IO.BinaryWriter $stream
    $writer.Write([uint16]0)
    $writer.Write([uint16]1)
    $writer.Write([uint16]$sizes.Count)
    $offset = 6 + 16 * $sizes.Count
    foreach ($size in $sizes) {
        $edge = [byte]($size % 256) # 0 means 256
        $writer.Write($edge)
        $writer.Write($edge)
        $writer.Write([byte]0)
        $writer.Write([byte]0)
        $writer.Write([uint16]1)
        $writer.Write([uint16]32)
        $writer.Write([uint32]$pngs[$size].Length)
        $writer.Write([uint32]$offset)
        $offset += $pngs[$size].Length
    }
    foreach ($size in $sizes) { $writer.Write([byte[]]$pngs[$size]) }
    $writer.Flush()
    [IO.File]::WriteAllBytes($path, $stream.ToArray())
}

# The review sheet: every size at 1x, and the separately drawn ones at 4x, on a light and a dark
# ground.
function WritePreview([string]$path, $pictures) {
    $sheet = New-Object Drawing.Bitmap 736, 1152
    $g = [Drawing.Graphics]::FromImage($sheet)
    $g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
    $g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::Half
    $top = 0
    foreach ($ground in 0xf1f2f4, 0x202228) {
        $brush = New-Object Drawing.SolidBrush (Rgb $ground)
        $g.FillRectangle($brush, 0, $top, 736, 576)
        $brush.Dispose()
        $x = 16
        foreach ($size in 16, 32, 48, 64, 128, 256) {
            $g.DrawImage($pictures[$size], $x, $top + 16 + 256 - $size, $size, $size)
            $x += $size + 24
        }
        $x = 16
        foreach ($size in 16, 32, 48, 64) {
            $g.DrawImage($pictures[$size], $x, $top + 296 + 256 - 4 * $size, 4 * $size, 4 * $size)
            $x += 4 * $size + 16
        }
        $top += 576
    }
    $g.Dispose()
    $sheet.Save($path, [Drawing.Imaging.ImageFormat]::Png)
    $sheet.Dispose()
}

$null = New-Item -ItemType Directory -Force $Out
$Out = (Resolve-Path $Out).Path
$pictures = @{}
foreach ($size in 16, 32, 48, 64) { $pictures[$size] = Draw $size $skies[$Sky] }
$pictures[128] = Scale $pictures[64] 2
$pictures[256] = Scale $pictures[64] 4
$sizes = [int[]](16, 32, 48, 64, 128, 256)
$pngs = @{}
foreach ($size in $sizes) {
    $pngs[$size] = PngBytes $pictures[$size]
    [IO.File]::WriteAllBytes((Join-Path $Out "icon-$size.png"), $pngs[$size])
}
WriteIco (Join-Path $Out 'wings-of-freedom.ico') $sizes $pngs
if ($Preview) {
    $full = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Preview)
    $null = New-Item -ItemType Directory -Force (Split-Path $full)
    WritePreview $full $pictures
}
foreach ($picture in $pictures.Values) { $picture.Dispose() }
"wrote $($sizes.Count) pictures and wings-of-freedom.ico to $Out ($Sky sky)"
