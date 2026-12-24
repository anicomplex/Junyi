using System; using System.Diagnostics; using System.Linq; using System.Threading; using System.Threading.Tasks; using System.Windows; using System.Windows.Controls; using System.Windows.Input; using System.Windows.Interop; using System.Windows.Media; using System.Windows.Threading; using Forms = System.Windows.Forms;
namespace Myco {
    public partial class App : Application {
        internal static App Me => (App)Current; internal static bool Quitting; internal MainWindow Win; Popup pop; Dot dot; Forms.NotifyIcon tray; ContextMenu menu; Mutex mx; IntPtr hwnd; uint mShow, mQuit, mSel, mClick; int lastCopy; string lastText; bool grabbing;
        const string RunKey = @"Software\Microsoft\Windows\CurrentVersion\Run";
        internal static bool Autostart { get { using (var k = Microsoft.Win32.Registry.CurrentUser.OpenSubKey(RunKey)) return k?.GetValue("MycoTrans") != null; } set { using (var k = Microsoft.Win32.Registry.CurrentUser.CreateSubKey(RunKey)) if (value) k.SetValue("MycoTrans", "\"" + Process.GetCurrentProcess().MainModule.FileName + "\" --tray"); else k.DeleteValue("MycoTrans", false); } }
        protected override async void OnStartup(StartupEventArgs e) {
            base.OnStartup(e); mShow = Native.RegisterWindowMessage("MycoTrans.Show"); mQuit = Native.RegisterWindowMessage("MycoTrans.Quit"); mx = new Mutex(true, "MycoTrans.SingleInstance", out bool first); bool over = !first && Replace(); if (!first && !over) { Native.AllowSetForegroundWindow(-1); Native.PostMessage(new IntPtr(0xFFFF), mShow, IntPtr.Zero, IntPtr.Zero); Quitting = true; Shutdown(); return; }
            DispatcherUnhandledException += (s, x) => { x.Handled = true; Log(x.Exception); if ((x.Exception as ArgumentException)?.ParamName != "characterHit") Win?.Say("出错了：" + x.Exception.Message); };
            try {
                bool quiet = e.Args.Contains("--tray"); if (over && Autostart) Autostart = true; Store.Load(); Data.ExtractSmall(); Ui.ApplyTheme(); Ui.LoadFonts(); Trace("数据检查");
                var bg = Task.Run(() => { Data.ExtractLarge(p => { int t = Environment.TickCount; if (p < 1 && t - tick < 60) return; tick = t; Dispatcher.BeginInvoke(new Action(() => Win?.Progress(p))); }); Engine.Init(); Trace("引擎就绪"); });
                Win = new MainWindow(); hwnd = new WindowInteropHelper(Win).EnsureHandle(); HwndSource.FromHwnd(hwnd).AddHook(Hook); Trace("建窗口"); if (!quiet) Win.Popup(); Trace("显示");
                await Dispatcher.InvokeAsync(() => { }, DispatcherPriority.ApplicationIdle); Trace("首帧"); Background();           // 先让窗口画出来，再建托盘、弹窗、钩子
                await bg; Win.Ready(); await Task.Delay(500); Engine.Warm(); await Dispatcher.InvokeAsync(() => { Win.Warm(); Popup.Warm(); }, DispatcherPriority.ApplicationIdle); Trace("预热");
            } catch (Exception x) { Log(x); MessageBox.Show(x.Message, "菌译无法启动", MessageBoxButton.OK, MessageBoxImage.Error); Quitting = true; Shutdown(); }
        }
        /// <summary>已经在运行的是旧版时，让它退出，由新版接替；否则托盘里的旧版会一直占着，双击新版只会把旧版叫出来。返回是否已接替</summary>
        bool Replace() {
            try {
                int id = Native.Owner("菌译 MycoTrans", out var h); for (int i = 0; id == 0 && i < 30; i++) { Thread.Sleep(100); id = Native.Owner("菌译 MycoTrans", out h); }   // 它可能也刚启动，窗口还没建好
                if (id == 0) return false; using (var p = Process.GetProcessById(id)) {
                    var v = p.MainModule.FileVersionInfo; if (v.ProductName != "菌译 MycoTrans" || new Version(v.FileVersion) >= System.Reflection.Assembly.GetExecutingAssembly().GetName().Version) return false;
                    Native.PostMessage(h, mQuit, IntPtr.Zero, IntPtr.Zero); if (!p.WaitForExit(900)) { p.Kill(); p.WaitForExit(3000); }                // 4.3.1 及以前不认得退出消息，只能直接结束
                }
                try { return mx.WaitOne(3000); } catch (AbandonedMutexException) { return true; }
            } catch (Exception x) { Trace("接替旧版失败 " + x.Message); return false; }
        }
        int tick; static readonly string trace = Environment.GetEnvironmentVariable("MYCO_TRACE");
        /// <summary>设置环境变量 MYCO_TRACE=文件名 时记录启动各阶段用时</summary>
        internal static void Trace(string s) { if (trace != null) lock (trace) System.IO.File.AppendAllText(trace, $"{(DateTime.Now - Process.GetCurrentProcess().StartTime).TotalMilliseconds,6:0} {s}\r\n"); }
        static App() {                                                             // 记住启动时用到的方法，下次用多核提前编译
            try { string d = System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "MycoTransData"); if (!System.IO.Directory.Exists(d)) d = System.IO.Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "MycoTrans"); System.IO.Directory.CreateDirectory(d); System.Runtime.ProfileOptimization.SetProfileRoot(d); System.Runtime.ProfileOptimization.StartProfile("startup.jit"); } catch { }
        }
        internal static void Log(Exception x) { try { System.IO.File.AppendAllText(System.IO.Path.Combine(Store.User, "error.log"), DateTime.Now + "\r\n" + x + "\r\n\r\n"); } catch { } }
        void Background() {
            pop = new Popup(q => { Win.Popup(); Win.Go(q); }); dot = new Dot(Grab); mSel = Native.RegisterWindowMessage("MycoTrans.Sel"); mClick = Native.RegisterWindowMessage("MycoTrans.Click");
            Engine.ui_start(hwnd, pop.Handle0, dot.Handle0, mSel, mClick); Native.AddClipboardFormatListener(hwnd); SetHotkey(); Tray(); Win.Activated += (s, e) => { if (!HotOk && SetHotkey()) Win.HotkeyBack(); };   // 占用者退出后自动恢复
            Microsoft.Win32.SystemEvents.UserPreferenceChanged += (s, e) => { if (Store.Theme == 0 && Ui.SystemDark() != Ui.Dark) Dispatcher.BeginInvoke(new Action(Ui.ApplyTheme)); };
            if (!HotOk) { string m = $"快捷键 {HotKey.Name(Store.Hotkey)} 已被其他程序占用"; if (Win.IsVisible) Win.Say(m + "，请在设置中更换"); else Balloon(m, "可以在设置中换一个；划词标记和连按两次 Ctrl+C 不受影响。"); } Trace("后台部件");
        }
        void Tray() {
            using (var s = GetResourceStream(new Uri("app.ico", UriKind.Relative)).Stream) tray = new Forms.NotifyIcon { Icon = new System.Drawing.Icon(s, Forms.SystemInformation.SmallIconSize), Text = "菌译 MycoTrans", Visible = true };
            menu = new ContextMenu(); MenuItem M(string t, Action a) { var m = new MenuItem { Header = t }; m.Click += (s, e) => a(); menu.Items.Add(m); return m; }
            M("打开主窗口", Win.Popup); var ic = M("划词后显示标记", () => { Store.Icon = !Store.Icon; Store.Save(); }); var cc = M("连按两次 Ctrl+C 翻译", () => { Store.CopyCopy = !Store.CopyCopy; Store.Save(); }); M("设置", () => { Win.Popup(); Win.NavS.IsChecked = true; }); M("退出", Quit);
            tray.MouseUp += (s, e) => { if (e.Button == Forms.MouseButtons.Left) Win.Popup(); else if (e.Button == Forms.MouseButtons.Right) { ic.IsChecked = Store.Icon; cc.IsChecked = Store.CopyCopy; Native.SetForegroundWindow(hwnd); menu.Placement = System.Windows.Controls.Primitives.PlacementMode.MousePoint; menu.IsOpen = true; } };
        }
        internal void Balloon(string a, string b) => tray.ShowBalloonTip(4000, a, b, Forms.ToolTipIcon.None);
        void Quit() { Quitting = true; if (tray != null) { tray.Visible = false; tray.Dispose(); } Engine.Stop(); Environment.Exit(0); }
        /// <summary>快捷键是否生效。不使用快捷键时也算 true</summary>
        internal bool HotOk = true;
        internal bool SetHotkey() { Native.UnregisterHotKey(hwnd, 1); return HotOk = Store.Hotkey == 0 || Register(1, Store.Hotkey); }
        bool Register(int id, int k) => Native.RegisterHotKey(hwnd, id, (uint)(k >> 8) | 0x4000, (uint)(k & 255));
        /// <summary>试着登记一下再放开，看有没有别的程序占着</summary>
        internal bool Free(int k) { bool ok = Register(2, k); if (ok) Native.UnregisterHotKey(hwnd, 2); return ok; }
        /// <summary>弹出快捷键设置。期间先放开现有的快捷键，否则按下它会触发翻译。返回是否改动</summary>
        internal bool EditHotkey() { Native.UnregisterHotKey(hwnd, 1); var b = new HotKeyBox(Store.Hotkey) { Owner = Win }; b.ShowDialog(); bool set = b.Result >= 0 && b.Result != Store.Hotkey; if (set) { Store.Hotkey = b.Result; Store.Save(); } SetHotkey(); return set; }
        internal void HideDot() { if (dot != null && dot.IsVisible) dot.Hide(); }
        internal void ShowPopup(string s, Native.POINT p) => pop.Query(s, p);
        void Grab(Native.POINT p) {
            if (Native.ForegroundIsMine()) { Got(Mine(), p); return; }
            if (grabbing) return; grabbing = true; Task.Run(() => Engine.Grab()).ContinueWith(t => { grabbing = false; Got(t.IsFaulted ? "" : t.Result, p); }, TaskScheduler.FromCurrentSynchronizationContext());
        }
        /// <summary>本程序内选中的译文（输入框里的不算）</summary>
        static string Mine() => Keyboard.FocusedElement is TextBox t ? t.IsReadOnly ? t.SelectedText : "" : Keyboard.FocusedElement is Sheet r ? r.SelText : "";
        void Got(string s, Native.POINT p) { if (s.Trim() != "") pop.Query(s, p); else pop.Notice("没有取到选中的文字", "请先选中文字；若仍无效，可改为选中后连按两次 Ctrl+C。\n扫描版 PDF 和图片中的文字无法取词。", p); }
        IntPtr Hook(IntPtr h, int m, IntPtr w, IntPtr l, ref bool done) {
            uint u = (uint)m;
            if (u == mShow) Win.Popup(); else if (u == mQuit && mQuit != 0) Quit();
            else if (u == mSel && mSel != 0) { if (Store.Icon && !(Native.ForegroundIsMine() && Mine() == "")) dot.Pop(new Native.POINT { X = (int)w.ToInt64(), Y = (int)l.ToInt64() }); }
            else if (u == mClick && mClick != 0) { if (dot.IsVisible) dot.Hide(); if (!pop.Pinned && pop.IsVisible) { pop.Hide(); } }
            else if (m == 0x0312) { Native.GetCursorPos(out var p); Grab(p); done = true; }
            else if (m == 0x031D && Store.CopyCopy && Engine.ui_clip_ignored() == 0) {                                   // 连按两次 Ctrl+C
                int now = Environment.TickCount, dt = now - lastCopy; string s = Engine.ClipText();
                if (s != "" && (dt >= 100 || dt < 0)) { if (dt > 0 && dt < 700 && s == lastText) { lastCopy = 0; Native.GetCursorPos(out var p); pop.Query(s, p); } else { lastCopy = now; lastText = s; } }
            }
            return IntPtr.Zero;
        }
    }
}
