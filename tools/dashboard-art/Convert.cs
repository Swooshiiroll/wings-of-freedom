// Turns the dashboard design (a layered PSD, 480 x 80 game pixels: design/dashboard.md) into
// the game's art: one PNG per part and layout.txt. Run it with convert.ps1.
//
// Parts are found by layer name (a trailing ".png" is ignored). Left out: the REFERENCE group,
// GUIDES layers and layers named sample_*. Hidden layers are exported: the game decides what shows.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.IO.Compression;
using System.Runtime.InteropServices;
using System.Text;

public static class DashboardArt {
    static byte[] B;
    static int P;
    static int U8() { return B[P++]; }
    static int U16() { int v = B[P] * 256 + B[P + 1]; P += 2; return v; }
    static int I16() { return (short)U16(); }
    static int I32() { long v = (long)B[P] * 16777216L + B[P + 1] * 65536L + B[P + 2] * 256L + B[P + 3]; P += 4; return unchecked((int)v); }
    static string Ascii(int n) { string s = Encoding.ASCII.GetString(B, P, n); P += n; return s; }

    class Channel { public int Id; public int Length; }
    class Layer {
        public string Name;
        public int Top, Left, Bottom, Right, Section;
        public List<Channel> Channels = new List<Channel>();
        public Dictionary<int, byte[]> Planes = new Dictionary<int, byte[]>();
        public int W { get { return Right - Left; } }
        public int H { get { return Bottom - Top; } }
    }

    static void UnpackBits(byte[] into, int at, int rowBytes, int packed) {
        int end = P + packed, o = at, stop = at + rowBytes;
        while (P < end && o < stop) {
            int n = (sbyte)B[P++];
            if (n >= 0) { for (int i = 0; i <= n && o < stop; i++) into[o++] = B[P++]; }
            else if (n != -128) { byte v = B[P++]; for (int i = 0; i <= -n && o < stop; i++) into[o++] = v; }
        }
        P = end;
    }

    static byte[] Plane(int compression, int w, int h, int length) {
        byte[] plane = new byte[w * h];
        if (compression == 0) { Array.Copy(B, P, plane, 0, Math.Min(plane.Length, length)); P += length; }
        else if (compression == 1) {
            int[] counts = new int[h];
            for (int y = 0; y < h; y++) counts[y] = U16();
            for (int y = 0; y < h; y++) UnpackBits(plane, y * w, w, counts[y]);
        } else {
            using (MemoryStream m = new MemoryStream(B, P + 2, length - 2))
            using (DeflateStream z = new DeflateStream(m, CompressionMode.Decompress)) {
                int got = 0, n;
                while (got < plane.Length && (n = z.Read(plane, got, plane.Length - got)) > 0) got += n;
            }
            if (compression == 3)
                for (int y = 0; y < h; y++)
                    for (int x = 1; x < w; x++) plane[y * w + x] = (byte)(plane[y * w + x] + plane[y * w + x - 1]);
            P += length;
        }
        return plane;
    }

    static List<Layer> Parse(string psd, out int width, out int height) {
        B = File.ReadAllBytes(psd);
        P = 0;
        if (Ascii(4) != "8BPS" || U16() != 1) throw new Exception("not a PSD file");
        P += 6;
        U16(); height = I32(); width = I32();
        int depth = U16(), mode = U16();
        if (depth != 8 || mode != 3) throw new Exception("only 8-bit RGB designs are read");
        int n = I32(); P += n; // colour mode data
        n = I32(); P += n;     // image resources
        I32();                 // layer and mask length
        I32();                 // layer info length
        int count = I16();
        if (count < 0) count = -count;
        List<Layer> layers = new List<Layer>();
        for (int i = 0; i < count; i++) {
            Layer l = new Layer();
            l.Top = I32(); l.Left = I32(); l.Bottom = I32(); l.Right = I32();
            int channels = U16();
            for (int c = 0; c < channels; c++) { int id = I16(); l.Channels.Add(new Channel { Id = id, Length = I32() }); }
            P += 8; // blend mode signature and key
            P += 4; // opacity, clipping, flags, filler
            int extra = I32(), end = P + extra;
            n = I32(); P += n; // mask
            n = I32(); P += n; // blending ranges
            int len = U8(); l.Name = Encoding.UTF8.GetString(B, P, len); P += len;
            P += (4 - ((1 + len) % 4)) % 4;
            while (P + 12 <= end) {
                string sig = Ascii(4);
                if (sig != "8BIM" && sig != "8B64") break;
                string key = Ascii(4);
                int size = I32(), next = P + size;
                if (key == "luni") { int chars = I32(); l.Name = Encoding.BigEndianUnicode.GetString(B, P, chars * 2).TrimEnd('\0'); }
                if (key == "lsct" || key == "lsdk") l.Section = I32();
                P = next;
                if (size % 2 == 1 && P < end && B[P] == 0) P++;
            }
            P = end;
            layers.Add(l);
        }
        foreach (Layer l in layers)
            foreach (Channel c in l.Channels) {
                int start = P, compression = U16();
                if (c.Id >= -1 && l.W > 0 && l.H > 0) l.Planes[c.Id] = Plane(compression, l.W, l.H, c.Length - 2);
                P = start + c.Length;
            }
        return layers;
    }

    static Bitmap Picture(Layer l) {
        Bitmap bmp = new Bitmap(l.W, l.H, PixelFormat.Format32bppArgb);
        byte[] a = l.Planes.ContainsKey(-1) ? l.Planes[-1] : null;
        byte[] px = new byte[l.W * l.H * 4];
        for (int i = 0; i < l.W * l.H; i++) {
            px[i * 4] = l.Planes[2][i]; px[i * 4 + 1] = l.Planes[1][i]; px[i * 4 + 2] = l.Planes[0][i];
            px[i * 4 + 3] = a != null ? a[i] : (byte)255;
        }
        BitmapData d = bmp.LockBits(new Rectangle(0, 0, l.W, l.H), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
        for (int y = 0; y < l.H; y++) Marshal.Copy(px, y * l.W * 4, IntPtr.Add(d.Scan0, y * d.Stride), l.W * 4);
        bmp.UnlockBits(d);
        return bmp;
    }

    // The part's most used solid colour: what the game draws its needles and text with.
    static Color MainColour(Bitmap b) {
        Dictionary<int, int> count = new Dictionary<int, int>();
        int best = 0, most = 0;
        for (int y = 0; y < b.Height; y++)
            for (int x = 0; x < b.Width; x++) {
                Color c = b.GetPixel(x, y);
                if (c.A < 128) continue;
                int key = c.ToArgb(), n;
                count.TryGetValue(key, out n);
                count[key] = ++n;
                if (n > most) { most = n; best = key; }
            }
        return Color.FromArgb(best);
    }

    public static string Run(string psd, string outDir) {
        int width, height;
        List<Layer> layers = Parse(psd, out width, out height);
        Directory.CreateDirectory(outDir);
        foreach (string old in Directory.GetFiles(outDir, "*.png")) File.Delete(old);

        StringBuilder layout = new StringBuilder();
        if (width != 480 || height != 80) throw new Exception("the design must be 480 x 80, not " + width + " x " + height);
        layout.Append("# Made by tools/dashboard-art from " + Path.GetFileName(psd) + ": name x y w h (game pixels), main colour r g b.\n");
        Dictionary<string, bool> seen = new Dictionary<string, bool>();
        List<string> lines = new List<string>();
        int skipping = 0; // inside a REFERENCE group, this deep
        // Top-most first: a group's header, its layers, then its end marker.
        for (int i = layers.Count - 1; i >= 0; i--) {
            Layer l = layers[i];
            if (l.Section == 3) { if (skipping > 0) skipping--; continue; }
            if (l.Section == 1 || l.Section == 2) {
                if (skipping > 0 || l.Name.StartsWith("REFERENCE")) skipping++;
                continue;
            }
            if (skipping > 0 || l.Name.StartsWith("GUIDES") || l.Name.StartsWith("sample_")) continue;
            if (l.W <= 0 || l.H <= 0 || !l.Planes.ContainsKey(0)) continue;
            string name = l.Name.EndsWith(".png") ? l.Name.Substring(0, l.Name.Length - 4) : l.Name;
            foreach (char c in name)
                if (!(char.IsLetterOrDigit(c) || c == '_')) throw new Exception("odd layer name: " + l.Name);
            if (seen.ContainsKey(name)) throw new Exception("two layers named " + name);
            seen[name] = true;
            using (Bitmap picture = Picture(l)) {
                picture.Save(Path.Combine(outDir, name + ".png"), ImageFormat.Png);
                if (name == "panel_background") {
                    Color fill = picture.GetPixel(10, picture.Height / 2);
                    layout.Append("fill " + fill.R + " " + fill.G + " " + fill.B + "\n");
                }
                Color main = MainColour(picture);
                lines.Add(name + " " + l.Left + " " + l.Top + " " + l.W + " " + l.H + " " + main.R + " " + main.G + " " + main.B);
            }
        }
        lines.Sort(StringComparer.Ordinal);
        foreach (string line in lines) layout.Append(line + "\n");
        File.WriteAllText(Path.Combine(outDir, "layout.txt"), layout.ToString(), new UTF8Encoding(false));
        return lines.Count + " parts written to " + outDir;
    }
}
