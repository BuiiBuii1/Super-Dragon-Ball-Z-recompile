// The launcher's pictures, made on this PC from the player's own game: its logo, the select screen's Earth and Goku, and the main menu's clouds.
// They belong to the game, so they are never passed on with the launcher.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace Sdbz
{
    static class ArtMaker
    {
        public static readonly string[] Files = { "space.jpg", "goku.png", "clouds.png", "logo.png" };
        public static bool Complete(string art) { return Files.All(f => File.Exists(Path.Combine(art, f))); }

        class Pic { public int W, H; public byte[] P; }   // BGRA

        // null when it worked, otherwise what went wrong
        public static string Make(string root, string iso)
        {
            string shots = Path.Combine(root, @"games\sdbz\shots\art"), art = Path.Combine(root, @"launcher\art");
            try
            {
                Directory.CreateDirectory(shots); foreach (string f in Directory.GetFiles(shots)) File.Delete(f);
                string ini = Path.Combine(shots, "settings.ini"); File.WriteAllText(ini, "[recomp]\r\nresolution = 1920x1440\r\nscreen_mode = Windowed\r\naspect = 4:3\r\nfps = 30\r\nretime = Off\r\ngsdx_api = " + Api(root) + "\r\n");
                // the game always runs the same way from an empty memory card, so these steps are the same moments on every PC
                string press = string.Concat(new[] { 360, 480, 680, 800, 920, 2420, 2640 }.Select(n => " --press " + n + ":cross:6")) + string.Concat(new[] { 1700, 1860, 2020, 2180 }.Select(n => " --press " + n + ":start:6"));
                ProcessStartInfo i = new ProcessStartInfo(Path.Combine(root, @"build\native-sdbz\ps2run.exe"), @"games\sdbz\disc\SLUS_214.42 --disc """ + iso + @""" --ntsc --memcard games\sdbz\shots\art\card.ps2 --frames 2716 --frames-dir games\sdbz\shots\art --frame-every 210" + press) { UseShellExecute = false, CreateNoWindow = true, WorkingDirectory = root };
                foreach (string k in i.EnvironmentVariables.Keys.Cast<string>().Where(k => k.StartsWith("PS2_", StringComparison.OrdinalIgnoreCase)).ToList()) i.EnvironmentVariables.Remove(k);
                i.EnvironmentVariables["PS2_FRAME_RANGE"] = "2712,2714"; i.EnvironmentVariables["PS2_GS"] = "off"; i.EnvironmentVariables["PS2_NO_RETIME"] = "1"; i.EnvironmentVariables["PS2_SETTINGS"] = ini;
                i.EnvironmentVariables["PS2_GS_BACKEND"] = "gsdx"; i.EnvironmentVariables["PS2_GS_BACKEND_BIN"] = Path.Combine(root, @"build\native-sdbz\gsdx\pcsx2-gsrunner.exe");
                using (Process p = Process.Start(i))
                    if (!p.WaitForExit(180000)) { try { Process.Start(new ProcessStartInfo("taskkill.exe", "/t /f /pid " + p.Id) { UseShellExecute = false, CreateNoWindow = true }).WaitForExit(); } catch { } return "the game took too long"; }
                foreach (int n in new[] { 2100, 2310, 2712, 2714 }) if (!File.Exists(Shot(shots, n))) return "the game made no pictures";

                Pic logo = Logo(Load(shots, 2100)), clouds = Clouds(Load(shots, 2310)), without = Load(shots, 2714), goku = Goku(Load(shots, 2712), without);
                Directory.CreateDirectory(art);
                Jpeg(Size(Part(Mirror(without), 0, 130, 1920, 1125), 0, 0, 0, 0, 1680, 984, true), Path.Combine(art, "space.jpg"), 90);   // Earth to the right, behind Goku
                Png(Size(goku, 0, 0, 0, 0, goku.W * 2 / 3, goku.H * 2 / 3, false), Path.Combine(art, "goku.png"));
                Png(Size(clouds, 0, 0, 0, 0, 1680, clouds.H * 1680 / clouds.W, false), Path.Combine(art, "clouds.png"));
                Png(Size(logo, 0, 0, 0, 0, logo.W * 2 / 3, logo.H * 2 / 3, false), Path.Combine(art, "logo.png"));
                return Complete(art) ? null : "a picture is missing";
            }
            catch (Exception e) { return e.Message; }
            finally { try { foreach (string f in Directory.GetFiles(shots, "*.ppm")) File.Delete(f); File.Delete(Path.Combine(shots, "card.ps2")); } catch { } }
        }

        static Pic Load(string d, int n) { Pic p = Read(Shot(d, n)); return p.W == 1920 && p.H == 1440 ? p : Size(p, 0, 0, 0, 0, 1920, 1440, true); }
        static Pic Mirror(Pic p) { Pic r = new Pic { W = p.W, H = p.H, P = new byte[p.P.Length] }; for (int y = 0; y < p.H; ++y) for (int x = 0; x < p.W; ++x) Buffer.BlockCopy(p.P, (y * p.W + x) * 4, r.P, (y * p.W + p.W - 1 - x) * 4, 4); return r; }

        // ---- cutting out ----

        // Goku is what differs between the select screen with him and without.
        static Pic Goku(Pic on, Pic off)
        {
            int w = on.W, h = on.H; bool[] m = new bool[w * h];
            for (int k = 0; k < m.Length; ++k) m[k] = Math.Max(Math.Abs(on.P[k * 4] - off.P[k * 4]), Math.Max(Math.Abs(on.P[k * 4 + 1] - off.P[k * 4 + 1]), Math.Abs(on.P[k * 4 + 2] - off.P[k * 4 + 2]))) > 10;
            m = Grow(Grow(m, w, h, 2, true), w, h, 2, false);
            bool[] seen = new bool[m.Length], him = new bool[m.Length]; for (int k = 0; k < him.Length; ++k) him[k] = true;
            for (int k = 0; k < m.Length; ++k) if (!m[k] && !seen[k]) { List<int> gap = Spot(m, seen, w, h, k, false); if (gap.Count > 1500) foreach (int q in gap) him[q] = false; }   // small ones only have the same colour
            m = Grow(Grow(him, w, h, 3, false), w, h, 3, true); m = Biggest(m, w, h);
            return Mirror(Soft(on, Grow(m, w, h, 1, false), .9));
        }

        // The emblem: its red frame, black drawing and white edges stop the rock around it from being taken along.
        static Pic Logo(Pic title)
        {
            Pic t = Part(title, 440, 60, 1100, 1050); int w = t.W, h = t.H; bool[] m = new bool[w * h];
            for (int k = 0; k < m.Length; ++k)
            {
                int b = t.P[k * 4], g = t.P[k * 4 + 1], r = t.P[k * 4 + 2]; double l = .299 * r + .587 * g + .114 * b;
                m[k] = (r > 90 && g < 50) || l < 34 || l > 222;
            }
            m = Filled(Grow(m, w, h, 1, true), w, h); m = Grow(Grow(m, w, h, 4, false), w, h, 4, true);
            return Soft(t, Biggest(m, w, h), 1);
        }

        // The golden clouds along the bottom of the main menu: from the bottom up to where the gold ends.
        static Pic Clouds(Pic menu)
        {
            Pic c = Part(menu, 0, 1000, 1920, 440); int w = c.W, h = c.H; bool[] m = new bool[w * h];
            for (int x = 0; x < w; ++x)
            {
                int top = h - 1, miss = 0;
                for (int y = h - 1; y >= 0 && miss < 5; --y)
                {
                    int k = (y * w + x) * 4, b = c.P[k], g = c.P[k + 1], r = c.P[k + 2];
                    if ((r > 165 && r - b > 85 && g > 95) || (r > 150 && r - b > 100 && g < 130)) { top = y; miss = 0; } else ++miss;
                }
                for (int y = top; y < h; ++y) m[y * w + x] = true;
            }
            float[] near = new float[m.Length]; for (int k = 0; k < m.Length; ++k) near[k] = m[k] ? 1 : 0;
            near = Blur(near, w, h, 6); for (int k = 0; k < m.Length; ++k) m[k] = near[k] > .5f;   // no thin spikes
            return Soft(c, m, .8);
        }

        static bool[] Grow(bool[] a, int w, int h, int r, bool more)   // more: every spot gets r bigger, otherwise r smaller
        {
            for (int turn = 0; turn < 2; ++turn)
            {
                bool[] o = new bool[a.Length];
                for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
                {
                    bool v = !more;
                    for (int k = -r; k <= r && v != more; ++k) { int xx = turn == 0 ? x + k : x, yy = turn == 0 ? y : y + k; if (xx >= 0 && yy >= 0 && xx < w && yy < h && a[yy * w + xx] == more) v = more; }
                    o[y * w + x] = v;
                }
                a = o;
            }
            return a;
        }
        static List<int> Spot(bool[] a, bool[] seen, int w, int h, int from, bool what)
        {
            List<int> all = new List<int> { from }; seen[from] = true;
            for (int n = 0; n < all.Count; ++n)
            {
                int k = all[n], x = k % w;
                if (x > 0 && !seen[k - 1] && a[k - 1] == what) { seen[k - 1] = true; all.Add(k - 1); }
                if (x < w - 1 && !seen[k + 1] && a[k + 1] == what) { seen[k + 1] = true; all.Add(k + 1); }
                if (k >= w && !seen[k - w] && a[k - w] == what) { seen[k - w] = true; all.Add(k - w); }
                if (k < w * (h - 1) && !seen[k + w] && a[k + w] == what) { seen[k + w] = true; all.Add(k + w); }
            }
            return all;
        }
        // Everything that cannot be reached from the border from outside.
        static bool[] Filled(bool[] a, int w, int h)
        {
            bool[] seen = new bool[a.Length];
            for (int k = 0; k < a.Length; ++k) if ((k % w == 0 || k % w == w - 1 || k < w || k >= w * (h - 1)) && !a[k] && !seen[k]) Spot(a, seen, w, h, k, false);
            return seen.Select(s => !s).ToArray();
        }
        static bool[] Biggest(bool[] a, int w, int h)
        {
            bool[] seen = new bool[a.Length], r = new bool[a.Length]; List<int> best = new List<int>();
            for (int k = 0; k < a.Length; ++k) if (a[k] && !seen[k]) { List<int> s = Spot(a, seen, w, h, k, true); if (s.Count > best.Count) best = s; }
            if (best.Count < a.Length / 50) throw new Exception("a picture could not be cut out");
            foreach (int k in best) r[k] = true; return r;
        }
        static Pic Soft(Pic p, bool[] keep, double edge)
        {
            float[] a = Blur(keep.Select(k => k ? 1f : 0f).ToArray(), p.W, p.H, edge); Pic r = new Pic { W = p.W, H = p.H, P = (byte[])p.P.Clone() };
            for (int k = 0; k < a.Length; ++k) r.P[k * 4 + 3] = (byte)(a[k] * 255 + .5f); return Fit(r);
        }

        // ---- reading and writing ----

        static string Shot(string d, int n) { return Path.Combine(d, "frame_" + n.ToString("00000") + ".ppm"); }
        static string Api(string root) { try { foreach (string l in File.ReadAllLines(Native.Ini)) if (l.Trim().StartsWith("gsdx_api")) return l.Substring(l.IndexOf('=') + 1).Trim(); } catch { } return "Auto"; }

        static Pic Read(string f)
        {
            byte[] d = File.ReadAllBytes(f); int at = 2; int[] v = new int[3];
            for (int k = 0; k < 3; ++k) { while (d[at] <= 32) ++at; while (d[at] > 32) v[k] = v[k] * 10 + d[at++] - 48; }
            ++at; Pic p = new Pic { W = v[0], H = v[1], P = new byte[v[0] * v[1] * 4] };
            for (int k = 0; k < v[0] * v[1]; ++k) { p.P[k * 4] = d[at + 2]; p.P[k * 4 + 1] = d[at + 1]; p.P[k * 4 + 2] = d[at]; p.P[k * 4 + 3] = 255; at += 3; }
            return p;
        }
        static BitmapSource Bitmap(Pic p) { BitmapSource b = BitmapSource.Create(p.W, p.H, 96, 96, PixelFormats.Bgra32, null, p.P, p.W * 4); b.Freeze(); return b; }
        static Pic Part(Pic p, int x, int y, int w, int h) { Pic r = new Pic { W = w, H = h, P = new byte[w * h * 4] }; for (int k = 0; k < h; ++k) Buffer.BlockCopy(p.P, ((y + k) * p.W + x) * 4, r.P, k * w * 4, w * 4); return r; }
        static Pic Draw(DrawingVisual v, int w, int h)
        {
            RenderTargetBitmap b = new RenderTargetBitmap(w, h, 96, 96, PixelFormats.Pbgra32); b.Render(v);
            FormatConvertedBitmap c = new FormatConvertedBitmap(b, PixelFormats.Bgra32, null, 0); Pic r = new Pic { W = w, H = h, P = new byte[w * h * 4] }; c.CopyPixels(r.P, w * 4, 0); return r;
        }
        static Pic Size(Pic p, int x, int y, int w, int h, int W, int H, bool solid)
        {
            if (w == 0) { w = p.W; h = p.H; }
            DrawingVisual v = new DrawingVisual(); RenderOptions.SetBitmapScalingMode(v, BitmapScalingMode.HighQuality);
            using (DrawingContext d = v.RenderOpen()) d.DrawImage(Bitmap(Part(p, x, y, w, h)), new Rect(0, 0, W, H));
            Pic r = Draw(v, W, H); if (solid) for (int k = 3; k < r.P.Length; k += 4) r.P[k] = 255; return r;
        }
        static float[] Blur(float[] a, int w, int h, double sigma)
        {
            int r = (int)Math.Ceiling(sigma * 3); float[] g = new float[2 * r + 1]; float sum = 0;
            for (int k = -r; k <= r; ++k) sum += g[k + r] = (float)Math.Exp(-k * k / (2 * sigma * sigma));
            for (int turn = 0; turn < 2; ++turn)
            {
                float[] o = new float[a.Length];
                for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
                {
                    float s = 0;
                    for (int k = -r; k <= r; ++k) s += g[k + r] * (turn == 0 ? a[y * w + Math.Max(0, Math.Min(w - 1, x + k))] : a[Math.Max(0, Math.Min(h - 1, y + k)) * w + x]);
                    o[y * w + x] = s / sum;
                }
                a = o;
            }
            return a;
        }
        static Pic Fit(Pic p)
        {
            int l = p.W, t = p.H, r = -1, b = -1;
            for (int y = 0; y < p.H; ++y) for (int x = 0; x < p.W; ++x) if (p.P[(y * p.W + x) * 4 + 3] > 0) { l = Math.Min(l, x); r = Math.Max(r, x); t = Math.Min(t, y); b = Math.Max(b, y); }
            if (r < 0) throw new Exception("a picture is empty"); return Part(p, l, t, r - l + 1, b - t + 1);
        }
        static void Jpeg(Pic p, string f, int quality) { JpegBitmapEncoder e = new JpegBitmapEncoder { QualityLevel = quality }; e.Frames.Add(BitmapFrame.Create(new FormatConvertedBitmap(Bitmap(p), PixelFormats.Bgr24, null, 0))); using (FileStream s = File.Create(f)) e.Save(s); }
        static byte[] PngBytes(BitmapSource b) { PngBitmapEncoder e = new PngBitmapEncoder(); e.Frames.Add(BitmapFrame.Create(b)); using (MemoryStream s = new MemoryStream()) { e.Save(s); return s.ToArray(); } }
        static void Png(Pic p, string f) { File.WriteAllBytes(f, PngBytes(Bitmap(p))); }
    }
}
