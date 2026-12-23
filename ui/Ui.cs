using System; using System.Collections.Generic; using System.IO; using System.Linq; using System.Text; using System.Threading.Tasks; using System.Windows; using System.Windows.Controls; using System.Windows.Documents; using System.Windows.Input; using System.Windows.Markup; using System.Windows.Media; using System.Windows.Media.Animation; using System.Windows.Media.TextFormatting; using System.Globalization; using System.Windows.Media.Imaging; using System.Windows.Threading;
namespace Myco {
    /// <summary>24×24 线条图标</summary>
    class Icon : FrameworkElement {
        public static readonly DependencyProperty DataProperty = DependencyProperty.Register("Data", typeof(Geometry), typeof(Icon), new FrameworkPropertyMetadata(null, FrameworkPropertyMetadataOptions.AffectsRender));
        public static readonly DependencyProperty FillProperty = DependencyProperty.Register("Fill", typeof(Brush), typeof(Icon), new FrameworkPropertyMetadata(null, FrameworkPropertyMetadataOptions.AffectsRender));
        public static readonly DependencyProperty ForegroundProperty = TextElement.ForegroundProperty.AddOwner(typeof(Icon), new FrameworkPropertyMetadata(Brushes.Black, FrameworkPropertyMetadataOptions.Inherits | FrameworkPropertyMetadataOptions.AffectsRender));
        public Geometry Data { get => (Geometry)GetValue(DataProperty); set => SetValue(DataProperty, value); }
        public Brush Fill { get => (Brush)GetValue(FillProperty); set => SetValue(FillProperty, value); }
        public Brush Foreground { get => (Brush)GetValue(ForegroundProperty); set => SetValue(ForegroundProperty, value); }
        public double Size { get; set; } = 16; public double Thin { get; set; } = 1.7;
        protected override Size MeasureOverride(Size a) => new Size(Size, Size);
        protected override void OnRender(DrawingContext d) {
            if (Data == null) return; double k = Size / 24; d.PushTransform(new ScaleTransform(k, k));
            d.DrawGeometry(Fill, new Pen(Foreground, Thin) { StartLineCap = PenLineCap.Round, EndLineCap = PenLineCap.Round, LineJoin = PenLineJoin.Round }, Data); d.Pop();
        }
    }

    /// <summary>标志：一枚简化的孢子印。长短菌褶相间，中间留出菌柄的位置</summary>
    class Mark : FrameworkElement {
        public static readonly DependencyProperty ForegroundProperty = TextElement.ForegroundProperty.AddOwner(typeof(Mark), new FrameworkPropertyMetadata(Brushes.Black, FrameworkPropertyMetadataOptions.Inherits | FrameworkPropertyMetadataOptions.AffectsRender));
        public Brush Foreground { get => (Brush)GetValue(ForegroundProperty); set => SetValue(ForegroundProperty, value); }
        protected override void OnRender(DrawingContext d) {
            double w = Math.Min(ActualWidth, ActualHeight), c = w / 2; int n = 16; var pen = new Pen(Foreground, w * .068) { StartLineCap = PenLineCap.Round, EndLineCap = PenLineCap.Round };
            for (int i = 0; i < n; i++) { double a = Math.PI * 2 * i / n - Math.PI / 2, r0 = (i % 2 == 0 ? .17 : .33) * w, r1 = .465 * w; d.DrawLine(pen, new Point(c + Math.Cos(a) * r0, c + Math.Sin(a) * r0), new Point(c + Math.Cos(a) * r1, c + Math.Sin(a) * r1)); }
        }
    }

    static class Ui {
        // 强调色取自真实的孢子印颜色：浅色主题 / 深色主题
        static readonly string[][] Acc = { new[] { "#5C2F57", "#D9AED4" }, new[] { "#A33F55", "#F0A6B0" }, new[] { "#94430F", "#E8A06C" }, new[] { "#2C654B", "#8FCCA9" } };
        public static readonly string[] AccentNames = { "黑紫 · 大球盖菇", "粉红 · 光柄菇", "锈褐 · 丝膜菌", "青绿 · 大青褶伞" };
        public static Color C(string h) => (Color)ColorConverter.ConvertFromString(h);
        static Color Mix(Color a, Color b, double t) => Color.FromRgb((byte)(a.R + (b.R - a.R) * t), (byte)(a.G + (b.G - a.G) * t), (byte)(a.B + (b.B - a.B) * t));
        public static Brush AccentPreview(int i) => new SolidColorBrush(C(Acc[i][Dark ? 1 : 0]));
        public static Color PrintColor => Dark ? Mix(C(Acc[Store.Accent][1]), Colors.White, .62) : C(Acc[Store.Accent][0]);
        public static bool Dark; public static event Action ThemeChanged;
        public static bool SystemDark() { try { return (Microsoft.Win32.Registry.GetValue(@"HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize", "AppsUseLightTheme", 1) as int? ?? 1) == 0; } catch { return false; } }
        public static void ApplyTheme() {
            Dark = Store.Theme == 2 || (Store.Theme == 0 && SystemDark()); var r = Application.Current.Resources; Color ac = C(Acc[Store.Accent][Dark ? 1 : 0]);
            void B(string k, Color c) { var b = new SolidColorBrush(c); b.Freeze(); r[k] = b; } void S(string k, string h) => B(k, C(h));
            B("Accent", ac); B("Tint", Color.FromArgb(Dark ? (byte)40 : (byte)26, ac.R, ac.G, ac.B)); B("Mark", Color.FromArgb(Dark ? (byte)110 : (byte)76, ac.R, ac.G, ac.B));
            // 深色：黑卡纸上的白孢子印；浅色：白卡纸上的深色孢子印
            if (Dark) { S("Bg", "#131215"); S("Paper", "#1A191D"); S("Solid", "#232127"); S("Text", "#ECE9EC"); S("Dim", "#A19CA6"); S("Faint", "#77727D"); S("Line", "#302E35"); S("Hover", "#12FFFFFF"); S("OnAccent", "#1A191D"); S("Warn", "#E3B565"); }
            else { S("Bg", "#F1F0F2"); S("Paper", "#FCFCFC"); S("Solid", "#FCFCFC"); S("Text", "#1B191D"); S("Dim", "#68646E"); S("Faint", "#8C8892"); S("Line", "#DCDADF"); S("Hover", "#0C000000"); S("OnAccent", "#FFFFFF"); S("Warn", "#A86A12"); }
            ThemeChanged?.Invoke();
        }
        const string Sans = "Segoe UI, Microsoft YaHei UI, Noto Sans CJK SC, DejaVu Sans";
        /// <summary>载入随程序释放的正文字体。En 英文原文，EnD 词头，Zh 中文（夹杂的西文略放大，标点用全角）</summary>
        public static void LoadFonts() {
            var b = new Uri(Store.DataDir.TrimEnd('\\') + "\\"); var r = Application.Current.Resources; FontFamily F(string s) => new FontFamily(b, s + Sans);
            bool song = Store.Serif && File.Exists(Path.Combine(Store.DataDir, "han.otf"));
            r["EnD"] = song ? F("./#Myco Display, ./#Myco Han, ") : new FontFamily("Segoe UI Variable Display, " + Sans); r["En"] = song ? F("./#Myco En, ./#Myco Han, ") : new FontFamily("Segoe UI Variable Text, " + Sans); r["Zh"] = song ? F("./#Myco Zh, ./#Myco Han, ") : new FontFamily(Sans);
        }
        public static T Res<T>(string k) => (T)Application.Current.FindResource(k);
        public static T Bind<T>(this T e, DependencyProperty p, string key) where T : FrameworkElement { e.SetResourceReference(p, key); return e; }
        public static T At<T>(this T e, double l, double t = 0, double r = 0, double b = 0) where T : FrameworkElement { e.Margin = new Thickness(l, t, r, b); return e; }
        public static string Phon(string s) => (s ?? "").Replace('ә', 'ə').Replace('\'', 'ˈ').Replace(':', 'ː').Replace('g', 'ɡ');
        public static TextBlock Txt(string s, double size = 13, string brush = "Text", string font = null) { var t = new TextBlock { Text = s, FontSize = size, TextWrapping = TextWrapping.Wrap }.Bind(TextBlock.ForegroundProperty, brush); if (font != null) { t.Bind(TextBlock.FontFamilyProperty, font); if (font != "UiFont") TextOptions.SetTextFormattingMode(t, TextFormattingMode.Ideal); } return t; }
        public static TextBox Sel(string s, double size, string brush = "Text", string font = "Zh", double lead = 1.6) { var t = new TextBox { Text = s, FontSize = size, Style = Res<Style>("Sel") }; t.Bind(Control.ForegroundProperty, brush).Bind(Control.FontFamilyProperty, font); TextBlock.SetLineHeight(t, Math.Round(size * lead)); TextBlock.SetLineStackingStrategy(t, LineStackingStrategy.BlockLineHeight); TextOptions.SetTextFormattingMode(t, TextFormattingMode.Ideal); return t; }
        public static Button Ico(string icon, string tip, Action a, double size = 16) { var b = new Button { Style = Res<Style>("IconBtn"), Content = new Icon { Data = Res<Geometry>(icon), Size = size }, ToolTip = tip }; System.Windows.Automation.AutomationProperties.SetName(b, tip); b.Click += (s, e) => a(); return b; }
        public static Button Btn(string t, Action a, string style = "Btn") { var b = new Button { Style = Res<Style>(style), Content = t, HorizontalAlignment = HorizontalAlignment.Left }; b.Click += (s, e) => a(); return b; }
        public static UIElement Rule(double top, double bottom) => new Border { Height = 1, Margin = new Thickness(0, top, 0, bottom) }.Bind(Border.BackgroundProperty, "Line");
        public static void Url(string u) { try { System.Diagnostics.Process.Start(new System.Diagnostics.ProcessStartInfo(u) { UseShellExecute = true }); } catch { } }

        // ------------------------------------------------ 孢子印
        static readonly Dictionary<string, ImageSource> prints = new Dictionary<string, ImageSource>();
        /// <summary>在后台线程生成，完成后回到界面线程</summary>
        public static void Spore(uint seed, int px, Action<ImageSource> done) {
            var c = PrintColor; string k = seed + "/" + px + "/" + c; if (prints.TryGetValue(k, out var hit)) { done(hit); return; } var d = Dispatcher.CurrentDispatcher;
            Task.Run(() => { var b = Engine.Spore(seed, px, (uint)(c.R << 16 | c.G << 8 | c.B)); var s = BitmapSource.Create(px, px, 96, 96, PixelFormats.Pbgra32, null, b, px * 4); s.Freeze(); d.BeginInvoke(DispatcherPriority.Background, new Action(() => { if (prints.Count > 3) prints.Clear(); prints[k] = s; done(s); })); });
        }

        // ------------------------------------------------ 词条
        static readonly Dictionary<string, string> TagName = new Dictionary<string, string> { { "zk", "中考" }, { "gk", "高考" }, { "cet4", "四级" }, { "cet6", "六级" }, { "ky", "考研" }, { "toefl", "托福" }, { "ielts", "雅思" }, { "gre", "GRE" } };
        static readonly Dictionary<char, string> Exch = new Dictionary<char, string> { { 'p', "过去式" }, { 'd', "过去分词" }, { 'i', "现在分词" }, { '3', "三单" }, { 'r', "比较级" }, { 't', "最高级" }, { 's', "复数" } };
        /// <summary>可点击的词：平时是正文，悬停时显出强调色</summary>
        static Hyperlink Word(string s, Action a, bool italic = false) { var h = new Hyperlink(new Run(s)) { TextDecorations = null, FocusVisualStyle = null }; if (italic) h.FontStyle = FontStyles.Italic; h.SetResourceReference(TextElement.FontFamilyProperty, "En"); h.SetResourceReference(TextElement.ForegroundProperty, "Accent"); h.MouseEnter += (x, e) => h.TextDecorations = TextDecorations.Underline; h.MouseLeave += (x, e) => h.TextDecorations = null; h.Click += (x, e) => a(); return h; }
        static TextBlock Cell(double f, Inline i) { var t = Txt("", f, "Text", "Zh"); t.Inlines.Clear(); t.Inlines.Add(i); t.LineHeight = Math.Round(f * 1.6); t.LineStackingStrategy = LineStackingStrategy.BlockLineHeight; return t; }
        /// <summary>两栏对照：原词在左，可点；译名在右，左缘对齐</summary>
        static UIElement Pairs(IEnumerable<string[]> ts, double f, bool compact, Action<string> go) {
            var g = new Grid(); g.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto, MaxWidth = compact ? 170 : 236 }); g.ColumnDefinitions.Add(new ColumnDefinition()); int n = 0;
            foreach (var x in ts) {
                string k = x.Length > 2 ? x[2] : x[0].Split(',')[0].Trim(); g.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto }); var a = Cell(f, Word(x[0], () => go(k), Engine.IsLatin(x[0]))).At(0, 1, 22, 4); a.HorizontalAlignment = HorizontalAlignment.Left; Grid.SetRow(a, n); g.Children.Add(a);
                if (!string.IsNullOrEmpty(x[1])) { var r = new Run(x[1]); if (Engine.IsLatin(x[1])) r.FontStyle = FontStyles.Italic; var b = Cell(f, r).At(0, 1, 0, 4); Grid.SetRow(b, n); Grid.SetColumn(b, 1); g.Children.Add(b); } n++;
            } return g;
        }
        /// <summary>“n. 释义 / [医] 释义”：词性用斜体排在行首</summary>
        static void Defs(Panel p, string s, double size, string font = "Zh", string brush = "Text") {
            foreach (var l0 in s.Split('\n')) {
                string l = font != "En" ? l0 : System.Text.RegularExpressions.Regex.Replace(l0, @"^\s*([nvasr])\.?\s+", k => k.Groups[1].Value == "n" ? "n. " : k.Groups[1].Value == "v" ? "v. " : k.Groups[1].Value == "r" ? "adv. " : "adj. ");
                var m = System.Text.RegularExpressions.Regex.Match(l, @"^\s*(\[[^\]]{1,6}\]|[a-z]{1,6}\.)\s*(.*)$"); var g = new DockPanel { Margin = new Thickness(0, 0, 0, 4) };
                if (m.Success) { bool br = m.Groups[1].Value[0] == '['; var t = Txt(m.Groups[1].Value.Trim('[', ']'), br ? size * .8 : size, "Dim", br ? "UiFont" : "En"); if (!br) t.FontStyle = FontStyles.Italic; t.LineHeight = Math.Round(size * 1.6); t.LineStackingStrategy = LineStackingStrategy.BlockLineHeight; t.Margin = new Thickness(0, 0, 12, 0); t.MinWidth = font == "En" ? 26 : 22; DockPanel.SetDock(t, Dock.Left); g.Children.Add(t); }
                g.Children.Add(Sel(m.Success ? m.Groups[2].Value : l, size, brush, font)); p.Children.Add(g);
            }
        }
        /// <summary>词条视图，按辞书的方式排：左侧窄栏放栏目名，正文悬挂在右。主窗口与划词弹窗共用；未收录返回 null</summary>
        public static StackPanel Entry(string q, bool compact, Action<string> go) {
            var r = Engine.Lookup(q); bool zh = Engine.IsZh(q); if (r.Count == 0 || (zh && r.Count == 1)) return null;
            var root = new StackPanel(); double f = Store.Font + 1; var w = r[0]; string word = w[1];
            StackPanel Sec(string label) {
                var p = new StackPanel(); if (compact) { p.Margin = new Thickness(0, 10, 0, 0); root.Children.Add(p); return p; }
                var g = new Grid { Margin = new Thickness(0, 20, 0, 0) }; g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(64) }); g.ColumnDefinitions.Add(new ColumnDefinition());
                var h = Txt(label, 12, "Dim"); h.LineHeight = Math.Round(f * 1.6); h.LineStackingStrategy = LineStackingStrategy.BlockLineHeight; g.Children.Add(h); Grid.SetColumn(p, 1); g.Children.Add(p); root.Children.Add(g); return p;
            }
            // 词头：学名用斜体
            var big = Sel(word, compact ? f * 1.62 : word.Length > 26 ? f * 2 : f * 2.7, "Text", zh ? "Zh" : "EnD", 1.18); if (!zh && Engine.IsLatin(word)) big.FontStyle = FontStyles.Italic; root.Children.Add(big);
            string tags = string.Join(" · ", w[3].Split(' ').Where(TagName.ContainsKey).Select(x => TagName[x])); string sub = w[2] != "" ? "/" + Phon(w[2]) + "/" : "";
            if (sub != "" || (tags != "" && !compact)) { var t = Txt(sub, 13.5, "Dim", "UiFont"); if (tags != "" && !compact) t.Inlines.Add(new Run((sub != "" ? "\u2003" : "") + tags) { FontSize = 12 }); t.Margin = new Thickness(0, compact ? 3 : 7, 0, 0); root.Children.Add(t); }
            foreach (var x in r.Where(v => v[0] == "T")) {
                int cut = x[2].IndexOf('；'); string a = cut < 0 ? x[2] : x[2].Substring(0, cut), rest = cut < 0 ? "" : x[2].Substring(cut + 1);
                var m = Sel(a, compact ? f * 1.3 : f * 1.75, "Accent", "Zh", 1.4); m.Margin = new Thickness(-2, compact ? 8 : 20, 0, 0); root.Children.Add(m);
                if (rest != "") root.Children.Add(Sel("又译　" + rest.Replace("；", "、"), f * .92, "Text"));
                var c = Txt(x[1], 12, "Dim"); if (x[3] != "" && !compact) { c.Inlines.Add(new Run("\u2003")); var fm = new Run(x[3]) { FontStyle = FontStyles.Italic, FontSize = 14 }; fm.SetResourceReference(TextElement.FontFamilyProperty, "En"); c.Inlines.Add(fm); } c.Margin = new Thickness(0, 5, 0, 0); root.Children.Add(c);
            }
            if (!compact) root.Children.Add(Rule(22, 0));
            var pro = r.Where(v => v[0] == "Z").Take(compact ? 4 : 40).ToList(); if (pro.Count > 0) { var p = Sec("术语"); p.Children.Add(Pairs(pro.Select(x => new[] { x[1], x[2] }), f, compact, go)); }
            var rev = r.Where(v => v[0] == "Y").Take(compact ? 4 : 24).ToList(); if (rev.Count > 0) { var p = Sec("英文"); p.Children.Add(Pairs(rev.Select(x => new[] { x[1], x[2] }), f, compact, go)); }
            foreach (var x in r.Where(v => v[0] == "B")) Defs(Sec("释义"), x[1], f);
            foreach (var x in r.Where(v => v[0] == "L")) { var p = Sec("原形"); p.Children.Add(Pairs(new[] { new[] { x[1], x[2] } }, f, compact, go)); Defs(p, x[3], f); }
            if (compact) return root;
            foreach (var x in r.Where(v => v[0] == "X")) {
                var t = Txt("", f, "Text", "En"); t.Text = null; t.LineHeight = Math.Round(f * 1.7); foreach (var y in x[1].Split('/')) if (y.Length > 2 && Exch.TryGetValue(y[0], out var nm)) { string v = y.Substring(2); if (t.Inlines.Count > 0) t.Inlines.Add(new Run("\u2003")); var n = new Run(nm + " ") { FontSize = 12 }; n.SetResourceReference(TextElement.ForegroundProperty, "Dim"); n.SetResourceReference(TextElement.FontFamilyProperty, "UiFont"); t.Inlines.Add(n); t.Inlines.Add(Word(v, () => go(v))); }
                if (t.Inlines.Count > 0) Sec("词形").Children.Add(t);
            }
            foreach (var x in r.Where(v => v[0] == "E")) Defs(Sec("英释"), x[1], f, "En");
            var rel = r.Where(v => v[0] == "R").ToList(); if (rel.Count > 0) { var p = Sec("相关"); p.Children.Add(Pairs(rel.Select(x => new[] { x[1], x[2] }), f, compact, go)); }
            string u = Uri.EscapeDataString(word); var lk = Txt("", 13, "Text"); lk.Text = null; void L(string n, string url) { if (lk.Inlines.Count > 0) lk.Inlines.Add(new Run("\u2003")); var h = Word(n, () => Url(url)); h.SetResourceReference(TextElement.FontFamilyProperty, "UiFont"); lk.Inlines.Add(h); }
            if (!zh) { L("PubMed", "https://pubmed.ncbi.nlm.nih.gov/?term=" + u); L("NCBI 分类", "https://www.ncbi.nlm.nih.gov/taxonomy/?term=" + u); } L("必应词典", "https://cn.bing.com/dict/search?q=" + u); L("必应搜索", "https://cn.bing.com/search?q=" + u); lk.LineHeight = Math.Round(f * 1.6); lk.LineStackingStrategy = LineStackingStrategy.BlockLineHeight; Sec("联网").Children.Add(lk);
            return root;
        }
        /// <summary>术语表。每项：原文、译名、查询词</summary>
        public static UIElement Terms(List<string[]> ts, double f, bool compact, Action<string> go) => Pairs(ts, f, compact, go);
    }

    /// <summary>一段译文，直接用 TextFormatter 排版：行距固定，学名斜体，坐标换算不经过光标归一化</summary>
    class Par : FrameworkElement {
        const FrameworkPropertyMetadataOptions Both = FrameworkPropertyMetadataOptions.Inherits | FrameworkPropertyMetadataOptions.AffectsMeasure | FrameworkPropertyMetadataOptions.AffectsRender;
        public static readonly DependencyProperty ForegroundProperty = TextElement.ForegroundProperty.AddOwner(typeof(Par), new FrameworkPropertyMetadata(Brushes.Black, Both)), FontFamilyProperty = TextElement.FontFamilyProperty.AddOwner(typeof(Par), new FrameworkPropertyMetadata(SystemFonts.MessageFontFamily, Both));
        class Props : TextRunProperties { public Typeface F; public double S; public Brush B; public CultureInfo C; public override Typeface Typeface => F; public override double FontRenderingEmSize => S; public override double FontHintingEmSize => S; public override TextDecorationCollection TextDecorations => null; public override Brush ForegroundBrush => B; public override Brush BackgroundBrush => null; public override CultureInfo CultureInfo => C; public override TextEffectCollection TextEffects => null; }
        class PProps : TextParagraphProperties { public TextRunProperties D; public override FlowDirection FlowDirection => FlowDirection.LeftToRight; public override TextAlignment TextAlignment => TextAlignment.Left; public override double LineHeight => 0; public override bool FirstLineInParagraph => false; public override TextRunProperties DefaultTextRunProperties => D; public override TextWrapping TextWrapping => TextWrapping.Wrap; public override TextMarkerProperties TextMarkerProperties => null; public override double Indent => 0; }
        class Src : TextSource {
            public string T; public List<int> Cut; public List<bool> It; public Props N, I;
            public override TextRun GetTextRun(int i) { if (i >= T.Length) return new TextEndOfParagraph(1); int k = Cut.Count - 1; while (k > 0 && Cut[k] > i) k--; int e = k + 1 < Cut.Count ? Cut[k + 1] : T.Length; return new TextCharacters(T, i, e - i, It[k] ? I : N); }
            public override TextSpan<CultureSpecificCharacterBufferRange> GetPrecedingText(int i) { return new TextSpan<CultureSpecificCharacterBufferRange>(i, new CultureSpecificCharacterBufferRange(N.C, new CharacterBufferRange(T, 0, i))); }
            public override int GetTextEffectCharacterIndexFromTextSourceCharacterIndex(int i) => i;
        }
        [ThreadStatic] static TextFormatter tf; public const char Gap = '\u2006';
        public string Before; public readonly StringBuilder Text = new StringBuilder(); readonly List<int> cut = new List<int>(); readonly List<bool> it = new List<bool>(); readonly List<TextLine> lines = new List<TextLine>(); double wide = -1; object font, ink; readonly double f, lead; readonly CultureInfo cu;
        public Par(double size, bool en, string brush) { f = size; lead = Math.Round(size * (en ? 1.62 : 1.78)); cu = CultureInfo.GetCultureInfo(en ? "en-US" : "zh-CN"); SetResourceReference(FontFamilyProperty, en ? "En" : "Zh"); SetResourceReference(ForegroundProperty, brush); }
        static bool Han(char c) => c >= 0x3400 && c < 0xA000; static bool Alnum(char c) => c < 0x250 && char.IsLetterOrDigit(c) || c >= 0x370 && c < 0x400;
        /// <summary>追加一段文字。汉字与西文相接处垫入六分之一字宽的空隙，复制时会去掉</summary>
        public void Add(string s, bool italic) { cut.Add(Text.Length); it.Add(italic); foreach (char c in s) { if (Text.Length > 0) { char p = Text[Text.Length - 1]; if ((Han(p) && Alnum(c)) || (Alnum(p) && Han(c))) Text.Append(Gap); } Text.Append(c); } InvalidateMeasure(); InvalidateVisual(); }
        protected override Size MeasureOverride(Size a) {
            if (tf == null) tf = TextFormatter.Create(TextFormattingMode.Ideal); double w = double.IsInfinity(a.Width) ? 4000 : Math.Max(20, a.Width), max = 0; var ff = (FontFamily)GetValue(FontFamilyProperty); var b = (Brush)GetValue(ForegroundProperty);
            int keep = w == wide && ff == font && b == ink ? Math.Max(0, lines.Count - 2) : 0; wide = w; font = ff; ink = b;                     // 逐句追加时，前面的行不会再变，只重排末尾两行
            for (int k = keep; k < lines.Count; k++) lines[k].Dispose(); lines.RemoveRange(keep, lines.Count - keep); int i = 0; foreach (var l in lines) { i += l.Length; max = Math.Max(max, l.Width); }
            Props P(FontStyle s) => new Props { F = new Typeface(ff, s, FontWeights.Normal, FontStretches.Normal), S = f, B = b, C = cu }; var src = new Src { T = Text.ToString(), Cut = cut, It = it, N = P(FontStyles.Normal), I = P(FontStyles.Italic) }; var pp = new PProps { D = src.N };
            while (i < Text.Length) { var l = tf.FormatLine(src, i, w, pp, null); lines.Add(l); max = Math.Max(max, l.Width); if (l.Length <= 0) break; i += l.Length; } return new Size(Math.Min(max, w), lines.Count * lead);
        }
        protected override void OnRender(DrawingContext d) { double y = (lead - f) / 2 + f * .87; foreach (var l in lines) { l.Draw(d, new Point(0, y - l.Baseline), InvertAxes.None); y += lead; } }
        /// <summary>[a, z) 在各行占据的矩形</summary>
        public IEnumerable<Rect> Rects(int a, int z) {
            if (!IsMeasureValid) yield break; int s = 0; double pad = Math.Round((lead - f * 1.5) / 2); z = Math.Min(z, Text.Length);
            for (int i = 0; i < lines.Count; i++) { var l = lines[i]; int p = Math.Max(a, s), q = Math.Min(z, s + l.Length - l.NewlineLength - Math.Max(0, l.TrailingWhitespaceLength - l.NewlineLength)); if (p < q) { double x0 = Edge(l, p, false), x1 = Edge(l, q - 1, true); if (x1 > x0) yield return new Rect(x0, i * lead + pad, x1 - x0, lead - pad * 2); } s += l.Length; }
        }
        static double Edge(TextLine l, int i, bool right) { foreach (var b in l.GetTextBounds(i, 1)) return right ? b.Rectangle.Right : b.Rectangle.Left; return 0; }
        public int Hit(Point p) { if (lines.Count == 0) return 0; int n = Math.Max(0, Math.Min(lines.Count - 1, (int)(p.Y / lead))), s = 0; for (int i = 0; i < n; i++) s += lines[i].Length; if (p.X <= 0) return s; var h = lines[n].GetCharacterHitFromDistance(p.X); return Math.Max(s, Math.Min(Text.Length, h.FirstCharacterIndex + h.TrailingLength)); }
    }

    /// <summary>译文纸：可选中的富文本。逐句追加，悬停某句时通知外部高亮对应的原文。
    /// 不用 RichTextBox（要加载整套流式文档引擎，首次显示明显更慢）</summary>
    class Sheet : Grid {
        class Row { public int Para, Blk, A, B; public string Note; public List<int[]> Odd; }      // Odd：与原文对不上、要画虚线的片段
        /// <summary>画在文字下层的底色</summary>
        class Under : FrameworkElement { public Sheet S; protected override void OnRender(DrawingContext d) { foreach (var r in S.rows) if (r.Odd != null) foreach (var o in r.Odd) foreach (var x in S.Rects(r.Blk, o[0], o[1])) d.DrawLine(new Pen(Ui.Res<Brush>("Warn"), 1.5) { DashStyle = new DashStyle(new[] { 1.4, 1.8 }, 0) }, new Point(x.Left, x.Bottom - 1), new Point(x.Right, x.Bottom - 1)); if (S.hot >= 0 && S.hot < S.rows.Count) { var r = S.rows[S.hot]; foreach (var x in S.Rects(r.Blk, r.A, r.B)) d.DrawRectangle(Ui.Res<Brush>("Tint"), null, x); } S.Sel(out var a, out var b); if (a != b) for (int i = a.X; i <= b.X; i++) foreach (var x in S.Rects(i, i == a.X ? a.Y : 0, i == b.X ? b.Y : S.blocks[i].Text.Length)) d.DrawRectangle(Ui.Res<Brush>("Mark"), null, x); } }
        struct Pos { public int X, Y; public static bool operator ==(Pos a, Pos b) => a.X == b.X && a.Y == b.Y; public static bool operator !=(Pos a, Pos b) => !(a == b); public override bool Equals(object o) => o is Pos p && p == this; public override int GetHashCode() => X * 100003 + Y; }
        readonly List<Row> rows = new List<Row>(); readonly List<Par> blocks = new List<Par>(); readonly StackPanel stack = new StackPanel(); readonly Under under; double size; bool bi, zhSrc, drag; int hot = -1; Pos anchor, caret; Point down;
        public event Action<int> Hot, Pick; public int Count => rows.Count;
        public Sheet() {
            Background = Brushes.Transparent; Focusable = true; FocusVisualStyle = null; Cursor = Cursors.IBeam; Children.Add(stack); Children.Add(under = new Under { S = this, IsHitTestVisible = false }); Panel.SetZIndex(under, -1);   // 后排版、先绘制
            SizeChanged += (s, e) => under.InvalidateVisual(); Ui.ThemeChanged += under.InvalidateVisual;
            var m = new ContextMenu(); var c = new MenuItem { Header = "复制" }; c.Click += (s, e) => CopySel(); var a = new MenuItem { Header = "全选" }; a.Click += (s, e) => All(); m.Items.Add(c); m.Items.Add(a); ContextMenu = m;
        }
        public void Start(double f, bool bilingual, bool fromZh) { rows.Clear(); blocks.Clear(); stack.Children.Clear(); hot = -1; anchor = caret = new Pos(); size = f; bi = bilingual; zhSrc = fromZh; under.InvalidateVisual(); }
        void New(double f, bool en, string brush, double after, string before) { var b = new Par(f, en, brush) { Before = blocks.Count == 0 ? "" : before }.At(0, 0, 0, after); stack.Children.Add(b); blocks.Add(b); }
        void Fill(string s) { foreach (var x in Engine.Latin(s)) blocks[blocks.Count - 1].Add(x[1], x[0] == "1"); }
        /// <summary>某句与原文对不上之处的说明，没有则为 null</summary>
        public string Note(int i) => i >= 0 && i < rows.Count ? rows[i].Note : null; public int Doubts => rows.Count(x => x.Note != null);
        static string Say(string doubt) { string J(string k) => string.Join("、", doubt.Split('\x1f').Where(x => k.IndexOf(x[0]) >= 0).Select(x => x.Substring(1))); string a = J("-"), b = J("+"), c = J("?"); return "请核对：" + string.Join("；", new[] { a == "" ? "" : "译文里找不到原文的 " + a, b == "" ? "" : "原文里没有 " + b, c == "" ? "" : "学名 " + c + " 没有依据" }.Where(x => x != "")); }
        void Odd(Row r, string doubt) {
            if (string.IsNullOrEmpty(doubt)) return; r.Note = Say(doubt); r.Odd = new List<int[]>(); string t = blocks[r.Blk].Text.ToString(r.A, r.B - r.A); bool N(int i) => i >= 0 && i < t.Length && char.IsDigit(t[i]);
            foreach (var x in doubt.Split('\x1f')) { string w = x.Substring(1); if (x[0] == '-') { r.Odd.Clear(); r.Odd.Add(new[] { r.A, r.B }); break; } for (int i = 0; (i = t.IndexOf(w, i, StringComparison.Ordinal)) >= 0; i += w.Length) if (x[0] == '?' || !(N(i - 1) || N(i + w.Length))) r.Odd.Add(new[] { r.A + i, r.A + i + w.Length }); }      // 漏了东西：整句画线
        }
        public void Add(int para, string src, string dst, string doubt = "") {
            bool np = rows.Count == 0 || para != rows[rows.Count - 1].Para; if (bi) { New(size * .88, !zhSrc, "Dim", 3, "\n\n"); Fill(src); New(size, zhSrc, "Text", size, "\n"); } else if (np) New(size, zhSrc, "Text", size * .85, "\n");
            var b = blocks[blocks.Count - 1]; if (!bi && !np && zhSrc) b.Add(" ", false); int a = b.Text.Length; Fill(dst); var r = new Row { Para = para, Blk = blocks.Count - 1, A = a, B = b.Text.Length }; rows.Add(r); Odd(r, doubt); if (hot >= 0 || anchor != caret || Doubts > 0) Dispatcher.BeginInvoke(System.Windows.Threading.DispatcherPriority.Loaded, new Action(under.InvalidateVisual));
        }
        // ---- 文本
        string Slice(Pos a, Pos b) { var s = new StringBuilder(); for (int i = a.X; i <= b.X && i < blocks.Count; i++) { if (i > a.X) s.Append(blocks[i].Before); int p = i == a.X ? a.Y : 0, q = i == b.X ? b.Y : blocks[i].Text.Length; s.Append(blocks[i].Text.ToString(p, q - p)); } return s.Replace(Par.Gap.ToString(), "").ToString(); }
        Pos End => blocks.Count == 0 ? new Pos() : new Pos { X = blocks.Count - 1, Y = blocks[blocks.Count - 1].Text.Length };
        public string Text => Slice(new Pos(), End); public string Rich => Rtf(Engine.Latin(Text)); public string SelText { get { Sel(out var a, out var b); return Slice(a, b); } }
        void Sel(out Pos a, out Pos b) { a = anchor; b = caret; if (a.X > b.X || (a.X == b.X && a.Y > b.Y)) { var t = a; a = b; b = t; } }
        void CopySel() { string s = SelText; if (s != "") Engine.Copy(s, Rtf(Engine.Latin(s))); } void All() { Focus(); anchor = new Pos(); caret = End; under.InvalidateVisual(); }
        /// <summary>学名带斜体的 RTF，粘贴到 Word 时保留</summary>
        public static string Rtf(IEnumerable<string[]> seg) {
            var s = new StringBuilder(@"{\rtf1\ansi\ansicpg936\uc1 "); foreach (var x in seg) { if (x[0] == "1") s.Append(@"{\i "); foreach (char c in x[1]) if (c == '\n') s.Append("\\par\n"); else if (c == '\r') { } else if (c == '\\' || c == '{' || c == '}') s.Append('\\').Append(c); else if (c < 128) s.Append(c); else s.Append("\\u").Append((short)c).Append('?'); if (x[0] == "1") s.Append('}'); }
            return s.Append('}').ToString();
        }
        // ---- 位置换算
        IEnumerable<Rect> Rects(int blk, int a, int z) { if (blk >= blocks.Count || !blocks[blk].IsArrangeValid) yield break; var o = blocks[blk].TranslatePoint(new Point(), this); foreach (var r in blocks[blk].Rects(a, z)) yield return Rect.Offset(r, o.X, o.Y); }
        Pos At(Point p) { if (blocks.Count == 0) return new Pos(); if (!stack.IsArrangeValid) UpdateLayout(); int i = 0; while (i < blocks.Count - 1 && p.Y > blocks[i + 1].TranslatePoint(new Point(), this).Y) i++; return new Pos { X = i, Y = blocks[i].Hit(TranslatePoint(p, blocks[i])) }; }
        int RowAt(Point p) { if (p.Y < 0 || p.Y > ActualHeight) return -1; var c = At(p); return rows.FindIndex(r => r.Blk == c.X && c.Y >= r.A && c.Y <= r.B); }
        // ---- 交互
        public void Glow(int i) { if (i == hot) return; hot = i; under.InvalidateVisual(); }
        public void Reveal(int i) { if (i >= 0 && i < rows.Count) foreach (var r in Rects(rows[i].Blk, rows[i].A, rows[i].B)) { BringIntoView(r); return; } }
        protected override void OnMouseLeftButtonDown(MouseButtonEventArgs e) {
            base.OnMouseLeftButtonDown(e); Focus(); down = e.GetPosition(this); caret = At(down); if (!Keyboard.IsKeyDown(Key.LeftShift)) anchor = caret; e.Handled = true; if (e.ClickCount == 2) Pickup(); else if (e.ClickCount == 3) { anchor.Y = 0; caret.Y = blocks.Count == 0 ? 0 : blocks[caret.X].Text.Length; } else { drag = true; CaptureMouse(); } under.InvalidateVisual();
        }
        static int Kind(char c) => char.IsWhiteSpace(c) ? 0 : c < 0x250 && (char.IsLetterOrDigit(c) || c == '-') ? 1 : c >= 0x3400 && c < 0xA000 ? 2 : 3;
        void Pickup() { if (blocks.Count == 0) return; var t = blocks[caret.X].Text; if (t.Length == 0) return; int i = Math.Min(caret.Y, t.Length - 1), a = i, b = i + 1, k = Kind(t[i]); if (k == 2) { int n = Engine.WordAt(t.ToString(), i, out a); b = a + n; } else { while (a > 0 && Kind(t[a - 1]) == k) a--; while (b < t.Length && Kind(t[b]) == k) b++; } anchor.X = caret.X; anchor.Y = a; caret.Y = b; }
        protected override void OnMouseMove(MouseEventArgs e) { base.OnMouseMove(e); var p = e.GetPosition(this); if (drag) { var c = At(p); if (c != caret) { caret = c; under.InvalidateVisual(); BringIntoView(new Rect(Math.Max(0, p.X), p.Y - 10, 1, 20)); } return; } if (Hot == null) return; int i = RowAt(p); if (i != hot) { Glow(i); Hot(i); } }
        protected override void OnMouseLeave(MouseEventArgs e) { base.OnMouseLeave(e); Glow(-1); Hot?.Invoke(-1); }
        protected override void OnMouseLeftButtonUp(MouseButtonEventArgs e) { base.OnMouseLeftButtonUp(e); if (!drag) return; drag = false; ReleaseMouseCapture(); if (anchor == caret) { int i = RowAt(e.GetPosition(this)); if (i >= 0) Pick?.Invoke(i); } }
        protected override void OnKeyDown(KeyEventArgs e) { base.OnKeyDown(e); if (Keyboard.Modifiers != ModifierKeys.Control) return; if (e.Key == Key.C) { CopySel(); e.Handled = true; } else if (e.Key == Key.A) { All(); e.Handled = true; } }
    }
}
