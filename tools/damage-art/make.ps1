# Draws the cockpit damage art (design/dashboard.md, Cockpit damage) into assets/damage/: cracked
# gauge glass, bullet holes, torn metal, a smashed lamp, the cracked message strip and the canopy
# impacts. Flat solid colours, sharp straight cracks: our own art.
#
#   powershell -ExecutionPolicy Bypass -File tools/damage-art/make.ps1
#
# Don't run it over art you've repainted: put your own versions in custom/damage/ beside the game,
# or edit assets/damage/ and leave this alone. In the canopy impacts, pure magenta (255, 0, 255)
# marks the hole: nothing is drawn there and the world shows through.
param([string]$Out = (Join-Path $PSScriptRoot '..\..\assets\damage'))
$ErrorActionPreference = 'Stop'
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;

public static class DamageArt {
    static readonly Color White = Color.FromArgb(255, 236, 240, 236);
    static readonly Color Grey = Color.FromArgb(255, 140, 146, 142);
    static readonly Color Dark = Color.FromArgb(255, 14, 16, 14);
    static readonly Color Void = Color.FromArgb(255, 5, 6, 5);
    static readonly Color Lip = Color.FromArgb(255, 200, 194, 156);   // torn metal catching light
    static readonly Color Shade = Color.FromArgb(255, 34, 36, 24);    // and in shadow
    static readonly Color Flap = Color.FromArgb(255, 122, 126, 88);
    static readonly Color Magenta = Color.FromArgb(255, 255, 0, 255);

    static Bitmap New(int w, int h) { return new Bitmap(w, h, PixelFormat.Format32bppArgb); }
    static bool Always(int x, int y) { return true; }

    static void Set(Bitmap b, int x, int y, Color c) {
        if (x >= 0 && y >= 0 && x < b.Width && y < b.Height) b.SetPixel(x, y, c);
    }
    static void Line(Bitmap b, double x, double y, double nx, double ny, Color c, Func<int, int, bool> ok) {
        int ax = (int)Math.Floor(x), ay = (int)Math.Floor(y), bx = (int)Math.Floor(nx), by = (int)Math.Floor(ny);
        int dx = Math.Abs(bx - ax), dy = -Math.Abs(by - ay), sx = ax < bx ? 1 : -1, sy = ay < by ? 1 : -1, e = dx + dy;
        while (true) {
            if (ok(ax, ay)) Set(b, ax, ay, c);
            if (ax == bx && ay == by) break;
            int e2 = 2 * e;
            if (e2 >= dy) { e += dy; ax += sx; }
            if (e2 <= dx) { e += dx; ay += sy; }
        }
    }
    static PointF At(double x, double y, double angle, double d) {
        return new PointF((float)(x + Math.Cos(angle) * d), (float)(y + Math.Sin(angle) * d));
    }
    static bool InPoly(PointF[] p, int px, int py) {
        double x = px + 0.5, y = py + 0.5;
        bool inside = false;
        for (int i = 0, j = p.Length - 1; i < p.Length; j = i++)
            if ((p[i].Y > y) != (p[j].Y > y) && x < (p[j].X - p[i].X) * (y - p[i].Y) / (p[j].Y - p[i].Y) + p[i].X)
                inside = !inside;
        return inside;
    }
    static void Fill(Bitmap b, PointF[] p, Color c, Func<int, int, bool> ok) {
        for (int y = 0; y < b.Height; y++)
            for (int x = 0; x < b.Width; x++)
                if (ok(x, y) && InPoly(p, x, y)) b.SetPixel(x, y, c);
    }
    static void Outline(Bitmap b, PointF[] p, Color c, Func<int, int, bool> ok) {
        for (int i = 0; i < p.Length; i++)
            Line(b, p[i].X, p[i].Y, p[(i + 1) % p.Length].X, p[(i + 1) % p.Length].Y, c, ok);
    }
    // A point `d` along a crack's path, so cross pieces start and end on the rays.
    static PointF Along(PointF[] path, double d) {
        for (int i = 1; i < path.Length; i++) {
            double dx = path[i].X - path[i - 1].X, dy = path[i].Y - path[i - 1].Y, len = Math.Sqrt(dx * dx + dy * dy);
            if (d <= len || i == path.Length - 1) {
                double f = len > 0 ? Math.Min(1.0, d / len) : 0;
                return new PointF((float)(path[i - 1].X + dx * f), (float)(path[i - 1].Y + dy * f));
            }
            d -= len;
        }
        return path[path.Length - 1];
    }
    // The star where a round struck: a bright knot with short spikes.
    static void Star(Bitmap b, double cx, double cy, double size, Random r, Func<int, int, bool> ok) {
        double start = r.NextDouble() * 6.28;
        for (int i = 0; i < 8; i++) {
            double a = start + i * Math.PI / 4, len = i % 2 == 0 ? size : size * 0.5;
            var e = At(cx, cy, a, len);
            Line(b, cx, cy, e.X, e.Y, White, ok);
        }
        for (int y = -1; y <= 1; y++)
            for (int x = -1; x <= 1; x++)
                if ((x == 0 || y == 0) && ok((int)cx + x, (int)cy + y)) Set(b, (int)cx + x, (int)cy + y, White);
    }

    // Cracked glass over a gauge w x h: round (a dial, inside its rim) or a box. Variant 0 a
    // starburst, 1 shattered into angular shards.
    static Bitmap Crack(int w, int h, bool round, int variant, int seed) {
        var b = New(w, h);
        var r = new Random(seed);
        Func<int, int, bool> ok = (x, y) => {
            if (x < 0 || y < 0 || x >= w || y >= h) return false;
            if (!round) return x >= 1 && y >= 1 && x < w - 1 && y < h - 1;
            double dx = x + 0.5 - w / 2.0, dy = y + 0.5 - h / 2.0;
            return Math.Sqrt(dx * dx + dy * dy) <= w / 2.0 - (w < 20 ? 2 : 3);
        };
        double reach = Math.Min(w, h) * 0.5;
        bool small = h <= 30;
        double cx = w / 2.0, cy = h / 2.0;
        if (!round && w > h * 2) cx += (r.NextDouble() - 0.5) * w * 0.5;
        double a0 = r.NextDouble() * 6.28;
        double ix = cx + Math.Cos(a0) * reach * 0.34, iy = cy + Math.Sin(a0) * reach * 0.34;
        int rays = variant == 0 ? (small ? 4 : 5) : (small ? 5 : 7);
        var angle = new double[rays];
        double start = r.NextDouble() * 6.28;
        for (int i = 0; i < rays; i++) angle[i] = start + (i + (r.NextDouble() - 0.5) * 0.6) * Math.PI * 2 / rays;
        double far = round ? reach * 2 : w;
        var path = new PointF[rays][];
        for (int i = 0; i < rays; i++) {
            var mid = At(ix, iy, angle[i], reach * (0.45 + r.NextDouble() * 0.3));
            path[i] = new[] { new PointF((float)ix, (float)iy), mid,
                              At(mid.X, mid.Y, angle[i] + (r.NextDouble() - 0.5) * 0.6, far) };
        }
        if (variant == 1) {
            var at = new double[rays];
            for (int i = 0; i < rays; i++) at[i] = reach * (0.45 + r.NextDouble() * 0.45);
            int gone = r.Next(rays);
            for (int i = 0; i < rays; i++) {
                int j = (i + 1) % rays;
                var p = Along(path[i], at[i]); var q = Along(path[j], at[j]);
                if (i == gone || (!small && i == (gone + 3) % rays)) {
                    var shard = new[] { path[i][0], p, q };
                    Fill(b, shard, Void, ok);
                    Outline(b, shard, White, ok);
                } else if (r.NextDouble() < 0.75) {
                    Line(b, p.X, p.Y, q.X, q.Y, Grey, ok);
                }
            }
        }
        for (int i = 0; i < rays; i++) {
            Line(b, ix, iy, path[i][1].X, path[i][1].Y, White, ok);
            Line(b, path[i][1].X, path[i][1].Y, path[i][2].X, path[i][2].Y, variant == 0 || i % 2 == 0 ? White : Grey, ok);
            if (variant == 0 && !small && i % 2 == 0) {
                var br = At(path[i][1].X, path[i][1].Y, angle[i] + 0.9, reach * 0.3);
                Line(b, path[i][1].X, path[i][1].Y, br.X, br.Y, Grey, ok);
            }
        }
        Star(b, ix, iy, small ? 2.5 : 4.5, r, ok);
        for (int i = 0; i < (small ? 2 : 5); i++) {
            var c = At(ix, iy, r.NextDouble() * 6.28, 4 + r.NextDouble() * reach * 0.4);
            if (ok((int)c.X, (int)c.Y)) Set(b, (int)c.X, (int)c.Y, i % 2 == 0 ? White : Grey);
        }
        return b;
    }

    // A bullet hole punched through sheet metal: black core, torn lip lit from the upper left.
    static Bitmap Hole(int seed) {
        var r = new Random(seed);
        var b = New(11, 11);
        var edge = new double[12];
        for (int i = 0; i < 12; i++) edge[i] = 1.7 + r.NextDouble() * 0.9;
        for (int y = 0; y < 11; y++)
            for (int x = 0; x < 11; x++) {
                double dx = x - 5, dy = y - 5, d = Math.Sqrt(dx * dx + dy * dy);
                int s = (int)((Math.Atan2(dy, dx) + Math.PI) / (2 * Math.PI) * 12) % 12;
                if (d <= edge[s]) b.SetPixel(x, y, Void);
                else if (d <= edge[s] + 1.1) b.SetPixel(x, y, dx + dy < 0 ? Lip : Shade);
            }
        for (int i = 0; i < 4; i++) {
            double a = r.NextDouble() * Math.PI * 2, len = 3.5 + r.NextDouble() * 2;
            Line(b, 5 + Math.Cos(a) * 3, 5 + Math.Sin(a) * 3, 5 + Math.Cos(a) * len, 5 + Math.Sin(a) * len,
                 i % 2 == 0 ? Lip : Shade, Always);
        }
        return b;
    }

    // The panel's metal torn open: an angular, irregular hole with peeled flaps.
    static Bitmap Tear(int seed, double radius) {
        var r = new Random(seed);
        var b = New(40, 28);
        double cx = 20, cy = 14;
        var p = new PointF[11];
        double tilt = (r.NextDouble() - 0.5) * 1.2;
        for (int i = 0; i < p.Length; i++) {
            double a = (i + (r.NextDouble() - 0.5) * 0.9) * Math.PI * 2 / p.Length;
            double d = radius * (0.5 + r.NextDouble() * 0.7);
            double ux = Math.Cos(a) * d * 1.35, uy = Math.Sin(a) * d * 0.8;
            p[i] = new PointF((float)(cx + ux * Math.Cos(tilt) - uy * Math.Sin(tilt)),
                              (float)(cy + ux * Math.Sin(tilt) + uy * Math.Cos(tilt)));
        }
        for (int k = 0; k < 2; k++) {
            int i = (r.Next(3) + k * 5) % p.Length;
            var a = p[i]; var z = p[(i + 2) % p.Length];
            double outward = Math.Atan2((a.Y + z.Y) / 2 - cy, (a.X + z.X) / 2 - cx);
            var tip = At((a.X + z.X) / 2, (a.Y + z.Y) / 2, outward + (r.NextDouble() - 0.5), radius * 0.6);
            var flap = new[] { a, tip, z };
            Fill(b, flap, Flap, Always);
            Line(b, a.X, a.Y, tip.X, tip.Y, Lip, Always);
            Line(b, tip.X, tip.Y, z.X, z.Y, Shade, Always);
        }
        Fill(b, p, Void, Always);
        for (int i = 0; i < p.Length; i++) {
            var a = p[i]; var z = p[(i + 1) % p.Length];
            bool lit = (a.X + z.X) / 2 - cx + (a.Y + z.Y) / 2 - cy < 0;
            Line(b, a.X, a.Y, z.X, z.Y, lit ? Lip : Shade, Always);
        }
        return b;
    }

    // A warning lamp with its glass smashed (8 x 8).
    static Bitmap Lamp() {
        var b = New(8, 8);
        for (int y = 1; y < 7; y++)
            for (int x = 1; x < 7; x++)
                if ((x - 4) * (x - 4) + (y - 4) * (y - 4) <= 7) b.SetPixel(x, y, Void);
        b.SetPixel(2, 2, White);
        Line(b, 2, 5, 5, 3, Grey, Always);
        b.SetPixel(6, 6, White);
        return b;
    }

    // A crack across one end of the message strip (52 x 10).
    static Bitmap Strip(int seed) {
        var b = New(52, 10);
        var r = new Random(seed);
        for (int i = 0; i < 5; i++) {
            var e = At(26, 5, i * 1.26 + 0.3, 30);
            Line(b, 26, 5, e.X, e.Y, i % 2 == 0 ? White : Grey, Always);
        }
        Star(b, 26, 5, 3, r, Always);
        return b;
    }

    // One impact on the canopy: long straight rays, angular shard lines, and a see-through hole
    // (magenta) with a white rim.
    static Bitmap Impact(int size, double hole, int rays, int seed) {
        var b = New(size, size);
        var r = new Random(seed);
        double cx = size / 2.0, cy = size / 2.0, half = size / 2.0;
        Action<PointF, PointF, Color> line = (p, q, c) => {
            Line(b, p.X + 1, p.Y + 1, q.X + 1, q.Y + 1, Dark, Always);
            Line(b, p.X, p.Y, q.X, q.Y, c, Always);
        };
        var angle = new double[rays];
        double start = r.NextDouble() * 6.28;
        for (int i = 0; i < rays; i++) angle[i] = start + (i + (r.NextDouble() - 0.5) * 0.6) * Math.PI * 2 / rays;
        var path = new PointF[rays][];
        for (int i = 0; i < rays; i++) {
            var near = At(cx, cy, angle[i], hole * 0.9);
            var mid = At(cx, cy, angle[i] + (r.NextDouble() - 0.5) * 0.15, half * (0.35 + r.NextDouble() * 0.2));
            path[i] = new[] { near, mid, At(mid.X, mid.Y, angle[i] + (r.NextDouble() - 0.5) * 0.4, half * (0.25 + r.NextDouble() * 0.55)) };
        }
        for (int ring = 0; ring < 2; ring++)
            for (int i = 0; i < rays; i++) {
                if (r.NextDouble() < (ring == 0 ? 0.3 : 0.7)) continue;
                double d = half * (ring == 0 ? 0.22 : 0.45);
                line(Along(path[i], d * (0.85 + r.NextDouble() * 0.35)),
                     Along(path[(i + 1) % rays], d * (0.85 + r.NextDouble() * 0.35)), ring == 0 ? White : Grey);
            }
        for (int i = 0; i < rays; i++) {
            line(path[i][0], path[i][1], White);
            line(path[i][1], path[i][2], White);
        }
        var p2 = new PointF[10];
        for (int i = 0; i < p2.Length; i++)
            p2[i] = At(cx, cy, (i + (r.NextDouble() - 0.5) * 0.5) * Math.PI * 2 / p2.Length,
                       hole * (i % 2 == 0 ? 1.0 + r.NextDouble() * 0.35 : 0.55 + r.NextDouble() * 0.2));
        Fill(b, p2, Magenta, Always);
        Func<int, int, bool> outside = (x, y) => !InPoly(p2, x, y);
        for (int i = 0; i < p2.Length; i++) {
            var a = p2[i]; var z = p2[(i + 1) % p2.Length];
            Line(b, a.X + 1, a.Y + 1, z.X + 1, z.Y + 1, Dark, outside);
            Line(b, a.X, a.Y, z.X, z.Y, White, Always);
            if (i % 2 == 0) line(a, At(a.X, a.Y, Math.Atan2(a.Y - cy, a.X - cx), hole * 0.7), White);
        }
        return b;
    }

    static void Save(Bitmap b, string dir, string name) {
        b.Save(Path.Combine(dir, name + ".png"), ImageFormat.Png);
        b.Dispose();
    }

    public static void Make(string dir) {
        string letters = "abcd";
        // a and b are starbursts, c and d shattered
        foreach (int size in new[] {48, 38, 30, 24, 16})
            for (int v = 0; v < 4; v++)
                Save(Crack(size, size, true, v / 2, size * 10 + v + 1), dir, "crack_" + size + "_" + letters[v]);
        for (int v = 0; v < 4; v++)
            Save(Crack(60, 24, false, v / 2, 600 + v), dir, "crack_box_" + letters[v]);
        Save(Crack(76, 76, false, 1, 303), dir, "crack_diagram");
        for (int v = 0; v < 3; v++) Save(Hole(10 + v), dir, "hole_" + letters[v]);
        double[] torn = {8, 9, 11};
        for (int v = 0; v < 3; v++) Save(Tear(41 + v, torn[v]), dir, "tear_" + letters[v]);
        Save(Lamp(), dir, "lamp_broken");
        Save(Strip(9), dir, "strip_crack");
        Save(Impact(204, 13, 11, 13), dir, "canopy_big");
        Save(Impact(168, 11, 10, 37), dir, "canopy_mid");
        Save(Impact(108, 7, 8, 5), dir, "canopy_small");
    }
}
'@
New-Item -ItemType Directory -Force $Out | Out-Null
[DamageArt]::Make((Resolve-Path $Out).Path)
$made = Get-ChildItem $Out -Filter *.png
Write-Output "$($made.Count) pictures in $((Resolve-Path $Out).Path)"
