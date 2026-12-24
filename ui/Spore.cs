using System; using System.Diagnostics; using System.Threading.Tasks; using System.Windows; using System.Windows.Controls; using System.Windows.Interop; using System.Windows.Media; using System.Windows.Media.Animation; using System.Windows.Media.Imaging; using System.Windows.Threading;
namespace Myco {
    /// <summary>首页的孢子印：平时像菌丝一样缓缓摆动，鼠标划过时被带动、分开，再慢慢荡回来。图像在后台线程逐帧计算；看不见时（离开首页、最小化、被别的窗口挡住）停下</summary>
    class Spore : Image {
        struct Look { public uint Seed; public int Px; public uint Rgb; }
        Look want, have; IntPtr print; uint[] buf; WriteableBitmap map; bool busy, live, held; double phase, speed; Point last; readonly Stopwatch clock = new Stopwatch(); Window win; IntPtr hwnd;
        readonly DispatcherTimer beat = new DispatcherTimer(DispatcherPriority.Background), watch = new DispatcherTimer(DispatcherPriority.Background) { Interval = TimeSpan.FromMilliseconds(400) };
        public Spore() {
            Stretch = Stretch.Fill; IsHitTestVisible = false; RenderOptions.SetBitmapScalingMode(this, BitmapScalingMode.Linear); beat.Tick += (s, e) => Next(); watch.Tick += (s, e) => Check(); IsVisibleChanged += (s, e) => Check();
            Loaded += (s, e) => { if (win != null) return; win = Window.GetWindow(this); hwnd = new WindowInteropHelper(win).Handle; win.Activated += (a, b) => Check(); win.StateChanged += (a, b) => Check(); Check(); };
        }
        /// <summary>可以开始动了。启动阶段先显示静止的图，把处理器留给词典和模型</summary>
        public void Live() { live = true; Check(); }
        public void Show(uint seed, int px, Color c) { want = new Look { Seed = seed, Px = px, Rgb = (uint)(c.R << 16 | c.G << 8 | c.B) }; Next(); }
        /// <summary>决定动还是停。每 0.4 秒看一次有没有被别的窗口全部挡住</summary>
        public void Check() {
            bool on = live && IsVisible && win != null && win.WindowState != WindowState.Minimized; if (on != watch.IsEnabled) if (on) watch.Start(); else watch.Stop();
            on = on && Store.Flow && Uncovered(); if (on == beat.IsEnabled) return;
            if (on) { beat.Interval = TimeSpan.FromMilliseconds(RenderCapability.Tier >> 16 == 0 ? 60 : 30); clock.Restart(); held = false; beat.Start(); } else { beat.Stop(); speed = 0; }      // 约每秒 30 帧；没有显卡加速时（远程桌面、虚拟机）减半
        }
        bool Uncovered() {
            if (win.IsActive) return true; if (!(Parent is FrameworkElement p) || PresentationSource.FromVisual(p) == null) return false;
            for (int i = 1; i < 6; i++) for (int j = 1; j < 6; j++) { var q = p.PointToScreen(new Point(p.ActualWidth * i / 6, p.ActualHeight * j / 6)); if (Native.TopAt(new Native.POINT { X = (int)q.X, Y = (int)q.Y }) == hwnd) return true; } return false;
        }
        /// <summary>鼠标在图上的位置（以图宽为 1）和这一帧里的移动量。直接向系统要，标题栏区域也能感应到</summary>
        Vector Mouse(out Point at) {
            at = last; if (PresentationSource.FromVisual(this) == null || ActualWidth < 1 || !Native.GetCursorPos(out var c) || Native.TopAt(c) != hwnd) { held = false; return new Vector(); }
            var q = PointFromScreen(new Point(c.X, c.Y)); at = new Point(q.X / ActualWidth, q.Y / ActualHeight); var d = at - last; last = at; if (!held) { held = true; return new Vector(); } return d.Length > .6 ? new Vector() : d;
        }
        void Next() {
            if (busy || want.Px == 0) return; var w = want; bool fresh = w.Seed != have.Seed || w.Px != have.Px, all = fresh || w.Rgb != have.Rgb; double dt = 0; Point at = last; var move = new Vector();
            if (beat.IsEnabled) { dt = Math.Min(.1, clock.Elapsed.TotalSeconds); clock.Restart(); speed += (1 - speed) * (1 - Math.Exp(-dt / .6)); phase += dt * speed; move = Mouse(out at); } else if (!all) return;
            // 只重画菌褶所在、窗口里看得见的部分
            int n = w.Px, a = (int)(n * .07), b = n - a, y0 = a, y1 = b; if (!all && Parent is FrameworkElement p && ActualHeight > 0) { double k = n / ActualHeight; y0 = Math.Max(a, (int)(-Margin.Top * k)); y1 = Math.Min(b, (int)Math.Ceiling((p.ActualHeight - Margin.Top) * k)); if (y1 <= y0) return; }
            busy = true; double t = phase; IntPtr old = IntPtr.Zero;
            Task.Run(() => { if (fresh) { old = print; print = Engine.spore_new(w.Seed, n); buf = new uint[n * n]; if (old != IntPtr.Zero) Engine.spore_free(old); } Engine.spore_step(print, t, (float)dt, (float)at.X, (float)at.Y, (float)move.X, (float)move.Y); Engine.spore_draw(print, w.Rgb, all ? 1 : 0, all ? 0 : y0, all ? n : y1, buf); })
            .ContinueWith(r => {
                busy = false; if (r.IsFaulted) { beat.Stop(); watch.Stop(); live = false; want.Px = 0; App.Log(r.Exception); return; } have = w; bool first = map == null;
                if (fresh) map = new WriteableBitmap(n, n, 96, 96, PixelFormats.Pbgra32, null); var rc = all ? new Int32Rect(0, 0, n, n) : new Int32Rect(a, y0, b - a, y1 - y0); map.WritePixels(rc, buf, n * 4, rc.X, rc.Y); if (fresh) Source = map;
                if (first) BeginAnimation(OpacityProperty, new DoubleAnimation(0, 1, TimeSpan.FromMilliseconds(420))); if (!want.Equals(have)) Next();
            }, TaskScheduler.FromCurrentSynchronizationContext());
        }
    }
}
