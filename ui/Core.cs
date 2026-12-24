using System; using System.Collections.Generic; using System.IO; using System.Linq; using System.Runtime.InteropServices; using System.Text; using System.Threading; using System.Threading.Tasks; using System.Windows; using System.Windows.Threading;
namespace Myco {
    /// <summary>engine.dll 的封装</summary>
    static class Engine {
        const string D = "myco_engine.dll";
        [DllImport(D, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)] static extern int mt_init(string dir);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern void mt_free(IntPtr p);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern void mt_terms_load(byte[] a, byte[] b);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern int mt_kind(byte[] s);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern IntPtr mt_lookup(byte[] s);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern IntPtr mt_suggest(byte[] s, int lim);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern IntPtr mt_scan(byte[] s);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern IntPtr mt_fuzzy(byte[] s);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern IntPtr mt_terms_all();
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern void mt_cancel();
        [UnmanagedFunctionPointer(CallingConvention.StdCall)] delegate void Cb(int para, int last, IntPtr src, IntPtr dst, IntPtr doubt);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern int mt_translate(byte[] s, int dir, Cb cb);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] public static extern void ui_start(IntPtr main, IntPtr pop, IntPtr ico, uint sel, uint click);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern IntPtr ui_grab();
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern IntPtr ui_clip_text();
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] public static extern int ui_clip_ignored();
        [DllImport(D, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)] static extern int ui_set_clip(string s, byte[] rtf);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern IntPtr mt_latin(byte[] s);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] static extern void mt_warm();
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr spore_new(uint seed, int n);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] public static extern void spore_free(IntPtr p);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] public static extern void spore_step(IntPtr p, double t, float dt, float x, float y, float dx, float dy);
        [DllImport(D, CallingConvention = CallingConvention.Cdecl)] public static extern void spore_draw(IntPtr p, uint rgb, int all, int y0, int y1, uint[] bgra);

        static byte[] Z(string s) => Encoding.UTF8.GetBytes((s ?? "").Replace("\0", "") + "\0");
        static string Str(IntPtr p) { int n = 0; while (Marshal.ReadByte(p, n) != 0) n++; var b = new byte[n]; Marshal.Copy(p, b, 0, n); return Encoding.UTF8.GetString(b); }
        static string Take(IntPtr p) { try { return Str(p); } finally { mt_free(p); } }
        static List<string[]> Recs(IntPtr p) => Take(p).Split('\x1e').Where(x => x.Length > 0).Select(x => x.Split('\x1f')).ToList();
        public static bool DictOk;
        public static void Init() { DictOk = mt_init(Store.DataDir + "\\") != 0; ReloadTerms(); }
        public static void ReloadTerms() => mt_terms_load(Z(Store.Read(Path.Combine(Store.DataDir, "terms.txt"))), Z(Store.Read(Store.TermsPath)));
        public static bool IsWord(string s) => (mt_kind(Z(s)) & 1) != 0;
        /// <summary>以句末标点结尾的短句按整句翻译（“Fusarium sp.” 这类缩写除外）</summary>
        public static bool IsWord(string clean, string raw) {
            raw = raw.TrimEnd(); if (raw.Length > 5 && "。！？".IndexOf(raw[raw.Length - 1]) >= 0) return false;
            if (raw.Length > 0 && ".!?".IndexOf(raw[raw.Length - 1]) >= 0) { var w = raw.Split(new[] { ' ' }, StringSplitOptions.RemoveEmptyEntries); if (w.Length > 2 && w[w.Length - 1].Length > 4) return false; }
            return IsWord(clean);
        }
        public static bool IsZh(string s) => (mt_kind(Z(s)) & 2) != 0;
        public static List<string[]> Lookup(string s) => Recs(mt_lookup(Z(s)));
        public static List<string[]> Suggest(string s, int n) => Recs(mt_suggest(Z(s), n));
        public static List<string[]> Scan(string s) => Recs(mt_scan(Z(s)));
        public static List<string[]> Fuzzy(string s) => Recs(mt_fuzzy(Z(s)));
        public static List<string[]> AllTerms() => Recs(mt_terms_all());
        public static string Grab() => Take(ui_grab());
        public static string ClipText() => Take(ui_clip_text());
        public static bool Copy(string s, string rtf = null) => ui_set_clip((s ?? "").Replace("\r\n", "\n").Replace("\n", "\r\n"), rtf == null ? null : Encoding.ASCII.GetBytes(rtf + "\0")) != 0;
        /// <summary>切成 [是否学名, 文本] 片段</summary>
        public static List<string[]> Latin(string s) => Recs(mt_latin(Z(s)));
        static readonly Dictionary<string, bool> lat = new Dictionary<string, bool>();
        public static bool IsLatin(string s) { if (string.IsNullOrEmpty(s) || s[0] < 'A' || s[0] > 'Z') return false; if (!lat.TryGetValue(s, out bool b)) { if (lat.Count > 3000) lat.Clear(); var r = Latin(s); lat[s] = b = r.Count > 0 && r[0][0] == "1" && r.Where(x => x[0] == "1").Sum(x => x[1].Length) * 2 > s.Length; } return b; }
        /// <summary>中文没有空格，双击时取词典里能查到的最长词（最多 8 字）；没有就取单字</summary>
        public static int WordAt(string t, int i, out int a) { for (int n = 8; n > 1; n--) for (a = Math.Max(0, i - n + 1); a <= i && a + n <= t.Length; a++) if (!t.Substring(a, n).Any(c => c < 0x3400 || c > 0x9fff) && Lookup(t.Substring(a, n)).Count > 1) return n; a = i; return 1; }
        /// <summary>按日期从术语库取一条，长度适中、意思明确</summary>
        public static string[] Daily(int n) { var l = AllTerms().Where(x => x[1].Length > 4 && x[1].IndexOf(',') < 0 && x[1].Length < 24 && x[2].Length < 12 && (x[0] == "真菌学" || x[0] == "病原与致病性" || x[0] == "植物免疫" || x[0] == "病原物学名")).ToList(); return l.Count == 0 ? null : l[n % l.Count].Skip(1).ToArray(); }
        public static void Warm() { var t = new Thread(mt_warm) { IsBackground = true, Priority = ThreadPriority.BelowNormal }; t.Start(); }

        static int cur; static readonly object gate = new object();
        public static void Stop() { Interlocked.Increment(ref cur); mt_cancel(); }
        /// <summary>后台翻译；新的请求会取消旧的。sentence（段号、原文、译文、对不上之处）与 done 在界面线程回调。fuzzy 非空时先给出拼写建议</summary>
        public static void Translate(string text, int dir, Action<List<string[]>> fuzzy, Action<int, string, string, string> sentence, Action<int> done) {
            int id = Interlocked.Increment(ref cur); mt_cancel(); var ui = Application.Current.Dispatcher;
            void Ui(Action a) => ui.BeginInvoke(DispatcherPriority.Background, new Action(() => { if (id == cur) a(); }));
            Task.Run(() => {
                if (fuzzy != null) { var f = Fuzzy(text); Ui(() => fuzzy(f)); }
                lock (gate) {
                    if (id != cur) return;
                    Cb cb = (p, last, s, d, q) => { if (id != Volatile.Read(ref cur)) { mt_cancel(); return; } string a = Str(s), b = Str(d), c = Str(q); Ui(() => sentence(p, a, b, c)); };
                    int r = mt_translate(Z(text), dir, cb); GC.KeepAlive(cb); Ui(() => done(r));
                }
            });
        }
        static readonly char[] Edge = " \t\r\n,.;:?!\"'()[]，。；：？！“”‘’（）、*".ToCharArray();
        public static string Clean(string s) {
            s = System.Text.RegularExpressions.Regex.Replace((s ?? "").Trim(), @"\s+", " "); string t = s.Trim(Edge); if (t.Length == 0) return s;
            return s.Contains(t + ")") && t.Contains("(") && !t.Contains(")") ? t + ")" : t;
        }
        static object voice;
        public static bool Speak(string s) {
            try {
                if (voice == null) voice = Activator.CreateInstance(Type.GetTypeFromProgID("SAPI.SpVoice", true)); dynamic v = voice;
                try { dynamic vs = v.GetVoices(IsZh(s) ? "Language=804" : "Language=409", ""); if (vs.Count > 0) v.Voice = vs.Item(0); } catch { }
                v.Speak(s, 3); return true;
            } catch { return false; }
        }
    }

    class Voc { public string Word { get; set; } public string Phon { get; set; } public string Mean { get; set; } public string Date { get; set; } public string Short => Mean.Replace("\n", "  "); public string PhonS => string.IsNullOrEmpty(Phon) ? "" : "/" + Phon + "/"; public FontStyle Style => Engine.IsLatin(Word) ? FontStyles.Italic : FontStyles.Normal; }
    class TermRow { public string Cat { get; set; } public string En { get; set; } public string Zh { get; set; } public bool User { get; set; } public FontStyle Style => Engine.IsLatin(En) ? FontStyles.Italic : FontStyles.Normal; public Visibility Del => User ? Visibility.Visible : Visibility.Hidden; }

    /// <summary>设置、生词本、我的术语。默认在 %APPDATA%\MycoTrans；若程序旁有 MycoTransData 文件夹则为便携模式，全部存放其中</summary>
    static class Store {
        public static readonly string Dir = AppDomain.CurrentDomain.BaseDirectory; public static string User, DataDir; public static bool Portable; public static string PortableDir => Path.Combine(Dir, "MycoTransData");
        public static bool Icon = true, CopyCopy = true, Top, Bilingual, Mica = true, Tip, Serif = true, Flow = true; public static int Hotkey = HotKey.Default, Theme, Accent; public static double Font = 15;
        public static string TermsPath => Path.Combine(User, "我的术语.txt"); public static string VocPath => Path.Combine(User, "生词本.csv"); static string Ini => Path.Combine(User, "settings.ini");
        public static List<Voc> Vocs = new List<Voc>();
        public static string Read(string p) { try { using (var f = new FileStream(p, FileMode.Open, FileAccess.Read, FileShare.ReadWrite)) using (var r = new StreamReader(f, Encoding.UTF8, true)) return r.ReadToEnd(); } catch (IOException) { return ""; } catch (UnauthorizedAccessException) { return ""; } }
        static bool Write(string p, string s) { try { string t = p + ".tmp"; File.WriteAllText(t, s, new UTF8Encoding(true)); if (File.Exists(p)) File.Replace(t, p, null); else File.Move(t, p); return true; } catch { try { File.Delete(p + ".tmp"); } catch { } return false; } }
        public static void Load() {
            Portable = Directory.Exists(PortableDir);
            User = Portable ? PortableDir : Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "MycoTrans");
            DataDir = Portable ? Path.Combine(PortableDir, "data") : Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "MycoTrans", "data");
            Directory.CreateDirectory(User); Directory.CreateDirectory(DataDir);
            foreach (var l in Read(Ini).Split('\n')) {
                int q = l.IndexOf('='); if (q < 0 || !int.TryParse(l.Substring(q + 1).Trim(), out int v)) continue; bool b = v != 0;
                switch (l.Substring(0, q).Trim()) { case "icon": Icon = b; break; case "copycopy": CopyCopy = b; break; case "topmost": Top = b; break; case "interleave": Bilingual = b; break; case "mica": Mica = b; break; case "tip": Tip = b; break; case "serif": Serif = b; break; case "flow": Flow = b; break; case "hotkey": Hotkey = HotKey.Legacy[Math.Max(0, Math.Min(4, v))]; break; case "keys": Hotkey = v & 0xFFF; break; case "theme": Theme = Math.Max(0, Math.Min(2, v)); break; case "accent": Accent = Math.Max(0, Math.Min(3, v)); break; case "font": Font = Math.Max(12, Math.Min(24, v)); break; }
            }
            Vocs = Csv(Read(VocPath)).Skip(1).Where(r => r[0] != "").Select(r => new Voc { Word = r[0], Phon = r.ElementAtOrDefault(1) ?? "", Mean = r.ElementAtOrDefault(2) ?? "", Date = r.ElementAtOrDefault(3) ?? "" }).ToList();
        }
        public static void Save() { int B(bool b) => b ? 1 : 0; Write(Ini, $"icon={B(Icon)}\r\ncopycopy={B(CopyCopy)}\r\ntopmost={B(Top)}\r\ninterleave={B(Bilingual)}\r\nmica={B(Mica)}\r\ntip={B(Tip)}\r\nserif={B(Serif)}\r\nflow={B(Flow)}\r\nkeys={Hotkey}\r\ntheme={Theme}\r\naccent={Accent}\r\nfont={(int)Font}\r\n"); }
        static IEnumerable<List<string>> Csv(string s) {
            var row = new List<string>(); var f = new StringBuilder(); bool q = false;
            for (int i = 0; i < s.Length; i++) { char c = s[i];
                if (q) { if (c == '"') { if (i + 1 < s.Length && s[i + 1] == '"') { f.Append(c); i++; } else q = false; } else f.Append(c); }
                else if (c == '"') q = true; else if (c == ',') { row.Add(f.ToString()); f.Clear(); } else if (c == '\n') { row.Add(f.ToString()); f.Clear(); yield return row; row = new List<string>(); } else if (c != '\r') f.Append(c); }
            if (f.Length > 0 || row.Count > 0) { row.Add(f.ToString()); yield return row; }
        }
        public static bool Starred(string w) => Vocs.Any(v => string.Equals(v.Word, w, StringComparison.OrdinalIgnoreCase));
        public static bool SaveVoc() { string Q(string x) => "\"" + x.Replace("\"", "\"\"") + "\""; return Write(VocPath, "单词,音标,释义,日期\r\n" + string.Concat(Vocs.Select(v => $"{Q(v.Word)},{Q(v.Phon)},{Q(v.Mean)},{Q(v.Date)}\r\n"))); }
        /// <summary>收藏/取消收藏。返回保存是否成功</summary>
        public static bool Toggle(string w) {
            if (Starred(w)) Vocs.RemoveAll(v => string.Equals(v.Word, w, StringComparison.OrdinalIgnoreCase));
            else { var r = Engine.Lookup(w); var m = new List<string>(); string ph = ""; foreach (var x in r) switch (x[0]) { case "W": ph = Ui.Phon(x[2]); break; case "T": m.Add("【专业】" + x[2]); break; case "B": m.Add(x[1]); break; case "Z": if (m.Count < 6) m.Add(x[1] + "  " + x[2]); break; case "Y": if (m.Count < 6) m.Add(x[1]); break; }
                Vocs.Insert(0, new Voc { Word = w, Phon = ph, Mean = string.Join("\n", m), Date = DateTime.Now.ToString("yyyy-MM-dd") }); }
            return SaveVoc();
        }
        const string TermHead = "# 我的术语：每行一条，格式  英文=中文   优先于内置术语库，并用于整句翻译\r\n# 可写多个形式：  hypha|hyphae=菌丝；菌丝体     行首加 ~ 表示只用于查词\r\n\r\n";
        /// <summary>在程序旁建立 MycoTransData，并复制现有的个人数据与离线数据；重启后生效</summary>
        public static bool MakePortable() { try { string d = Path.Combine(PortableDir, "data"); Directory.CreateDirectory(d); foreach (var f in new[] { Ini, VocPath, TermsPath }) if (File.Exists(f)) File.Copy(f, Path.Combine(PortableDir, Path.GetFileName(f)), true); foreach (var f in Directory.GetFiles(DataDir)) File.Copy(f, Path.Combine(d, Path.GetFileName(f)), true); return true; } catch { return false; } }
        public static bool AddTerm(string en, string zh) { string s = Read(TermsPath); if (s == "") s = TermHead; if (!s.EndsWith("\n")) s += "\r\n"; bool ok = Write(TermsPath, s + en + "=" + zh + "\r\n"); Engine.ReloadTerms(); return ok; }
        public static bool DelTerm(TermRow t) { string key = t.En.Split(',')[0].Trim(); var l = Read(TermsPath).Replace("\r", "").Split('\n').Where(x => { if (x.StartsWith("#")) return true; int q = x.IndexOfAny(new[] { '=', '\t' }); return q < 0 || x.Substring(0, q).Trim().TrimStart('~').Split('|')[0].Trim() != key; }); bool ok = Write(TermsPath, string.Join("\r\n", l)); Engine.ReloadTerms(); return ok; }
    }

    static class Native {
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern IntPtr LoadLibrary(string p);
        [DllImport("user32.dll")] public static extern bool RegisterHotKey(IntPtr h, int id, uint mod, uint vk);
        [DllImport("user32.dll")] public static extern bool UnregisterHotKey(IntPtr h, int id);
        [DllImport("user32.dll")] public static extern bool AddClipboardFormatListener(IntPtr h);
        [DllImport("user32.dll")] public static extern bool GetCursorPos(out POINT p);
        [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern uint RegisterWindowMessage(string s);
        [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
        [DllImport("user32.dll")] public static extern bool AllowSetForegroundWindow(int pid);
        [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
        [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(POINT p);
        [DllImport("user32.dll")] static extern IntPtr GetAncestor(IntPtr h, uint f);
        /// <summary>屏幕上这一点最上面是哪个窗口</summary>
        public static IntPtr TopAt(POINT p) => GetAncestor(WindowFromPoint(p), 2);
        [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr FindWindow(string cls, string title);
        /// <summary>按标题找窗口所属的进程，隐藏在托盘里的也能找到</summary>
        public static int Owner(string title, out IntPtr h) { h = FindWindow(null, title); if (h == IntPtr.Zero) return 0; GetWindowThreadProcessId(h, out int p); return p; }
        [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
        [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out int pid);
        [DllImport("user32.dll", EntryPoint = "GetWindowLongPtrW")] static extern IntPtr GetLong(IntPtr h, int i);
        [DllImport("user32.dll", EntryPoint = "SetWindowLongPtrW")] static extern IntPtr SetLong(IntPtr h, int i, IntPtr v);
        [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int hh, uint f);
        [DllImport("user32.dll")] static extern IntPtr MonitorFromPoint(POINT p, uint f);
        [DllImport("user32.dll")] static extern bool GetMonitorInfo(IntPtr m, ref MONITORINFO i);
        [DllImport("shcore.dll")] static extern int GetDpiForMonitor(IntPtr m, int t, out uint x, out uint y);
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int a, ref int v, int n);
        [DllImport("dwmapi.dll")] static extern int DwmExtendFrameIntoClientArea(IntPtr h, int[] m);
        public static void Shadow(IntPtr h) { try { DwmExtendFrameIntoClientArea(h, new[] { 0, 0, 1, 0 }); } catch { } }
        [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
        [StructLayout(LayoutKind.Sequential)] struct RECT { public int L, T, R, B; }
        [StructLayout(LayoutKind.Sequential)] struct MONITORINFO { public int Size; public RECT Mon, Work; public uint Flags; }
        public static bool ForegroundIsMine() { GetWindowThreadProcessId(GetForegroundWindow(), out int p); return p == System.Diagnostics.Process.GetCurrentProcess().Id; }
        public static void NoActivate(IntPtr h) => SetLong(h, -20, new IntPtr(GetLong(h, -20).ToInt64() | 0x08000000 | 0x80));
        public static void Dwm(IntPtr h, int a, int v) { try { DwmSetWindowAttribute(h, a, ref v, 4); } catch { } }
        public static readonly int Build = Environment.OSVersion.Version.Major >= 10 ? Environment.OSVersion.Version.Build : 0;
        /// <summary>把窗口（尺寸为 DIP）放到屏幕像素坐标附近，不超出工作区，不激活</summary>
        public static void Place(IntPtr h, POINT at, double w, double hh, int dx, int dy, double pad) {
            var m = MonitorFromPoint(at, 2); var i = new MONITORINFO { Size = Marshal.SizeOf(typeof(MONITORINFO)) }; GetMonitorInfo(m, ref i); double s = 1; try { if (GetDpiForMonitor(m, 0, out uint d, out _) == 0) s = d / 96.0; } catch { }
            int W = (int)(w * s), H = (int)(hh * s), P = (int)(pad * s), x = at.X + (int)(dx * s) - P, y = at.Y + (int)(dy * s) - P;
            if (x + W - P > i.Work.R) x = i.Work.R - W + P; if (y + H - P > i.Work.B) y = Math.Max(i.Work.T - P, at.Y - H + P - (int)(12 * s)); if (x < i.Work.L - P) x = i.Work.L - P;
            SetWindowPos(h, new IntPtr(-1), x, y, 0, 0, 0x0001 | 0x0010);   // NOSIZE | NOACTIVATE
        }
    }
}
