using System; using System.Linq; using System.Windows; using System.Windows.Controls; using System.Windows.Input; using System.Windows.Interop; using System.Windows.Media; using System.Windows.Media.Animation; using System.Windows.Shapes; using System.Windows.Threading;
namespace Myco {
    /// <summary>不抢焦点的浮动窗口。圆角和阴影交给系统合成器（DWM）绘制，不用 WPF 的透明窗口，弹出更快</summary>
    class Floating : Window {
        protected Native.POINT at; protected IntPtr H; readonly int corner;
        /// <param name="take">true 为普通对话框：显示时取得焦点，关闭即销毁</param>
        public Floating(int corner, bool take = false) {
            this.corner = corner; WindowStyle = WindowStyle.None; Topmost = !take; ShowActivated = take; ShowInTaskbar = false; ResizeMode = ResizeMode.NoResize; FontFamily = Ui.Res<FontFamily>("UiFont"); FontSize = 13; if (!take) Left = Top = -3000; UseLayoutRounding = true;
            SetResourceReference(BackgroundProperty, "Solid"); SetResourceReference(ForegroundProperty, "Text"); SourceInitialized += (s, e) => { H = new WindowInteropHelper(this).Handle; if (!take) Native.NoActivate(H); Native.Shadow(H); Skin(); }; Ui.ThemeChanged += Skin; if (take) Closed += (s, e) => Ui.ThemeChanged -= Skin; else Closing += (s, e) => e.Cancel = !App.Quitting;
        }
        void Skin() { if (H == IntPtr.Zero) return; var c = ((SolidColorBrush)Ui.Res<Brush>("Line")).Color; Native.Dwm(H, 20, Ui.Dark ? 1 : 0); Native.Dwm(H, 33, corner); Native.Dwm(H, 34, c.B << 16 | c.G << 8 | c.R); HwndSource.FromHwnd(H).CompositionTarget.BackgroundColor = ((SolidColorBrush)Ui.Res<Brush>("Solid")).Color; }
        public IntPtr Handle0 => new WindowInteropHelper(this).EnsureHandle();
        /// <summary>Win11 由系统描边；更早的系统自己画一条</summary>
        protected UIElement Frame(UIElement c) => Native.Build >= 22000 ? c : new Border { BorderThickness = new Thickness(1), Child = c }.Bind(Border.BorderBrushProperty, "Line");
    }
    /// <summary>划词后出现在鼠标旁的标记</summary>
    class Dot : Floating {
        readonly DispatcherTimer t = new DispatcherTimer { Interval = TimeSpan.FromSeconds(3.5) };
        public Dot(Action<Native.POINT> click) : base(3) {
            Width = Height = 32; Cursor = Cursors.Hand; Content = Frame(new Mark { Width = 20, Height = 20, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center }.Bind(Mark.ForegroundProperty, "Accent"));
            MouseLeftButtonUp += (s, e) => { Hide(); click(at); }; t.Tick += (s, e) => Hide(); IsVisibleChanged += (s, e) => { if (!IsVisible) t.Stop(); };
        }
        public void Pop(Native.POINT p) { at = p; void Put() => Native.Place(H, at, Width, Height, 10, 12, 0); Put(); if (!IsVisible) Show(); Put(); Dispatcher.BeginInvoke(DispatcherPriority.Loaded, new Action(() => { if (IsVisible) Put(); })); t.Stop(); t.Start(); }
    }
    class Popup : Floating {
        readonly StackPanel body = new StackPanel(); readonly ScrollViewer sv; readonly Button star, pin; readonly Rectangle busy; readonly DispatcherTimer wait = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(200) }; Sheet sheet; public bool Pinned; string cur = ""; bool word, moved;
        public Popup(Action<string> open) : base(2) {
            Width = 430; SizeToContent = SizeToContent.Height; MaxHeight = 520; var g = new Grid { Background = Brushes.Transparent }; g.RowDefinitions.Add(new RowDefinition()); g.RowDefinitions.Add(new RowDefinition { Height = GridLength.Auto });
            sv = new ScrollViewer { VerticalScrollBarVisibility = ScrollBarVisibility.Auto, Content = body, Focusable = false }; body.Margin = new Thickness(24, 19, 22, 10); g.Children.Add(sv);
            var bar = new Grid { Height = 42, Background = Brushes.Transparent }; var line = new Canvas { Height = 1, VerticalAlignment = VerticalAlignment.Top, ClipToBounds = true }.Bind(Panel.BackgroundProperty, "Line"); line.Children.Add(busy = new Rectangle { Width = 90, Height = 1, Visibility = Visibility.Hidden }.Bind(Shape.FillProperty, "Accent")); bar.Children.Add(line);
            var a = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(16, 1, 0, 0), VerticalAlignment = VerticalAlignment.Center }; a.Children.Add(Ui.Ico("iSpeak", "朗读", () => Engine.Speak(cur), 15)); a.Children.Add(star = Ui.Ico("iStar", "收入生词本", () => { if (word) { Store.Toggle(cur); PaintStar(); } }, 15)); a.Children.Add(Ui.Ico("iCopy", "复制译文", () => { if (word) Engine.Copy(Summary()); else if (sheet != null) Engine.Copy(sheet.Text, sheet.Rich); }, 15)); bar.Children.Add(a);
            var b = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, Margin = new Thickness(0, 1, 10, 0), VerticalAlignment = VerticalAlignment.Center }; b.Children.Add(pin = Ui.Ico("iPin", "固定，可拖动", () => { Pinned = !Pinned; PaintPin(); }, 15)); b.Children.Add(Ui.Ico("iOpen", "在主窗口打开", () => { string q = cur; Hide(); open(q); }, 15)); b.Children.Add(Ui.Ico("iX", "关闭", () => { Pinned = false; PaintPin(); Hide(); }, 15)); bar.Children.Add(b); Grid.SetRow(bar, 1); g.Children.Add(bar); Content = Frame(g);
            MouseLeftButtonDown += (s, e) => { if (e.ButtonState == MouseButtonState.Pressed) { moved = true; try { DragMove(); } catch (InvalidOperationException) { } } };
            wait.Tick += (s, e) => { wait.Stop(); Slide(true); }; SizeChanged += (s, e) => { if (IsVisible && !Pinned && !moved) Put(); }; IsVisibleChanged += (s, e) => { if (!IsVisible) Busy(false); };
        }
        /// <summary>空闲时在一块不显示的临时面板上排一次版，首次划词不必等待字体和控件初始化</summary>
        public static void Warm() { var p = new StackPanel(); var t = new Sheet(); t.Start(16, false, false); t.Add(0, "a", "预热 Botrytis cinerea"); p.Children.Add(t); var v = Ui.Entry("fungus", true, _ => { }); if (v != null) p.Children.Add(v); p.Measure(new Size(430, 900)); p.Arrange(new Rect(0, 0, 430, 900)); }
        void Put() => Native.Place(H, at, ActualWidth > 0 ? ActualWidth : Width, Math.Max(ActualHeight, 100), 8, 18, 0);
        void PaintStar() { bool on = word && Store.Starred(cur); ((Icon)star.Content).Fill = on ? Ui.Res<Brush>("Accent") : null; star.SetResourceReference(ForegroundProperty, on ? "Accent" : "Dim"); star.IsEnabled = word; }
        void PaintPin() { ((Icon)pin.Content).Fill = Pinned ? Ui.Res<Brush>("Tint") : null; pin.SetResourceReference(ForegroundProperty, Pinned ? "Accent" : "Dim"); }
        void Busy(bool on) { wait.Stop(); if (on) wait.Start(); else Slide(false); }
        void Slide(bool on) { busy.Visibility = on ? Visibility.Visible : Visibility.Hidden; busy.BeginAnimation(Canvas.LeftProperty, on ? new DoubleAnimation(-90, 430, TimeSpan.FromSeconds(1)) { RepeatBehavior = RepeatBehavior.Forever } : null); }
        string Summary() { var s = new System.Text.StringBuilder(cur); foreach (var x in Engine.Lookup(cur)) if (x[0] == "T") s.Append("\n" + x[2]); else if (x[0] == "B") s.Append("\n" + x[1]); return s.ToString(); }
        void Open(Native.POINT p) { App.Me.HideDot(); bool was = IsVisible; if (!Pinned || !was) { at = p; moved = false; } sv.ScrollToTop(); if (!was) { Put(); Show(); } UpdateLayout(); if (!moved && !Pinned) Put(); }
        public void Notice(string a, string b, Native.POINT p) { Engine.Stop(); Busy(false); cur = ""; word = false; PaintStar(); body.Children.Clear(); body.Children.Add(Ui.Txt(a, 19, "Text", "Zh")); var t = Ui.Txt(b, 13, "Dim").At(0, 8, 0, 4); t.LineHeight = 21; body.Children.Add(t); Open(p); }
        public void Query(string raw, Native.POINT p) {
            raw = raw.Trim(); if (raw.Length > 20000) raw = raw.Substring(0, 20000); string q = Engine.Clean(raw); word = Engine.IsWord(q, raw); cur = word ? q : raw; Engine.Stop(); Busy(false); body.Children.Clear(); PaintStar(); void Re(string s) => Query(s, at);
            if (word) { var v = Ui.Entry(q, true, Re); if (v != null) body.Children.Add(v); else { body.Children.Add(Ui.Sel(q, (Store.Font + 1) * 1.5, "Text", Engine.IsZh(q) ? "Zh" : "EnD", 1.25)); MainWindow.Missing(body, q, 0, true, Re, Busy); } }
            else {
                Busy(true); if (sheet == null) sheet = new Sheet(); sheet.Start(Store.Font + 1, false, Engine.IsZh(raw)); body.Children.Add(sheet);
                Engine.Translate(raw, 0, null, (pa, s, d, k) => sheet.Add(pa, s, d, k), r => { Busy(false); if (r < 0) { body.Children.Add(Ui.Txt("还没有翻译模型，请在主窗口的“设置”中下载。查词不受影响。", 13, "Dim")); return; } if (r > 0) for (int i = 0; i < sheet.Count; i++) if (sheet.Note(i) != null) body.Children.Add(Ui.Txt(sheet.Note(i), 12, "Warn").At(0, 2, 0, 6)); var ts = Engine.Scan(raw); if (r > 0 && ts.Count > 0) { body.Children.Add(Ui.Rule(2, 12)); body.Children.Add(Ui.Terms(ts.Take(6).ToList(), Store.Font - 1, true, Re)); } });
            }
            Open(p);
        }
    }
}
