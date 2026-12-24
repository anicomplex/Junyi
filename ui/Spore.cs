using System; using System.Diagnostics; using System.Threading.Tasks; using System.Windows; using System.Windows.Controls; using System.Windows.Media; using System.Windows.Media.Animation; using System.Windows.Media.Imaging; using System.Windows.Threading;
namespace Myco {
    /// <summary>首页的孢子印，像菌丝一样缓缓流动。图像在后台线程逐帧计算；只在看得见、窗口在前台时才动，停和起都是渐变的</summary>
    class Spore : Image {
        const double Beat = 50;                                                    // 两帧间隔（毫秒）。动作很慢，每帧移动不到半个像素，20 帧已经连贯；没有显卡加速时（远程桌面、虚拟机）减半
        struct Look { public uint Seed; public int Px; public uint Rgb; }
        Look want, have; IntPtr print; uint[] buf; WriteableBitmap map; bool busy, live; double phase, speed; readonly Stopwatch clock = new Stopwatch(); readonly DispatcherTimer beat = new DispatcherTimer(DispatcherPriority.Background) { Interval = TimeSpan.FromMilliseconds(Beat) }; Window win;
        public Spore() {
            Stretch = Stretch.Fill; IsHitTestVisible = false; RenderOptions.SetBitmapScalingMode(this, BitmapScalingMode.Linear); beat.Tick += (s, e) => Next(); IsVisibleChanged += (s, e) => { if (IsVisible) Wake(); else Rest(); };
            Loaded += (s, e) => { if (win != null) return; win = Window.GetWindow(this); win.Activated += (a, b) => Wake(); win.StateChanged += (a, b) => { if (win.WindowState == WindowState.Minimized) Rest(); else Wake(); }; Wake(); };
        }
        /// <summary>可以开始动了。启动阶段先显示静止的图，把处理器留给词典和模型</summary>
        public void Live() { live = true; Wake(); }
        public void Show(uint seed, int px, Color c) { want = new Look { Seed = seed, Px = px, Rgb = (uint)(c.R << 16 | c.G << 8 | c.B) }; Next(); }
        bool Seen => live && IsVisible && win != null && win.WindowState != WindowState.Minimized; bool Moving => Seen && win.IsActive && SystemParameters.ClientAreaAnimation;   // 系统关闭了动画效果时保持静止
        void Wake() { beat.Interval = TimeSpan.FromMilliseconds(RenderCapability.Tier >> 16 == 0 ? 2 * Beat : Beat); if (!Moving || beat.IsEnabled) return; clock.Restart(); beat.Start(); }
        void Rest() { beat.Stop(); speed = 0; }
        void Next() {
            if (busy || want.Px == 0) return; var w = want; bool fresh = w.Seed != have.Seed || w.Px != have.Px, all = fresh || w.Rgb != have.Rgb;
            if (beat.IsEnabled) {
                double dt = Math.Min(.1, clock.Elapsed.TotalSeconds); clock.Restart(); if (!Seen) Rest(); speed += ((Moving ? 1 : 0) - speed) * (1 - Math.Exp(-dt / .7)); phase += dt * speed; if (!Moving && speed < .02) Rest();
            } else if (!all) return;
            // 只重画菌褶所在、窗口里看得见的部分
            int n = w.Px, a = (int)(n * .07), b = n - a, y0 = a, y1 = b; if (!all && Parent is FrameworkElement p && ActualHeight > 0) { double k = n / ActualHeight; y0 = Math.Max(a, (int)(-Margin.Top * k)); y1 = Math.Min(b, (int)Math.Ceiling((p.ActualHeight - Margin.Top) * k)); if (y1 <= y0) return; }
            busy = true; double t = phase; IntPtr old = IntPtr.Zero;
            Task.Run(() => { if (fresh) { old = print; print = Engine.spore_new(w.Seed, n); buf = new uint[n * n]; } Engine.spore_draw(print, t, w.Rgb, all ? 1 : 0, all ? 0 : y0, all ? n : y1, buf); if (old != IntPtr.Zero) Engine.spore_free(old); })
            .ContinueWith(r => {
                busy = false; if (r.IsFaulted) { Rest(); want.Px = 0; return; } have = w; bool first = map == null;
                if (fresh) map = new WriteableBitmap(n, n, 96, 96, PixelFormats.Pbgra32, null); var rc = all ? new Int32Rect(0, 0, n, n) : new Int32Rect(a, y0, b - a, y1 - y0); map.WritePixels(rc, buf, n * 4, rc.X, rc.Y); if (fresh) Source = map;
                if (first) BeginAnimation(OpacityProperty, new DoubleAnimation(0, 1, TimeSpan.FromMilliseconds(420))); if (!want.Equals(have)) Next();
            }, TaskScheduler.FromCurrentSynchronizationContext());
        }
    }
}
