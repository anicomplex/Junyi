using System; using System.Collections.Generic; using System.Linq; using System.Runtime.InteropServices; using System.Windows; using System.Windows.Controls; using System.Windows.Input; using System.Windows.Media;
namespace Myco {
    /// <summary>全局快捷键。用一个整数表示：修饰键（1 Alt，2 Ctrl，4 Shift，8 Win）× 256 + 虚拟键码；0 表示不用</summary>
    static class HotKey {
        public const int Default = 3 << 8 | 'D';
        /// <summary>4.3 及以前只能在五个里面选，设置文件里存的是序号</summary>
        public static readonly int[] Legacy = { Default, 1 << 8 | 'Q', 6 << 8 | 'X', 0x77, 0 };
        static readonly Dictionary<int, string> Names = new Dictionary<int, string> { { 8, "退格" }, { 9, "Tab" }, { 13, "Enter" }, { 0x13, "Pause" }, { 0x1B, "Esc" }, { 0x20, "空格" }, { 0x21, "PgUp" }, { 0x22, "PgDn" }, { 0x23, "End" }, { 0x24, "Home" }, { 0x25, "←" }, { 0x26, "↑" }, { 0x27, "→" }, { 0x28, "↓" }, { 0x2C, "PrtSc" }, { 0x2D, "Insert" }, { 0x2E, "Delete" }, { 0x5D, "菜单键" }, { 0x6A, "小键盘 *" }, { 0x6B, "小键盘 +" }, { 0x6D, "小键盘 -" }, { 0x6E, "小键盘 ." }, { 0x6F, "小键盘 /" }, { 0x91, "ScrLk" }, { 0xBA, ";" }, { 0xBB, "=" }, { 0xBC, "," }, { 0xBD, "-" }, { 0xBE, "." }, { 0xBF, "/" }, { 0xC0, "`" }, { 0xDB, "[" }, { 0xDC, "\\" }, { 0xDD, "]" }, { 0xDE, "'" } };
        static string Key(int vk) => vk >= '0' && vk <= '9' || vk >= 'A' && vk <= 'Z' ? ((char)vk).ToString() : vk >= 0x70 && vk <= 0x87 ? "F" + (vk - 0x6F) : vk >= 0x60 && vk <= 0x69 ? "小键盘 " + (vk - 0x60) : Names.TryGetValue(vk, out var s) ? s : null;
        public static List<string> Caps(int k) { var r = new List<string>(); int m = k >> 8; if ((m & 8) != 0) r.Add("Win"); if ((m & 2) != 0) r.Add("Ctrl"); if ((m & 1) != 0) r.Add("Alt"); if ((m & 4) != 0) r.Add("Shift"); if ((k & 255) != 0) r.Add(Key(k & 255) ?? "?"); return r; }
        public static string Name(int k, string gap = "+") => k == 0 ? "未设置" : string.Join(gap, Caps(k));

        // 系统自己要用的，占用后会失灵或根本收不到
        static readonly Dictionary<string, string> Sys = new Dictionary<string, string> { { "Alt+Tab", "切换窗口" }, { "Alt+Shift+Tab", "切换窗口" }, { "Ctrl+Alt+Tab", "切换窗口" }, { "Alt+Esc", "切换窗口" }, { "Alt+Shift+Esc", "切换窗口" }, { "Ctrl+Esc", "打开开始菜单" }, { "Ctrl+Shift+Esc", "打开任务管理器" }, { "Alt+F4", "关闭窗口" }, { "Alt+空格", "打开窗口菜单" }, { "Ctrl+Alt+Delete", "打开安全选项" }, { "Ctrl+空格", "切换输入法" }, { "Shift+空格", "切换全角和半角" } };
        // 设成全局快捷键后，这些操作在所有程序里都会失效
        static readonly Dictionary<string, string> Common = new Dictionary<string, string> { { "Ctrl+A", "全选" }, { "Ctrl+B", "加粗" }, { "Ctrl+F", "查找" }, { "Ctrl+H", "替换" }, { "Ctrl+I", "斜体" }, { "Ctrl+N", "新建" }, { "Ctrl+O", "打开" }, { "Ctrl+P", "打印" }, { "Ctrl+S", "保存" }, { "Ctrl+T", "新建标签页" }, { "Ctrl+U", "下划线" }, { "Ctrl+V", "粘贴" }, { "Ctrl+W", "关闭标签页" }, { "Ctrl+X", "剪切" }, { "Ctrl+Y", "重做" }, { "Ctrl+Z", "撤销" }, { "Ctrl+.", "切换中英文标点" }, { "Ctrl+Insert", "复制" }, { "Shift+Insert", "粘贴" }, { "Ctrl+Home", "跳到开头" }, { "Ctrl+End", "跳到末尾" }, { "Ctrl+←", "按词移动光标" }, { "Ctrl+→", "按词移动光标" }, { "Ctrl+Tab", "切换标签页" }, { "Alt+←", "后退" }, { "Alt+→", "前进" }, { "Ctrl+Shift+T", "恢复关闭的标签页" }, { "Ctrl+Shift+N", "新建文件夹" }, { "Ctrl+Shift+V", "粘贴为纯文本" }, { "Ctrl+Shift+S", "另存为" }, { "F1", "帮助" }, { "F2", "重命名" }, { "F3", "查找下一个" }, { "F4", "重复上一步" }, { "F5", "刷新" }, { "F11", "全屏" }, { "Shift+F10", "右键菜单" } };
        // 常用软件的默认全局快捷键。软件没开着时系统查不出占用，只能靠这张表提醒
        static readonly Dictionary<string, string> Apps = new Dictionary<string, string> { { "Alt+A", "微信截图" }, { "Ctrl+Alt+W", "打开微信" }, { "Ctrl+Alt+A", "QQ 截图" }, { "Ctrl+Alt+Z", "打开 QQ 消息" } };
        /// <summary>检查一个组合。返回 0 可用，1 可用但会影响别的操作，2 不能用；why 是给用户看的说明</summary>
        public static int Check(int k, out string why) {
            why = "不使用快捷键。仍可点划词标记，或连按两次 Ctrl+C。"; if (k == 0) return 0; int m = k >> 8, vk = k & 255; string n = Name(k), use;
            if (Key(vk) == null) { why = "这个键不能用作快捷键，请换一个。"; return 2; }
            if ((m & 8) != 0) { why = "带 Win 键的组合由系统保留，请换一个。"; return 2; }
            if (Sys.TryGetValue(n, out use)) { why = $"{n} 是系统快捷键，用来{use}，请换一个。"; return 2; }
            if (vk == 0x7B) { why = "F12 由系统保留给调试工具，请换一个。"; return 2; } if (vk == 0x2C) { why = "PrtSc 是系统的截图键，请换一个。"; return 2; }
            if ((m & 3) == 0 && !(vk >= 0x70 && vk <= 0x87 || vk == 0x13 || vk == 0x91 || vk == 0x2D && m == 4)) { why = "单独占用这个键会影响打字，请加上 Ctrl 或 Alt。"; return 2; }
            if (n == "Ctrl+C") { why = "菌译取词时要用到 Ctrl+C，请换一个。"; return 2; }
            if (!App.Me.Free(k)) { why = $"冲突：{n} 已被其他程序占用，菌译收不到。请换一个，或先退出那个程序。"; return 2; }
            if (Common.TryGetValue(n, out use)) { why = $"可以用，但很多程序用 {n} 来{use}。设为快捷键后，在那些程序里按下也会变成翻译。"; return 1; }
            if (Apps.TryGetValue(n, out use)) { why = $"现在可以用，但它是“{use}”的默认快捷键，那个软件打开后可能冲突。"; return 1; }
            if (m == 2 && vk >= 'A' && vk <= 'Z') { why = "可以用，但不少程序用 Ctrl 加字母作自己的快捷键，建议再加上 Alt 或 Shift。"; return 1; }
            why = "没有发现冲突，可以使用。"; return 0;
        }
        /// <summary>把组合画成一排键帽</summary>
        public static StackPanel Draw(int k, bool big) {
            var p = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center }; foreach (var s in Caps(k)) {
                var t = Ui.Txt(s, big ? 17 : 12.5); t.HorizontalAlignment = HorizontalAlignment.Center; t.VerticalAlignment = VerticalAlignment.Center; t.TextWrapping = TextWrapping.NoWrap;
                p.Children.Add(new Border { Child = t, MinWidth = big ? 46 : 27, Height = big ? 44 : 27, Padding = new Thickness(big ? 14 : 8, 0, big ? 14 : 8, big ? 2 : 1), Margin = new Thickness(p.Children.Count == 0 ? 0 : big ? 9 : 5, 0, 0, 0), CornerRadius = new CornerRadius(big ? 7 : 5), BorderThickness = new Thickness(1, 1, 1, big ? 3 : 2) }.Bind(Border.BorderBrushProperty, "Line").Bind(Border.BackgroundProperty, "Paper"));
            } return p;
        }
    }

    /// <summary>快捷键设置。打开期间用键盘钩子录键：已被别的程序占用的组合也能录到，不会触发那个程序</summary>
    class HotKeyBox : Floating {
        delegate IntPtr Proc(int code, IntPtr w, IntPtr l);
        [DllImport("user32.dll", SetLastError = true)] static extern IntPtr SetWindowsHookEx(int id, Proc f, IntPtr mod, uint thread); [DllImport("user32.dll")] static extern bool UnhookWindowsHookEx(IntPtr h); [DllImport("user32.dll")] static extern IntPtr CallNextHookEx(IntPtr h, int code, IntPtr w, IntPtr l);
        [DllImport("user32.dll")] static extern short GetAsyncKeyState(int vk); [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern IntPtr GetModuleHandle(string s);
        readonly Proc proc; IntPtr hook; readonly Border box; readonly Grid caps = new Grid { Height = 48 }; readonly TextBlock tip, note; readonly Icon mark; readonly Button save, off; readonly int now; int cur, held; bool win, taken;
        /// <summary>选定的组合；取消时为 -1</summary>
        public int Result = -1;
        public HotKeyBox(int now) : base(2, true) {
            cur = this.now = now; Width = 460; SizeToContent = SizeToContent.Height; WindowStartupLocation = WindowStartupLocation.CenterOwner; InputMethod.SetIsInputMethodEnabled(this, false); Title = "快捷键"; proc = OnKey;
            var p = new StackPanel { Margin = new Thickness(28, 24, 28, 22), Background = Brushes.Transparent }; p.Children.Add(Ui.Txt("快捷键", 21, "Text", "Zh")); p.Children.Add(Ui.Txt("在任何程序里选中文字，按下它，译文就在鼠标旁弹出。", 13, "Dim").At(0, 7, 0, 20));
            var g = new StackPanel { VerticalAlignment = VerticalAlignment.Center }; g.Children.Add(caps); tip = Ui.Txt("", 12, "Faint").At(0, 13); tip.HorizontalAlignment = HorizontalAlignment.Center; g.Children.Add(tip);
            box = new Border { Child = g, Height = 128, CornerRadius = new CornerRadius(8), BorderThickness = new Thickness(1), Focusable = true, FocusVisualStyle = null }.Bind(Border.BackgroundProperty, "Bg").Bind(Border.BorderBrushProperty, "Accent"); System.Windows.Automation.AutomationProperties.SetName(box, "按下新的组合键"); box.MouseLeftButtonDown += (s, e) => { box.Focus(); e.Handled = true; }; p.Children.Add(box);
            var n = new DockPanel { Margin = new Thickness(1, 15, 0, 0), MinHeight = 42 }; mark = new Icon { Size = 15, Margin = new Thickness(0, 2, 10, 0), VerticalAlignment = VerticalAlignment.Top }; DockPanel.SetDock(mark, Dock.Left); n.Children.Add(mark); note = Ui.Txt("", 13); note.LineHeight = 20; n.Children.Add(note); p.Children.Add(n);
            var bar = new DockPanel { Margin = new Thickness(0, 16, 0, 0), LastChildFill = false }; void Put(Button b, Dock d, double l, double r) { b.Margin = new Thickness(l, 0, r, 0); b.VerticalAlignment = VerticalAlignment.Center; DockPanel.SetDock(b, d); bar.Children.Add(b); }
            Put(Ui.Btn("恢复默认", () => Try(HotKey.Default)), Dock.Left, 0, 8); Put(off = Ui.Btn("不使用", () => Try(0)), Dock.Left, 0, 0); save = Ui.Btn("保存", Save, "Primary"); save.IsDefault = true; Put(save, Dock.Right, 8, 0); var no = Ui.Btn("取消", Close); no.IsCancel = true; Put(no, Dock.Right, 0, 0); p.Children.Add(bar); Content = Frame(p);
            p.MouseLeftButtonDown += (s, e) => { if (e.ButtonState == MouseButtonState.Pressed) try { DragMove(); } catch (InvalidOperationException) { } };
            Loaded += (s, e) => { box.Focus(); Judge(); }; Activated += (s, e) => { if (hook == IntPtr.Zero) hook = SetWindowsHookEx(13, proc, GetModuleHandle(null), 0); }; Deactivated += (s, e) => Unhook(); Closed += (s, e) => Unhook();
            PreviewKeyDown += (s, e) => { var k = e.Key == Key.System ? e.SystemKey : e.Key; int vk = KeyInterop.VirtualKeyFromKey(k); if (hook == IntPtr.Zero && Bit(vk) == 0 && Take(Mods(), vk)) e.Handled = true; if (e.Key == Key.System) e.Handled = true; }; PreviewKeyUp += (s, e) => { if (e.Key == Key.System) e.Handled = true; };   // 单按 Alt 不进入窗口菜单
        }
        void Unhook() { if (hook != IntPtr.Zero) UnhookWindowsHookEx(hook); hook = IntPtr.Zero; win = false; if (held != 0) { held = 0; Paint(cur); } }
        static int Bit(int vk) => vk == 0x12 || vk == 0xA4 || vk == 0xA5 ? 1 : vk == 0x11 || vk == 0xA2 || vk == 0xA3 ? 2 : vk == 0x10 || vk == 0xA0 || vk == 0xA1 ? 4 : vk == 0x5B || vk == 0x5C ? 8 : 0;
        int Mods() { int m = win ? 8 : 0; if (GetAsyncKeyState(0x12) < 0) m |= 1; if (GetAsyncKeyState(0x11) < 0) m |= 2; if (GetAsyncKeyState(0x10) < 0) m |= 4; return m; }
        IntPtr OnKey(int code, IntPtr w, IntPtr l) {
            if (code >= 0 && IsActive) {
                int vk = Marshal.ReadInt32(l), b = Bit(vk); bool down = ((int)w & 1) == 0;                        // 0x100、0x104 按下，0x101、0x105 松开
                if (b != 0) { if (b == 8) win = down; int m = down ? Mods() | b : Mods() & ~b; if (down) taken = false; if (m != held && !taken) { held = m; Dispatcher.BeginInvoke(new Action(() => Paint(held != 0 ? held << 8 : cur))); } if (b == 8) return new IntPtr(1); }
                else if (down && Take(Mods(), vk)) return new IntPtr(1);
            }
            return CallNextHookEx(hook, code, w, l);
        }
        /// <summary>收下一次按键。不带修饰键的 Tab、Enter、Esc 留给窗口自己用，焦点在按钮上时空格也是</summary>
        bool Take(int m, int vk) { if ((m & 11) == 0 && (vk == 9 || vk == 13 || vk == 27 || vk == 32 && !box.IsKeyboardFocused)) return false; int k = m << 8 | vk & 255; held = 0; if (taken && k == cur) return true; taken = true; cur = k; Dispatcher.BeginInvoke(new Action(() => Try(k))); return true; }      // taken：录到之后，陆续松开修饰键不再改动画面
        void Try(int k) { cur = k; Judge(); box.Focus(); }
        void Judge() {
            int lv = HotKey.Check(cur, out string why); Paint(cur); note.Text = lv == 0 && cur != 0 && cur == now ? "正在使用，没有发现冲突。" : why; save.IsEnabled = lv < 2; save.Opacity = lv < 2 ? 1 : .4; off.IsEnabled = cur != 0; off.Opacity = cur != 0 ? 1 : .4; string ink = lv == 0 ? "Accent" : "Warn"; mark.Data = Ui.Res<Geometry>(lv == 0 ? "iCheck" : "iWarn"); mark.SetResourceReference(Myco.Icon.ForegroundProperty, ink); note.SetResourceReference(TextBlock.ForegroundProperty, lv == 0 ? "Text" : "Warn");
        }
        void Paint(int k) { bool part = k != 0 && (k & 255) == 0; note.Visibility = mark.Visibility = part ? Visibility.Hidden : Visibility.Visible; caps.Children.Clear(); if (k == 0) { var t = Ui.Txt("未设置", 19, "Faint", "Zh"); t.HorizontalAlignment = HorizontalAlignment.Center; t.VerticalAlignment = VerticalAlignment.Center; caps.Children.Add(t); } else { var p = HotKey.Draw(k, true); p.HorizontalAlignment = HorizontalAlignment.Center; caps.Children.Add(p); } tip.Text = part ? "再按一个字母、数字或功能键" : "直接按下想用的组合键"; }
        void Save() { Judge(); if (!save.IsEnabled) return; Result = cur; Close(); }
    }
}
