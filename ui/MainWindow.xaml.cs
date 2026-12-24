using System; using System.Collections.Generic; using System.Diagnostics; using System.IO; using System.Linq; using System.Threading; using System.Threading.Tasks; using System.Windows; using System.Windows.Controls; using System.Windows.Controls.Primitives; using System.Windows.Input; using System.Windows.Interop; using System.Windows.Media; using System.Windows.Media.Animation; using System.Windows.Shapes; using System.Windows.Threading;
namespace Myco {
    public class SideItem { public string A { get; set; } public string B { get; set; } public bool It; public FontStyle Style => It ? FontStyles.Italic : FontStyles.Normal; }
    class CatItem { public string Name { get; set; } public string N { get; set; } }
    public partial class MainWindow : Window {
        readonly DispatcherTimer typing = new DispatcherTimer(), toastT = new DispatcherTimer { Interval = TimeSpan.FromSeconds(2.4) }, busyT = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(260) }, sizeT = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(160) };
        readonly List<string> hist = new List<string>(); bool mute, built, ready; CancellationTokenSource dl;
        public MainWindow() {
            InitializeComponent(); typing.Tick += (s, e) => { typing.Stop(); Run(false); }; busyT.Tick += (s, e) => { busyT.Stop(); Slide(true); }; sizeT.Tick += (s, e) => Imprint();
            toastT.Tick += (s, e) => { toastT.Stop(); Toast.BeginAnimation(OpacityProperty, new DoubleAnimation(0, TimeSpan.FromMilliseconds(180))); };
            Topmost = Store.Top; built = true; PaintTheme(); Ui.ThemeChanged += () => { PaintTheme(); Imprint(); }; Home();
            SourceInitialized += (s, e) => { PaintTheme(); TextOptions.SetTextFormattingMode(this, HwndSource.FromHwnd(new WindowInteropHelper(this).Handle).CompositionTarget.TransformToDevice.M11 < 1.2 ? TextFormattingMode.Display : TextFormattingMode.Ideal); }; StateChanged += (s, e) => Root.Margin = new Thickness(WindowState == WindowState.Maximized ? 8 : 0); Hero.SizeChanged += (s, e) => Imprint(true);
            Closing += (s, e) => { if (!App.Quitting) { e.Cancel = true; HideToTray(); } };
        }
        // ------------------------------------------------ 窗口
        void PaintTheme() {
            ThemeIco.Data = Ui.Res<Geometry>(Ui.Dark ? "iSun" : "iMoon"); var h = new WindowInteropHelper(this).Handle; if (h == IntPtr.Zero) return;
            bool mica = Store.Mica && Native.Build >= 22621; HwndSource.FromHwnd(h).CompositionTarget.BackgroundColor = mica ? Colors.Transparent : ((SolidColorBrush)Ui.Res<Brush>("Bg")).Color;
            Native.Dwm(h, 20, Ui.Dark ? 1 : 0); Native.Dwm(h, 33, 2); if (Native.Build >= 22621) Native.Dwm(h, 38, mica ? 2 : 1);
            LeftBg.Visibility = mica ? Visibility.Collapsed : Visibility.Visible;            // 左页透出 Mica，右页始终是不透明的纸
        }
        void OnTheme(object s, RoutedEventArgs e) { Store.Theme = Ui.Dark ? 1 : 2; Store.Save(); Ui.ApplyTheme(); if (NavS.IsChecked == true) ShowSettings(); }
        void OnMin(object s, RoutedEventArgs e) => WindowState = WindowState.Minimized;
        void OnMax(object s, RoutedEventArgs e) => WindowState = WindowState == WindowState.Maximized ? WindowState.Normal : WindowState.Maximized;
        void OnClose(object s, RoutedEventArgs e) => HideToTray();
        void HideToTray() { Hide(); if (!Store.Tip) { Store.Tip = true; Store.Save(); App.Me.Balloon("菌译仍在后台运行", "划词翻译继续可用；右键托盘图标可以退出。"); } }
        public void Popup() { if (!IsVisible) Show(); if (WindowState == WindowState.Minimized) WindowState = WindowState.Normal; Activate(); In.Focus(); if (In.Text.Length < 60) In.SelectAll(); }
        public void Say(string s) { ToastT.Text = s; Toast.BeginAnimation(OpacityProperty, new DoubleAnimation(1, TimeSpan.FromMilliseconds(90))); toastT.Stop(); toastT.Start(); }
        // 260 毫秒内完成的翻译不显示进度，避免闪动
        void SetBusy(bool on) { busyT.Stop(); if (on) busyT.Start(); else Slide(false); }
        void Slide(bool on) { Busy.Visibility = on ? Visibility.Visible : Visibility.Hidden; Busy.BeginAnimation(Canvas.LeftProperty, on ? new DoubleAnimation(-120, QR.ActualWidth, TimeSpan.FromSeconds(1.2)) { RepeatBehavior = RepeatBehavior.Forever } : null); }
        void OnNav(object s, RoutedEventArgs e) {
            if (!built) return; bool q = s == NavQ; QL.Visibility = QR.Visibility = q ? Visibility.Visible : Visibility.Collapsed; SubL.Visibility = SubR.Visibility = q ? Visibility.Collapsed : Visibility.Visible;
            if (q) In.Focus(); else if (s == NavV) ShowVoc(); else if (s == NavT) ShowTerms(); else ShowSettings();
        }
        /// <summary>引擎就绪。在此之前界面已可输入，输入的内容在这里补查</summary>
        public void Ready() { ready = true; Print.Live(); if (Cur != "") Run(false); else Home(); }
        public void Progress(double v) { if (Cur == "") { Stage("首次运行", $"正在准备离线数据  {v * 100:0}%", null); if (Print.Source != null) Print.Clip = new EllipseGeometry(new Point(Print.Width / 2, Print.Height / 2), Print.Width * .5 * (.12 + .88 * v), Print.Width * .5 * (.12 + .88 * v)); if (v >= 1) Print.Clip = null; } }

        // ------------------------------------------------ 首页：当日的孢子印 + 今日术语
        static uint Seed => (uint)(DateTime.Today.Year * 10000 + DateTime.Today.Month * 100 + DateTime.Today.Day); string daily;
        void Imprint(bool sizing = false) {
            double w = Hero.ActualWidth, h = Hero.ActualHeight; if (w < 50) return; double k = PresentationSource.FromVisual(this)?.CompositionTarget?.TransformToDevice.M11 ?? 1, d = Math.Round(Math.Max(w * 1.08, h * .9) * k) / k;   // 图像与屏幕像素一一对应，褶线才锐利
            Print.Width = Print.Height = d; Print.Margin = new Thickness(Math.Round((w * .63 - d / 2) * k) / k, Math.Round((h * .42 - d / 2) * k) / k, -d, -d);
            sizeT.Stop(); if (sizing && Print.Source != null) sizeT.Start(); else Print.Show(Seed, Math.Min(1600, (int)Math.Round(d * k)), Ui.PrintColor);   // 拖动窗口边缘时先拉伸，停手后再重算
        }
        void Stage(string small, string big, string zh) { Daily.Children.Clear(); Daily.Children.Add(Ui.Txt(small, 12, "Dim")); var t = Ui.Txt(big, zh == null ? 20 : 34, "Text", zh == null ? "Zh" : "EnD").At(-1, 6); if (zh != null && Engine.IsLatin(big)) t.FontStyle = FontStyles.Italic; Daily.Children.Add(t); if (zh != null) Daily.Children.Add(Ui.Txt(zh, 17, "Text", "Zh").At(0, 5)); }
        void OnDaily(object s, MouseButtonEventArgs e) { if (daily != null) Go(daily); }
        void Home() {
            Engine.Stop(); SetBusy(false); Res.Visibility = Visibility.Collapsed; Hero.Visibility = Visibility.Visible; Dispatcher.BeginInvoke(DispatcherPriority.Loaded, new Action(() => Imprint())); Layout(false);   // 隐藏期间可能换过主题
            Mode(null); daily = null;
            if (ready && !Engine.DictOk) Stage("离线词典没有就绪", "请重新启动程序。若仍如此，可能被安全软件拦截。", null);
            else if (ready) { var d = Engine.Daily((int)(Seed * 2654435761u >> 1)); if (d != null) { daily = d[0]; Stage("今日术语", d[0], d[1]); } }
            Tips.Children.Clear(); void Tip(string k, string t) { var p = new DockPanel { Margin = new Thickness(0, 5, 0, 0) }; var a = Ui.Txt(k, 13, "Text"); a.Width = 118; p.Children.Add(a); p.Children.Add(Ui.Txt(t, 13, "Dim")); Tips.Children.Add(p); }
            var rec = hist.AsEnumerable().Reverse().Where(x => x.Length < 40 && !x.Contains("\n")).Distinct().Take(5).ToList();
            if (rec.Count > 0) { Tips.Children.Add(Ui.Txt("最近", 12, "Dim")); foreach (var x in rec) { string k = x; var t = Ui.Txt(k, 16, "Text", "En").At(0, 5); t.Cursor = Cursors.Hand; t.Background = Brushes.Transparent; t.MouseEnter += (a, b) => t.Bind(TextBlock.ForegroundProperty, "Accent"); t.MouseLeave += (a, b) => t.Bind(TextBlock.ForegroundProperty, "Text"); t.MouseLeftButtonUp += (a, b) => Go(k); Tips.Children.Add(t); } }
            else { Tips.Children.Add(Ui.Txt("在任何程序里划词", 12, "Dim")); Tip("选中文字", "点鼠标旁出现的标记"); if (Store.Hotkey != 0) Tip(HotKey.Name(Store.Hotkey, " "), "译出选中的文字"); if (Store.CopyCopy) Tip("Ctrl C  C", "按住 Ctrl，连按两次 C"); }
        }

        // ------------------------------------------------ 查询
        string Cur => In.Text.Trim(); int Dir => D1.IsChecked == true ? 1 : D2.IsChecked == true ? 2 : 0; bool Words => Engine.IsWord(Engine.Clean(Cur), Cur); List<int[]> map = new List<int[]>(); string shown; bool wordy;
        void OnInput(object s, TextChangedEventArgs e) {
            Hint.Visibility = In.Text == "" ? Visibility.Visible : Visibility.Collapsed; Tips.Visibility = Hint.Visibility; Count.Text = In.Text.Length > 60 ? In.Text.Length + " 字" : ""; Hl.Children.Clear(); if (e.Changes.Any(c => c.AddedLength > 300)) Dispatcher.BeginInvoke(DispatcherPriority.Background, new Action(In.ScrollToHome));   // 粘贴长文后从头看起
            if (mute || !built) return; typing.Stop(); if (Cur == "") { Home(); return; }
            typing.Interval = TimeSpan.FromMilliseconds(ready && Words ? 40 : 300); typing.Start();
        }
        void OnInKey(object s, KeyEventArgs e) { if (e.Key == Key.Return && Keyboard.Modifiers != ModifierKeys.Shift) { e.Handled = true; typing.Stop(); Run(true); } else if (e.Key == Key.Escape) { if (In.Text != "") In.Text = ""; else HideToTray(); } else if (e.Key == Key.Down && wordy && Side.Items.Count > 0 && In.LineCount <= 1) { e.Handled = true; Side.SelectedIndex = 0; ((UIElement)Side.ItemContainerGenerator.ContainerFromIndex(0))?.Focus(); } }
        void OnDir(object s, RoutedEventArgs e) { if (built && Cur != "") Run(false); }
        void OnClear(object s, RoutedEventArgs e) { In.Text = ""; In.Focus(); }
        void OnBack(object s, RoutedEventArgs e) { while (hist.Count > 0 && hist[hist.Count - 1] == Cur) hist.RemoveAt(hist.Count - 1); if (hist.Count == 0) { Say("没有更早的记录"); return; } string q = hist[hist.Count - 1]; hist.RemoveAt(hist.Count - 1); Go(q); }
        public void Go(string q) { NavQ.IsChecked = true; mute = true; In.Text = q; In.CaretIndex = q.Length; mute = false; typing.Stop(); Run(true); }
        /// <summary>左页两种布局：查词时输入框在上、候选词在下；译文时原文占满整页</summary>
        void Layout(bool words) { wordy = words; RowIn.Height = words ? GridLength.Auto : new GridLength(1, GridUnitType.Star); RowSide.Height = words ? new GridLength(1, GridUnitType.Star) : new GridLength(0); double f = words || Cur == "" ? 21 : Store.Font + 2; In.MaxHeight = words ? 90 : double.PositiveInfinity; if (In.FontSize != f) In.FontSize = f; if (words || Cur == "") In.ClearValue(TextBlock.LineHeightProperty); else TextBlock.SetLineHeight(In, Math.Round(f * 1.62)); }
        void Run(bool keep) {
            string raw = Cur; if (raw == "") { Home(); return; } if (!ready) return; if (keep && (hist.Count == 0 || hist[hist.Count - 1] != raw)) { hist.Add(raw); if (hist.Count > 100) hist.RemoveAt(0); }
            Hero.Visibility = Visibility.Collapsed; Res.Visibility = Visibility.Visible; string q = Engine.Clean(raw); Engine.Stop(); SetBusy(false); bool w = Engine.IsWord(q, raw); Layout(w);
            if (w) { Side.ItemsSource = Engine.Suggest(q, 60).Select(x => new SideItem { A = x[0], B = x[1], It = x[2] == "1" && Engine.IsLatin(x[0]) }).ToList(); ShowWord(q); } else { Side.ItemsSource = null; ShowText(raw); }
        }
        void OnSide(object s, SelectionChangedEventArgs e) { if (Side.SelectedItem is SideItem i) ShowWord(i.A); }
        string stat = ""; void Mode(string m) { Acts.Children.Clear(); Stat.Text = stat = ""; Out.Visibility = m == "text" ? Visibility.Collapsed : Visibility.Visible; TextP.Visibility = m == "text" ? Visibility.Visible : Visibility.Collapsed; shown = m == "word" ? shown : null; }
        void ShowWord(string q) {
            var t = Stopwatch.StartNew(); Mode("word"); shown = q; Out.Children.Clear(); OutSv.ScrollToTop(); var v = Ui.Entry(q, false, Go);
            Acts.Children.Add(Ui.Ico("iSpeak", "朗读", () => { if (!Engine.Speak(q)) Say("系统未安装语音组件"); }));
            Button st = null; void Paint() { bool on = Store.Starred(q); ((Icon)st.Content).Fill = on ? Ui.Res<Brush>("Accent") : null; st.SetResourceReference(ForegroundProperty, on ? "Accent" : "Dim"); st.ToolTip = on ? "移出生词本" : "收入生词本"; }
            if (v != null) { st = Ui.Ico("iStar", "收入生词本", () => { bool ok = Store.Toggle(q); Paint(); Say(!ok ? "保存失败：文件可能正被 Excel 打开" : Store.Starred(q) ? "已收入生词本" : "已移出生词本"); }); Paint(); Acts.Children.Add(st); }
            if (v != null) { Out.Children.Add(v); Stat.Text = Engine.IsZh(q) ? "" : "本机词典"; return; }
            Out.Children.Add(Ui.Sel(q, (Store.Font + 1) * 2.2, "Text", Engine.IsZh(q) ? "Zh" : "EnD", 1.2)); Out.Children.Add(Ui.Rule(20, 18)); Missing(Out, q, Dir, false, Go, SetBusy);
        }
        /// <summary>词典未收录：拼写建议 + 机器翻译（主窗口与弹窗共用）</summary>
        public static void Missing(Panel to, string q, int dir, bool compact, Action<string> go, Action<bool> busy) {
            busy(true); double f = Store.Font + 1; Engine.Translate(q, dir, fz => { if (fz.Count == 0) return; to.Children.Add(Ui.Txt("词典里没有这个词。相近的有：", 12, "Dim").At(0, compact ? 8 : 0, 0, 6)); to.Children.Add(Ui.Terms(fz.Take(compact ? 4 : 8).Select(x => new[] { x[0], x[1].Length > 24 ? x[1].Substring(0, 24) + "…" : x[1], x[0] }).ToList(), f, compact, go)); },
                (p, s, d, q2) => { string t = d.TrimEnd('.', '。'); if (string.Equals(t, q, StringComparison.OrdinalIgnoreCase)) return; to.Children.Add(Ui.Txt("机器翻译", 12, "Dim").At(0, compact ? 10 : 18, 0, 4)); to.Children.Add(Ui.Sel(t, f * 1.2, "Text", Engine.IsZh(t) ? "Zh" : "En")); },
                r => { busy(false); if (r < 0) to.Children.Add(NeedModel()); });
        }
        static UIElement NeedModel() { var p = new StackPanel(); p.Children.Add(Ui.Txt("还没有翻译模型", 22, "Text", "Zh")); var t = Ui.Txt($"查词不受影响。整句翻译需要下载一次轻量离线模型（{Data.MissingBytes / 1048576.0:0} MB），之后不再需要网络。要更准的译文，请改用自带高精度模型的完整版。", 14, "Dim").At(0, 8, 0, 18); t.LineHeight = 23; p.Children.Add(t); p.Children.Add(Ui.Btn("下载翻译模型", () => { App.Me.Win.Popup(); App.Me.Win.NavS.IsChecked = true; App.Me.Win.StartDownload(); }, "Primary")); return p; }

        Sheet sheet; StackPanel after;
        void ShowText(string raw) {
            bool bi = Store.Bilingual, zhSrc = Dir == 2 || (Dir == 0 && Engine.IsZh(raw)), first = true; var clock = Stopwatch.StartNew(); string full = In.Text; int from = 0; map = new List<int[]>(); Hl.Children.Clear(); SetBusy(true);
            Warm(); bool wasText = TextP.Visibility == Visibility.Visible; if (!wasText) { sheet.Start(Store.Font + 2, bi, zhSrc); after.Children.Clear(); OutSv.ScrollToTop(); } Mode("text");
            Acts.Children.Add(Ui.Ico("iSpeak", "朗读译文", () => { if (!Engine.Speak(sheet.Text)) Say("系统未安装语音组件"); }));
            var pair = Ui.Ico("iPair", "逐句对照", () => { Store.Bilingual = !Store.Bilingual; Store.Save(); Run(false); }); if (bi) pair.SetResourceReference(ForegroundProperty, "Accent"); Acts.Children.Add(pair);
            Acts.Children.Add(Ui.Ico("iCopy", "复制译文（学名斜体可带入 Word）", () => Say(Engine.Copy(sheet.Text, sheet.Rich) ? "译文已复制" : "复制失败，剪贴板被占用")));
            void Begin() { if (!first) return; first = false; if (wasText) { sheet.Start(Store.Font + 2, bi, zhSrc); after.Children.Clear(); } }      // 旧译文留到新译文出现为止，编辑时不闪
            Engine.Translate(raw, Dir, null, (p, s, d, q) => { Begin(); sheet.Add(p, s, d, q); map.Add(Locate(full, s, ref from)); },
                r => { SetBusy(false); Begin(); if (r < 0) { Mode("need"); Out.Children.Clear(); Out.Children.Add(NeedModel()); return; }
                    Stat.Text = stat = $"{sheet.Count} 句，{Math.Max(.01, clock.Elapsed.TotalSeconds):0.00} 秒　" + (sheet.Doubts > 0 ? "虚线处的数字或学名与原文对不上，指向它看说明" : "机器翻译，引用前请核对"); var ts = Engine.Scan(raw); if (ts.Count > 0) { after.Children.Add(Ui.Rule(10, 16)); after.Children.Add(Ui.Txt($"文中术语　{ts.Count}", 12, "Dim").At(0, 0, 0, 8)); after.Children.Add(Ui.Terms(ts, Store.Font, false, k => { Native.GetCursorPos(out var pt); App.Me.ShowPopup(k, pt); })); } });
        }
        /// <summary>提前建好译文控件，第一次翻译不必现造</summary>
        public void Warm() { if (sheet != null) return; sheet = new Sheet(); after = new StackPanel(); TextP.Children.Add(sheet); TextP.Children.Add(after); sheet.Hot += Shine; sheet.Pick += i => { if (i < map.Count && map[i] != null) { int l = In.GetLineIndexFromCharacterIndex(map[i][0]); if (l >= 0) In.ScrollToLine(l); Shine(i); } }; }

        // ------------------------------------------------ 原文与译文逐句对应
        /// <summary>在输入框原文中定位一句。引擎会合并 PDF 断行，所以比较时忽略空白和行末连字符</summary>
        static int[] Locate(string t, string s, ref int from) {
            int p = from, a = -1; foreach (char c in s) { if (char.IsWhiteSpace(c)) continue; while (p < t.Length && t[p] != c && (char.IsWhiteSpace(t[p]) || t[p] == '-' || t[p] == '\u00ad')) p++; if (p >= t.Length || t[p] != c) return null; if (a < 0) a = p; p++; }
            if (a < 0) return null; from = p; return new[] { a, p };
        }
        int shine = -1;
        Rect Glyph(int i, bool right) { try { return In.GetRectFromCharacterIndex(i, right); } catch (ArgumentException) { return Rect.Empty; } }     // 个别连字内部取不到坐标，略过该行高亮即可
        void Shine(int i) {
            shine = i; Hl.Children.Clear(); if (stat != "") Stat.Text = sheet?.Note(i) ?? stat; if (wordy || i < 0 || i >= map.Count || map[i] == null || map[i][1] > In.Text.Length) return; int a = map[i][0], b = map[i][1];
            int l0 = In.GetFirstVisibleLineIndex(), l1 = In.GetLastVisibleLineIndex(); if (l0 < 0 || l1 < 0) return;
            while (a < b) {                                                       // 逐行：二分找到本行最后一个字，再取首尾坐标
                int l = In.GetLineIndexFromCharacterIndex(a), lo = a, hi = b - 1; if (l > l1) return; while (lo < hi) { int m = (lo + hi + 1) / 2; if (In.GetLineIndexFromCharacterIndex(m) > l) hi = m - 1; else lo = m; }
                int z = lo; while (z > a && char.IsWhiteSpace(In.Text[z])) z--; if (l >= l0) { Rect r0 = Glyph(a, false), r1 = Glyph(z, true); if (!r0.IsEmpty && !r1.IsEmpty && r1.X > r0.X) { var r = new Rectangle { Width = r1.X - r0.X, Height = r0.Height }.Bind(Shape.FillProperty, "Tint"); Canvas.SetLeft(r, r0.X); Canvas.SetTop(r, r0.Y); Hl.Children.Add(r); } }
                a = lo + 1; while (a < b && char.IsWhiteSpace(In.Text[a])) a++;
            }
        }
        void OnInMove(object s, MouseEventArgs e) { if (wordy || sheet == null || e.LeftButton == MouseButtonState.Pressed || map.Count == 0) return; int c = In.GetCharacterIndexFromPoint(e.GetPosition(In), false), i = c < 0 ? -1 : map.FindIndex(m => m != null && c >= m[0] && c < m[1]); if (i == shine) return; Shine(i); sheet.Glow(i); }
        void OnInLeave(object s, MouseEventArgs e) { Shine(-1); sheet?.Glow(-1); } void OnInScroll(object s, ScrollChangedEventArgs e) { if (shine >= 0 && e.VerticalChange != 0) Shine(shine); }

        // ------------------------------------------------ 其余页面共用：左页大标题，右页内容
        ResourceDictionary pages; ResourceDictionary Pages => pages ?? (pages = new ResourceDictionary { Source = new Uri("/MycoTrans;component/Pages.xaml", UriKind.Relative) });
        StackPanel Head(string t, out TextBlock note) { var p = new StackPanel(); p.Children.Add(Ui.Txt(t, 34, "Text", "Zh")); note = Ui.Txt("", 13, "Dim").At(1, 10, 0, 0); note.LineHeight = 21; p.Children.Add(note); return p; }
        static TextBox Input(string hint) => new TextBox { Style = Ui.Res<Style>("Input"), Tag = hint };
        ListBox List(string tpl) { var l = new ListBox { Style = Ui.Res<Style>("List"), ItemTemplate = (DataTemplate)Pages[tpl] }; return l; }
        static bool Inside<T>(object o) { for (var d = o as DependencyObject; d != null; d = d is Visual ? VisualTreeHelper.GetParent(d) : LogicalTreeHelper.GetParent(d)) if (d is T) return true; return false; }
        void Put(UIElement l, UIElement r) { SubL.Content = l; SubR.Content = r; }

        // ------------------------------------------------ 生词本
        UIElement vL; ListBox vR; TextBlock vN; TextBox vQ;
        void ShowVoc() {
            if (vL == null) {
                var p = Head("生词本", out vN); p.Children.Add(vQ = Input("搜索").At(0, 26)); vQ.TextChanged += (s, e) => FillVoc();
                p.Children.Add(Ui.Btn("用 Excel 打开", () => { if (Store.Vocs.Count == 0) Say("生词本为空"); else if (Store.SaveVoc() || File.Exists(Store.VocPath)) Ui.Url(Store.VocPath); }).At(0, 28)); p.Children.Add(Ui.Btn("打开所在文件夹", () => Ui.Url(Store.User)).At(0, 8)); vL = p;
                vR = List("VocT").At(36, 6, 6, 0); vR.MouseLeftButtonUp += (s, e) => { if (vR.SelectedItem is Voc v && !Inside<Button>(e.OriginalSource) && !Inside<ScrollBar>(e.OriginalSource)) Go(v.Word); };
                vR.AddHandler(ButtonBase.ClickEvent, new RoutedEventHandler((s, e) => { if ((e.OriginalSource as FrameworkElement)?.DataContext is Voc v) { Store.Vocs.Remove(v); Say(Store.SaveVoc() ? "已移除 " + v.Word : "保存失败：文件可能正被 Excel 打开"); FillVoc(); } }));
            }
            FillVoc(); Put(vL, Store.Vocs.Count > 0 ? (UIElement)vR : new Mark { Width = 240, Height = 240, IsHitTestVisible = false }.Bind(Mark.ForegroundProperty, "Line"));
        }
        void FillVoc() { string q = vQ.Text.Trim(); vR.ItemsSource = Store.Vocs.Where(v => q == "" || v.Word.IndexOf(q, StringComparison.OrdinalIgnoreCase) >= 0 || v.Mean.Contains(q)).ToList(); vN.Text = Store.Vocs.Count == 0 ? "还没有生词。查词后点右下角的星标收入。" : $"{Store.Vocs.Count} 个词，存为 CSV，可直接导入 Anki。"; }

        // ------------------------------------------------ 术语库
        UIElement tL; ListBox tR, tC; TextBlock tN; TextBox tQ, tEn, tZh; List<TermRow> rows = new List<TermRow>(); string cat = "全部"; bool filling;
        void ShowTerms() {
            if (tL == null) {
                var g = new Grid(); foreach (var h in new[] { GridLength.Auto, new GridLength(1, GridUnitType.Star), GridLength.Auto }) g.RowDefinitions.Add(new RowDefinition { Height = h });
                var p = Head("术语库", out tN); p.Children.Add(tQ = Input("搜索中文或英文").At(0, 20, 0, 12)); tQ.TextChanged += (s, e) => Filter(); g.Children.Add(p);
                tC = List("CatT").At(-10, 0, 0, 0); tC.SelectionChanged += (s, e) => { if (!filling && tC.SelectedItem is CatItem c) { cat = c.Name; Filter(); } }; Grid.SetRow(tC, 1); g.Children.Add(tC);
                var a = new StackPanel { Margin = new Thickness(0, 14, 0, 0) }; a.Children.Add(Ui.Txt("添加自己的译法", 12, "Dim")); var two = new Grid(); two.ColumnDefinitions.Add(new ColumnDefinition()); two.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(18) }); two.ColumnDefinitions.Add(new ColumnDefinition()); two.ColumnDefinitions.Add(new ColumnDefinition { Width = GridLength.Auto });
                two.Children.Add(tEn = Input("英文")); two.Children.Add(tZh = Input("中文")); Grid.SetColumn(tZh, 2); tEn.ToolTip = "可写多个形式，如 hypha|hyphae"; tZh.KeyDown += (s, e) => { if (e.Key == Key.Return) AddTerm(); }; var ok = Ui.Btn("添加", AddTerm, "Primary").At(14, 2, 0, 0); Grid.SetColumn(ok, 3); two.Children.Add(ok); a.Children.Add(two); Grid.SetRow(a, 2); g.Children.Add(a); tL = g;
                tR = List("TermT").At(36, 6, 6, 0); tR.MouseLeftButtonUp += (s, e) => { if (tR.SelectedItem is TermRow t && !Inside<Button>(e.OriginalSource) && !Inside<ScrollBar>(e.OriginalSource)) Go(t.En.Split(',')[0]); };
                tR.AddHandler(ButtonBase.ClickEvent, new RoutedEventHandler((s, e) => { if ((e.OriginalSource as FrameworkElement)?.DataContext is TermRow t) { Say(Store.DelTerm(t) ? "已删除 " + t.En : "删除失败"); FillTerms(); } }));
            }
            if (!ready) { Say("离线数据还在准备"); } FillTerms(); Put(tL, tR);
        }
        void FillTerms() {
            var all = Engine.DictOk ? Engine.AllTerms() : new List<string[]>(); rows = all.Select(x => new TermRow { Cat = x[0], En = x[1], Zh = x[2], User = x[3] == "1" }).ToList(); rows = rows.Where(r => r.User).Reverse().Concat(rows.Where(r => !r.User)).ToList(); tN.Text = "整句翻译按这里的译名校正，自己添加的优先。";
            var cs = new List<CatItem> { new CatItem { Name = "全部", N = rows.Count.ToString() }, new CatItem { Name = "我的术语", N = rows.Count(r => r.User).ToString() } }; cs.AddRange(rows.Where(r => !r.User).GroupBy(r => r.Cat).Select(k => new CatItem { Name = k.Key, N = k.Count().ToString() })); filling = true; tC.ItemsSource = cs; tC.SelectedItem = cs.FirstOrDefault(c => c.Name == cat); filling = false; Filter();
        }
        void Filter() { string q = tQ.Text.Trim(); tR.ItemsSource = rows.Where(r => (cat == "全部" || r.Cat == cat) && (q == "" || r.En.IndexOf(q, StringComparison.OrdinalIgnoreCase) >= 0 || r.Zh.Contains(q))).ToList(); }
        void AddTerm() { string a = tEn.Text.Trim().Replace("=", " "), b = tZh.Text.Trim(); if (a == "" || b == "") { Say("请同时填写英文和中文"); return; } bool ok = Store.AddTerm(a, b); Say(ok ? "已添加 " + a : "保存失败"); if (ok) { tEn.Text = tZh.Text = ""; tEn.Focus(); } FillTerms(); }

        // ------------------------------------------------ 设置
        TextBlock dlT; Button dlB; Border dlBar, dlTrack;
        void ShowSettings() {
            var l = Head("设置", out var note); note.Text = "改动即时生效。"; var about = Ui.Txt("菌译 4.3.2\n© 2026 Dragon Jiang\n源码公开，仅限非商业使用（PolyForm Noncommercial 1.0.0）\ngithub.com/anicomplex/Junyi\n\n词典　ECDICT（MIT）\n翻译模型　Mozilla Firefox Translations（MPL 2.0），完整版经论文摘要微调\n字体　基于思源宋体与 Source Serif 修改（OFL 1.1）\n\n除下载模型和点击联网查询外，程序不访问网络，也不上传任何内容。", 12, "Dim"); about.LineHeight = 21; about.VerticalAlignment = VerticalAlignment.Bottom; var lg = new Grid(); lg.Children.Add(l); lg.Children.Add(about);
            var sp = new StackPanel { Margin = new Thickness(46, 0, 34, 30) }; Panel box = null;
            void Sec(string t) { var h = Ui.Txt(t, 12, "Dim").At(0, box == null ? 26 : 34, 0, 4); sp.Children.Add(h); box = sp; }
            void Item(string t, string d, FrameworkElement c, string ink = "Dim") { var g = new DockPanel { Margin = new Thickness(0, 12, 0, 13) }; c.VerticalAlignment = VerticalAlignment.Center; if (c.Margin.Left == 0) c.Margin = new Thickness(20, 0, 0, 0); DockPanel.SetDock(c, Dock.Right); g.Children.Add(c); var p = new StackPanel { VerticalAlignment = VerticalAlignment.Center }; p.Children.Add(Ui.Txt(t, 14)); if (d != null) { var x = Ui.Txt(d, 12, ink).At(0, 4); x.LineHeight = 18; p.Children.Add(x); } g.Children.Add(p); sp.Children.Add(g); sp.Children.Add(Ui.Rule(0, 0)); }
            CheckBox Tg(string n, bool v, Action<bool> f) { var c = new CheckBox { Style = Ui.Res<Style>("Toggle"), IsChecked = v }; System.Windows.Automation.AutomationProperties.SetName(c, n); c.Click += (s, e) => { f(c.IsChecked == true); Store.Save(); }; return c; }
            FrameworkElement Pick(string[] n, int cur, Action<int> f) { var p = new StackPanel { Orientation = Orientation.Horizontal }; string g = Guid.NewGuid().ToString(); for (int i = 0; i < n.Length; i++) { int k = i; var r = new RadioButton { Style = Ui.Res<Style>("Seg"), GroupName = g, Content = n[i], IsChecked = i == cur, Margin = new Thickness(2, 0, 0, 0) }; r.Checked += (s, e) => { f(k); Store.Save(); }; p.Children.Add(r); } return p; }
            Sec("划词"); Item("划词后显示标记", "拖选或双击文字后，在鼠标旁显示，点击看译文", Tg("划词后显示标记", Store.Icon, v => Store.Icon = v)); Item("连按两次 Ctrl+C 翻译", "适用于所有能复制文字的程序", Tg("连按两次 Ctrl+C 翻译", Store.CopyCopy, v => Store.CopyCopy = v));
            var hk = new StackPanel { Orientation = Orientation.Horizontal }; if (Store.Hotkey != 0) { hk.Children.Add(HotKey.Draw(Store.Hotkey, false)); } var he = Ui.Btn("更改", () => { if (!App.Me.EditHotkey()) return; ShowSettings(); Say(Store.Hotkey == 0 ? "已停用快捷键" : "快捷键已改为 " + HotKey.Name(Store.Hotkey)); }); he.Margin = new Thickness(14, 0, 0, 0); System.Windows.Automation.AutomationProperties.SetName(he, "更改快捷键"); hk.Children.Add(he);
            Item("快捷键", Store.Hotkey == 0 ? "现在没有设置" : App.Me.HotOk ? "选中文字后按下，弹出译文" : "已被其他程序占用，按下没有反应，请换一个", hk, App.Me.HotOk ? "Dim" : "Warn");
            Sec("外观"); Item("主题", null, Pick(new[] { "跟随系统", "浅色", "深色" }, Store.Theme, v => { Store.Theme = v; Ui.ApplyTheme(); ShowSettings(); }));
            var ac = new StackPanel { Orientation = Orientation.Horizontal }; for (int i = 0; i < 4; i++) { int k = i; var b = new Button { Style = Ui.Res<Style>("IconBtn"), Width = 36, Height = 36, ToolTip = Ui.AccentNames[i], Content = new Mark { Width = 24, Height = 24, Foreground = Ui.AccentPreview(i) } }; System.Windows.Automation.AutomationProperties.SetName(b, Ui.AccentNames[i]); if (i == Store.Accent) b.SetResourceReference(BorderBrushProperty, "Faint"); b.Click += (s, e) => { Store.Accent = k; Store.Save(); Ui.ApplyTheme(); ShowSettings(); }; ac.Children.Add(b); } Item("孢子印", Ui.AccentNames[Store.Accent], ac); Item("首页动画", "菌丝缓缓摆动，鼠标划过时有扰动", Tg("首页动画", Store.Flow, v => { Store.Flow = v; Print.Check(); }));
            Item("正文字体", null, Pick(new[] { "宋体", "黑体" }, Store.Serif ? 0 : 1, v => { Store.Serif = v == 0; Ui.LoadFonts(); })); double[] fs = { 13, 15, 17, 20 }; Item("正文字号", null, Pick(new[] { "小", "标准", "大", "特大" }, Math.Max(0, Array.IndexOf(fs, Store.Font)), v => { Store.Font = fs[v]; if (Cur != "") Run(false); }));
            var mica = Tg("Mica 背景", Store.Mica && Native.Build >= 22621, v => { Store.Mica = v; PaintTheme(); }); if (Native.Build < 22621) { mica.IsEnabled = false; mica.Opacity = .4; }
            Item("Mica 背景", Native.Build >= 22621 ? "左页透出桌面壁纸的色调" : "需要 Windows 11 22H2 或更高版本", mica);
            Sec("常规"); Item("主窗口置顶", null, Tg("主窗口置顶", Store.Top, v => { Store.Top = v; Topmost = v; })); Item("开机自动启动", "启动后驻留托盘，不弹出窗口", Tg("开机自动启动", App.Autostart, v => App.Autostart = v));
            Sec("数据"); var st = new StackPanel { Width = 210 }; dlB = Ui.Btn("", () => { if (dl != null) dl.Cancel(); else StartDownload(); }); dlB.HorizontalAlignment = HorizontalAlignment.Right; dlBar = new Border { Height = 2, HorizontalAlignment = HorizontalAlignment.Left, Width = 0 }.Bind(Border.BackgroundProperty, "Accent"); dlTrack = new Border { Height = 2, Margin = new Thickness(0, 10, 0, 4), Child = dlBar }.Bind(Border.BackgroundProperty, "Line"); dlT = Ui.Txt("", 12, "Dim").At(0, 4); dlT.HorizontalAlignment = HorizontalAlignment.Right; st.Children.Add(dlB); st.Children.Add(dlTrack); st.Children.Add(dlT); PaintDl(); Item("整句翻译模型", Data.Big ? "高精度模型，英汉互译，完全离线运行" : "轻量模型，英汉互译，下载后完全离线运行", st);
            Button pb = null; pb = Ui.Btn(Store.Portable ? "已启用" : "启用", () => { Say("正在复制数据…"); pb.IsEnabled = false; Task.Run(() => { bool ok = Store.MakePortable(); Dispatcher.BeginInvoke(new Action(() => Say(ok ? "已启用，重启程序后生效" : "启用失败：程序所在位置不可写"))); }); }); pb.IsEnabled = !Store.Portable; Item("便携模式", "数据都放进程序旁的 MycoTransData 文件夹，可随 U 盘带走", pb); Item("个人数据", Store.User, Ui.Btn("打开文件夹", () => Ui.Url(Store.User)));
            Sec("帮助"); Item("反馈问题", "译错、漏译或程序出错，请到 GitHub Issues 提出", Ui.Btn("打开网页", () => Ui.Url("https://github.com/anicomplex/Junyi/issues")));
            double at = (SubR.Content as ScrollViewer)?.VerticalOffset ?? 0; var sv = new ScrollViewer { VerticalScrollBarVisibility = ScrollBarVisibility.Auto, Focusable = false, Content = sp }; Put(lg, sv); sv.ScrollToVerticalOffset(at);
        }
        public void HotkeyBack() { if (NavS.IsChecked == true) ShowSettings(); Say($"快捷键 {HotKey.Name(Store.Hotkey)} 已恢复可用"); }
        void PaintDl() { if (dlB == null) return; bool ok = Data.ModelsOk; dlB.Content = dl != null ? "暂停" : ok ? "已就绪" : $"下载 {Data.MissingBytes / 1048576.0:0} MB"; dlB.IsEnabled = dl != null || !ok; dlTrack.Visibility = dl != null ? Visibility.Visible : Visibility.Collapsed; if (dl == null) dlBar.Width = 0; dlT.Visibility = dlT.Text == "" ? Visibility.Collapsed : Visibility.Visible; }
        public async void StartDownload() {
            if (dl != null || Data.ModelsOk) return; dl = new CancellationTokenSource(); dlT.Text = "正在连接…"; PaintDl(); long tick = 0; var _ = Dispatcher.BeginInvoke(DispatcherPriority.Background, new Action(() => (dlT.Parent as FrameworkElement)?.BringIntoView(new Rect(0, -60, 10, 260))));
            string err = await Data.Download(p => { long t = Environment.TickCount; if (Math.Abs(t - tick) < 100 && p < 1) return; tick = t; Dispatcher.BeginInvoke(new Action(() => { if (dl == null) return; dlBar.Width = 210 * Math.Min(1, p); dlT.Text = $"{p * 100:0}%"; })); }, dl.Token);
            dl = null; dlT.Text = err ?? "下载完成"; PaintDl(); Say(err ?? "翻译模型已就绪"); if (err == null) Engine.Warm();
        }
    }
}
