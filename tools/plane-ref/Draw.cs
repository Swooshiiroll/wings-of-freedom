// Draws a plane's reference drawing from a plain-text reference, in exactly the layout of the game's
// --model-views (core/raster.hpp, model_views), so the two line up: run it with draw.ps1. With an
// overlay (a --model-views PNG of the same scale and size), the model is laid over the reference
// at 60%, so where they differ shows at a glance.
//
// The reference: one item a line, '#' starts a comment. Numbers are in the model's u (about
// 1.3 ft, design/planes.md, Model scale), with the model's origin where the game's model has it.
//
//   scale 8                  pixels per u, as --views-scale (default 8)
//   half 40                  u from the origin to a panel's edge, as --views-half (default 40)
//   title Boeing P-26A       written over the side view
//   view side|top|front      the panel the lines below draw in, in the model's own axes:
//                              side:  y,z  (y toward the nose, drawn to the left; z up)
//                              top:   x,y  (x toward the right wingtip; y toward the nose, up)
//                              front: x,z  (seen from ahead: the right wing on the left; z up)
//   outline a,b a,b a,b ...  a traced outline, closed (heavy blue)
//   line a,b a,b ...         a traced line, open: panel lines, wing roots (thin blue)
//   dim a,b a,b text         a dimension line, labelled with its real value (red)
//   block Part a0,b0 a1,b1 [label]
//                            a planned block, a rectangle between two corners, by its Part:
//                            Engine, Engine2, LeftWing, RightWing, Fuselage, Tail, Cockpit,
//                            NoseGunner, DorsalGunner, VentralGunner (tinted by part)
//   note a,b text            a note at a point
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;

public static class PlaneRef {
    // The game's layout and colours (core/raster.hpp: ViewsLayout, kViews*).
    const int Margin = 16;
    const uint MarginColour = 0xff57534a;
    const uint Paper = 0xffe9e4d6;
    const uint Minor = 0xffd3cbb6;
    const uint Major = 0xffa99e84;
    const uint Axis = 0xff6b6150;

    static readonly Color Ink = Color.FromArgb(29, 79, 145);
    static readonly Color DimInk = Color.FromArgb(179, 38, 30);
    static readonly Color Text = Color.FromArgb(40, 36, 30);

    static int scale = 8;
    static int half = 40;

    static int PanelPx() { return 2 * half * scale; }

    static float OriginX(int view) { return Margin + view * (PanelPx() + Margin) + half * scale; }
    static float OriginY() { return Margin + half * scale; }

    // A point in a view's own axes, in u, to the sheet's pixels (pixel centres at .5, as the game).
    static PointF ToSheet(int view, float a, float b) {
        float ox = OriginX(view);
        float oy = OriginY();
        float x = view == 1 ? ox + a * scale : ox - a * scale; // side and front run right-to-left
        return new PointF(x, oy - b * scale);
    }

    static int ViewOf(string name, int lineNo) {
        switch (name.ToLowerInvariant()) {
        case "side": return 0;
        case "top": return 1;
        case "front": return 2;
        }
        throw new Exception(string.Format("line {0}: view takes side, top or front", lineNo));
    }

    static Color PartColour(string part, int lineNo) {
        switch (part.ToLowerInvariant()) {
        case "engine":
        case "engine2": return Color.FromArgb(214, 110, 30);
        case "leftwing":
        case "rightwing": return Color.FromArgb(30, 140, 130);
        case "fuselage": return Color.FromArgb(110, 110, 110);
        case "tail": return Color.FromArgb(130, 70, 160);
        case "cockpit": return Color.FromArgb(40, 150, 200);
        case "nosegunner":
        case "dorsalgunner":
        case "ventralgunner": return Color.FromArgb(200, 60, 120);
        }
        throw new Exception(string.Format("line {0}: unknown part '{1}'", lineNo, part));
    }

    static PointF Pair(string s, int lineNo) {
        string[] p = s.Split(',');
        float a, b;
        if (p.Length != 2 ||
            !float.TryParse(p[0], NumberStyles.Float, CultureInfo.InvariantCulture, out a) ||
            !float.TryParse(p[1], NumberStyles.Float, CultureInfo.InvariantCulture, out b)) {
            throw new Exception(string.Format("line {0}: '{1}' isn't a point like 1.5,-2", lineNo, s));
        }
        return new PointF(a, b);
    }

    static int GridRank(int offset, int toward) {
        if (offset % scale != 0) {
            return 0;
        }
        int k = toward * (offset / scale - half);
        if (k == 0) return 3;
        if (k % 10 == 0) return 2;
        return scale >= 4 ? 1 : 0;
    }

    public static void Run(string refPath, string outPath, string overlayPath) {
        string[] lines = File.ReadAllLines(refPath);
        // First the sheet's size and title.
        scale = 8;
        half = 40;
        string title = null;
        for (int i = 0; i < lines.Length; ++i) {
            string[] w = Words(lines[i]);
            if (w.Length >= 2 && w[0] == "scale") scale = int.Parse(w[1], CultureInfo.InvariantCulture);
            if (w.Length >= 2 && w[0] == "half") half = int.Parse(w[1], CultureInfo.InvariantCulture);
            if (w.Length >= 2 && w[0] == "title") title = Rest(lines[i], 1);
        }
        if (scale < 1 || scale > 32 || half < 10 || half > 200) {
            throw new Exception("scale takes 1-32 and half 10-200, as --views-scale and --views-half");
        }
        int p = PanelPx();
        int width = 3 * p + 4 * Margin;
        int height = p + 2 * Margin;

        // The paper and grid, pixel by pixel, exactly as the game draws them.
        uint[] px = new uint[width * height];
        for (int i = 0; i < px.Length; ++i) px[i] = MarginColour;
        uint[] line = { Paper, Minor, Major, Axis };
        for (int view = 0; view < 3; ++view) {
            int left = (int)OriginX(view) - half * scale;
            int top = (int)OriginY() - half * scale;
            for (int y = 0; y < p; ++y) {
                for (int x = 0; x < p; ++x) {
                    int rank = Math.Max(GridRank(x, 1), GridRank(y, -1));
                    px[(top + y) * width + left + x] = line[rank];
                }
            }
        }

        using (Bitmap bmp = new Bitmap(width, height, PixelFormat.Format32bppArgb)) {
            Put(bmp, px);
            using (Graphics g = Graphics.FromImage(bmp)) {
                g.SmoothingMode = SmoothingMode.AntiAlias;
                g.PixelOffsetMode = PixelOffsetMode.Half;
                g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
                using (Font font = new Font("Segoe UI", 9f, GraphicsUnit.Pixel))
                using (Font big = new Font("Segoe UI", 13f, FontStyle.Bold, GraphicsUnit.Pixel))
                using (SolidBrush textBrush = new SolidBrush(Text))
                using (SolidBrush dimBrush = new SolidBrush(DimInk))
                using (Pen outlinePen = new Pen(Ink, 2f))
                using (Pen linePen = new Pen(Ink, 1f))
                using (Pen dimPen = new Pen(DimInk, 1f)) {
                    string[] names = { "SIDE (from the left)", "TOP", "FRONT (from ahead)" };
                    for (int view = 0; view < 3; ++view) {
                        g.DrawString(names[view], big, textBrush,
                                     OriginX(view) - half * scale + 6, OriginY() - half * scale + 4);
                    }
                    if (title != null) {
                        g.DrawString(title, big, textBrush, OriginX(0) - half * scale + 6,
                                     OriginY() - half * scale + 22);
                    }
                    int current = -1;
                    for (int i = 0; i < lines.Length; ++i) {
                        int lineNo = i + 1;
                        string[] w = Words(lines[i]);
                        if (w.Length == 0) continue;
                        string what = w[0];
                        if (what == "scale" || what == "half" || what == "title") continue;
                        if (what == "view") {
                            if (w.Length < 2) throw new Exception(string.Format("line {0}: view takes side, top or front", lineNo));
                            current = ViewOf(w[1], lineNo);
                            continue;
                        }
                        if (current < 0) {
                            throw new Exception(string.Format("line {0}: '{1}' before any 'view'", lineNo, what));
                        }
                        if (what == "outline" || what == "line") {
                            List<PointF> pts = new List<PointF>();
                            for (int k = 1; k < w.Length; ++k) {
                                PointF uv = Pair(w[k], lineNo);
                                pts.Add(ToSheet(current, uv.X, uv.Y));
                            }
                            if (pts.Count < 2) throw new Exception(string.Format("line {0}: {1} needs two points or more", lineNo, what));
                            if (what == "outline") g.DrawPolygon(outlinePen, pts.ToArray());
                            else g.DrawLines(linePen, pts.ToArray());
                        } else if (what == "dim") {
                            if (w.Length < 3) throw new Exception(string.Format("line {0}: dim takes two points and a label", lineNo));
                            PointF a = Pair(w[1], lineNo);
                            PointF b = Pair(w[2], lineNo);
                            PointF sa = ToSheet(current, a.X, a.Y);
                            PointF sb = ToSheet(current, b.X, b.Y);
                            g.DrawLine(dimPen, sa, sb);
                            // Ticks across each end.
                            float dx = sb.X - sa.X, dy = sb.Y - sa.Y;
                            float len = (float)Math.Sqrt(dx * dx + dy * dy);
                            if (len > 0f) {
                                float nx = -dy / len * 4f, ny = dx / len * 4f;
                                g.DrawLine(dimPen, sa.X - nx, sa.Y - ny, sa.X + nx, sa.Y + ny);
                                g.DrawLine(dimPen, sb.X - nx, sb.Y - ny, sb.X + nx, sb.Y + ny);
                            }
                            g.DrawString(Rest(lines[i], 3), font, dimBrush, (sa.X + sb.X) / 2f + 3f,
                                         (sa.Y + sb.Y) / 2f + 2f);
                        } else if (what == "block") {
                            if (w.Length < 4) throw new Exception(string.Format("line {0}: block takes a part and two corners", lineNo));
                            Color c = PartColour(w[1], lineNo);
                            PointF a = ToSheet(current, Pair(w[2], lineNo).X, Pair(w[2], lineNo).Y);
                            PointF b = ToSheet(current, Pair(w[3], lineNo).X, Pair(w[3], lineNo).Y);
                            RectangleF r = RectangleF.FromLTRB(Math.Min(a.X, b.X), Math.Min(a.Y, b.Y),
                                                               Math.Max(a.X, b.X), Math.Max(a.Y, b.Y));
                            using (SolidBrush fill = new SolidBrush(Color.FromArgb(70, c)))
                            using (Pen edge = new Pen(c, 1f)) {
                                g.FillRectangle(fill, r);
                                g.DrawRectangle(edge, r.X, r.Y, r.Width, r.Height);
                            }
                            string label = w.Length > 4 ? Rest(lines[i], 4) : w[1];
                            g.DrawString(label, font, textBrush, r.X + 2f, r.Y + 1f);
                        } else if (what == "note") {
                            if (w.Length < 3) throw new Exception(string.Format("line {0}: note takes a point and text", lineNo));
                            PointF a = Pair(w[1], lineNo);
                            PointF s = ToSheet(current, a.X, a.Y);
                            g.DrawString(Rest(lines[i], 2), font, textBrush, s.X, s.Y);
                        } else {
                            throw new Exception(string.Format("line {0}: unknown item '{1}'", lineNo, what));
                        }
                    }
                }
            }
            if (!string.IsNullOrEmpty(overlayPath)) {
                Overlay(bmp, overlayPath);
            }
            bmp.Save(outPath, ImageFormat.Png);
        }
        Console.WriteLine(string.Format("saved {0} ({1}x{2}, {3} px per u)", outPath, width, height, scale));
    }

    // The model's pixels from a --model-views PNG, at 60% over the reference; its paper, grid and
    // margins are left out, so the reference shows through everywhere else.
    static void Overlay(Bitmap bmp, string path) {
        using (Bitmap loaded = new Bitmap(path))
        using (Bitmap views = loaded.Clone(new Rectangle(0, 0, loaded.Width, loaded.Height),
                                           PixelFormat.Format32bppArgb)) {
            if (views.Width != bmp.Width || views.Height != bmp.Height) {
                throw new Exception(string.Format(
                    "{0} is {1}x{2} but the reference is {3}x{4}: use the same --views-scale and " +
                    "--views-half as the reference's scale and half", path, views.Width, views.Height,
                    bmp.Width, bmp.Height));
            }
            uint[] top = Get(views);
            uint[] under = Get(bmp);
            for (int i = 0; i < under.Length; ++i) {
                uint m = top[i];
                if (m == MarginColour || m == Paper || m == Minor || m == Major || m == Axis) {
                    continue;
                }
                under[i] = Mix(m, under[i], 0.6f);
            }
            Put(bmp, under);
        }
    }

    static uint Mix(uint a, uint b, float t) {
        uint r = (uint)(((a >> 16) & 0xff) * t + ((b >> 16) & 0xff) * (1f - t));
        uint g = (uint)(((a >> 8) & 0xff) * t + ((b >> 8) & 0xff) * (1f - t));
        uint bl = (uint)((a & 0xff) * t + (b & 0xff) * (1f - t));
        return 0xff000000u | (r << 16) | (g << 8) | bl;
    }

    static uint[] Get(Bitmap bmp) {
        Rectangle all = new Rectangle(0, 0, bmp.Width, bmp.Height);
        BitmapData d = bmp.LockBits(all, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
        int[] raw = new int[bmp.Width * bmp.Height];
        for (int y = 0; y < bmp.Height; ++y) {
            Marshal.Copy(IntPtr.Add(d.Scan0, y * d.Stride), raw, y * bmp.Width, bmp.Width);
        }
        bmp.UnlockBits(d);
        uint[] px = new uint[raw.Length];
        for (int i = 0; i < raw.Length; ++i) px[i] = unchecked((uint)raw[i]);
        return px;
    }

    static void Put(Bitmap bmp, uint[] px) {
        Rectangle all = new Rectangle(0, 0, bmp.Width, bmp.Height);
        BitmapData d = bmp.LockBits(all, ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
        int[] raw = new int[px.Length];
        for (int i = 0; i < px.Length; ++i) raw[i] = unchecked((int)px[i]);
        for (int y = 0; y < bmp.Height; ++y) {
            Marshal.Copy(raw, y * bmp.Width, IntPtr.Add(d.Scan0, y * d.Stride), bmp.Width);
        }
        bmp.UnlockBits(d);
    }

    static string[] Words(string line) {
        int hash = line.IndexOf('#');
        string s = hash >= 0 ? line.Substring(0, hash) : line;
        return s.Split(new[] { ' ', '\t' }, StringSplitOptions.RemoveEmptyEntries);
    }

    // The line's text after its first `skip` words, comments removed.
    static string Rest(string line, int skip) {
        string[] w = Words(line);
        return w.Length > skip ? string.Join(" ", w, skip, w.Length - skip) : "";
    }
}
