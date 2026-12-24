using System; using System.Collections.Generic; using System.IO; using System.IO.Compression; using System.Linq; using System.Net; using System.Reflection; using System.Security.Cryptography; using System.Threading; using System.Threading.Tasks;
namespace Myco {
    /// <summary>离线数据：从 exe 内嵌资源释放；缺少翻译模型时可联网下载（下载后校验 SHA-256）</summary>
    static class Data {
        public class Item { public string Name, Sha, Url; public long Size, Gz; }
        const string B = "https://storage.googleapis.com/moz-fx-translations-data--303e-prod-translations-data/models/", E = B + "en-zh/llmaat_finetune10M_qe8_f2_ByQcSxGXQRqGi-UTxYE43g/exported/", Z = B + "zh-en/cjk_retrain_base-memory_cNY_yaJCStGwnTeXgW8A5w/exported/";
        public static readonly Item[] Models = {
            new Item { Name = "enzh.model", Size = 43849787, Gz = 33375922, Sha = "4e5accc141373565ddc8fa1565bceaa8d0c3482a82cab8131c719ebcc6c2157c", Url = E + "model.enzh.intgemm.alphas.bin.gz" },
            new Item { Name = "enzh.src.spm", Size = 806952, Gz = 407784, Sha = "bd9b65504acc6d9726dd281f7defc2adb7c2c22d0688fe2f84697de25197c8c5", Url = E + "srcvocab.enzh.spm.gz" },
            new Item { Name = "enzh.trg.spm", Size = 772004, Gz = 425748, Sha = "aded6993c36e440284d11cec3f6b8aef9c0e43188a772d80be342a713adf223d", Url = E + "trgvocab.enzh.spm.gz" },
            new Item { Name = "zhen.model", Size = 43977787, Gz = 32726806, Sha = "5cd149601802fc8a18124a1c1306144dbbedc058630c4ddb2d53aa76fa9c7c06", Url = Z + "model.zhen.intgemm.alphas.bin.gz" },
            new Item { Name = "zhen.src.spm", Size = 1359697, Gz = 738862, Sha = "dff594318ab7d8b7b60b844ab98ebe6b932ae8045fab15235404c787715965b3", Url = Z + "vocab.zhen.spm.gz" } };
        static string P(string n) => Path.Combine(Store.DataDir, n);
        static bool Has(Item i) { var f = new FileInfo(P(i.Name)); return f.Exists && f.Length == i.Size; }
        /// <summary>随完整版提供的高精度模型</summary>
        public static bool Big => Len(P("enzh4.model")) == 244204608 && Len(P("zhen4.model")) == 244332608;
        public static bool ModelsOk => Big || Models.All(Has);
        public static long MissingBytes => Models.Where(i => !Has(i)).Sum(i => i.Gz);

        // 释放内嵌资源，只在首次运行或升级后写盘。分两步：引擎和字体很小，窗口出现前就绪；词典和模型在窗口出现后释放
        static List<string> small, large; static string ver; static string Stamp => P("version.txt"); static string Out(string n) => P(n.Substring(8, n.Length - 11));
        public static bool Fresh => large.Count > 0;
        public static void ExtractSmall() {
            var a = Assembly.GetExecutingAssembly(); var all = a.GetManifestResourceNames().Where(n => n.StartsWith("payload/")).Select(n => { using (var s = a.GetManifestResourceStream(n)) { var h = new byte[64]; if (s.Length > 72) { s.Seek(-64, SeekOrigin.End); s.Read(h, 0, 64); } return new { n, s.Length, Id = n + " " + s.Length + " " + Convert.ToBase64String(h) }; } }).ToList();
            ver = string.Join("\n", all.Select(x => x.Id)); bool same = Store.Read(Stamp).Replace("\r", "") == ver; var need = all.Where(x => !same || !File.Exists(Out(x.n))).ToList();
            small = need.Where(x => x.Length < 3 << 20).Select(x => x.n).ToList(); large = need.Where(x => x.Length >= 3 << 20).Select(x => x.n).ToList();
            foreach (var n in small) One(n, null); if (large.Count == 0 && small.Count > 0) File.WriteAllText(Stamp, ver);
            string dll = P("myco_engine.dll"); if (Native.LoadLibrary(dll) == IntPtr.Zero) throw new Exception("无法加载翻译引擎：" + dll + "（错误 " + System.Runtime.InteropServices.Marshal.GetLastWin32Error() + "）。可能被安全软件拦截，请将本程序加入信任。");
        }
        /// <summary>progress: 0..1，在后台线程回调</summary>
        public static void ExtractLarge(Action<double> progress) {
            if (large.Count == 0) return; var a = Assembly.GetExecutingAssembly(); double total = large.Sum(n => { using (var s = a.GetManifestResourceStream(n)) return (double)s.Length; }); var pos = new long[large.Count];
            Parallel.For(0, large.Count, i => One(large[i], p => { pos[i] = p; progress(Math.Min(1, pos.Sum() / total)); })); File.WriteAllText(Stamp, ver); large.Clear();
        }
        static void One(string n, Action<long> progress) {
            string to = Out(n), t = to + ".tmp"; var buf = new byte[1 << 18]; int k;
            using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream(n)) using (var z = new GZipStream(s, CompressionMode.Decompress, true)) using (var o = File.Create(t)) while ((k = z.Read(buf, 0, buf.Length)) > 0) { o.Write(buf, 0, k); progress?.Invoke(s.Position); }
            Swap(t, to);
        }
        static void Swap(string t, string to) { try { if (File.Exists(to)) File.Delete(to); } catch { File.Delete(t); if (File.Exists(to)) return; throw; } File.Move(t, to); }

        /// <summary>下载缺少的模型：断点续传，断线自动重试。成功返回 null，否则返回错误说明</summary>
        public static Task<string> Download(Action<double> progress, CancellationToken ct) => Task.Run(() => {
            try {
                ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12; double total = Math.Max(1, MissingBytes), done = 0;
                foreach (var i in Models.Where(x => !Has(x)).ToList()) {
                    string part = P(i.Name + ".part"), tmp = P(i.Name + ".tmp"); long prev = -1; int fails = 0;
                    while (Len(part) != i.Gz) {
                        if (Len(part) > i.Gz) File.Delete(part);
                        try { Fetch(i, part, n => progress((done + n) / total), ct); }
                        catch (Exception) when (!ct.IsCancellationRequested) { long now = Len(part); fails = now > prev ? 1 : fails + 1; prev = now; if (fails >= 4) throw; }   // 有进展就继续，连续 4 次毫无进展才放弃
                        if (Len(part) != i.Gz && ct.WaitHandle.WaitOne(1500)) ct.ThrowIfCancellationRequested();
                    }
                    if (!Unpack(part, tmp, i.Sha)) { File.Delete(part); File.Delete(tmp); return "下载的文件校验失败，请重试"; }
                    File.Delete(part); Swap(tmp, P(i.Name)); done += i.Gz;
                }
                return (string)null;
            } catch (Exception e) { return ct.IsCancellationRequested ? "已暂停，下次从断点继续" : "下载中断，可稍后继续：" + e.Message; }
        });
        static long Len(string p) { var f = new FileInfo(p); return f.Exists ? f.Length : 0; }
        static void Fetch(Item i, string part, Action<long> progress, CancellationToken ct) {
            long at = Len(part); var r = (HttpWebRequest)WebRequest.Create(i.Url); r.Timeout = 20000; r.ReadWriteTimeout = 30000; r.UserAgent = "MycoTrans/4.3.1"; if (at > 0) r.AddRange(at); var buf = new byte[1 << 16];
            using (ct.Register(r.Abort)) using (var w = (HttpWebResponse)r.GetResponse()) {
                if (w.StatusCode != HttpStatusCode.PartialContent) at = 0; long left = i.Gz - at;
                if (w.ContentLength >= 0 && w.ContentLength != left) throw new IOException("服务器返回的内容不正确（可能需要先登录校园网）");
                using (var s = w.GetResponseStream()) using (var o = new FileStream(part, at > 0 ? FileMode.Append : FileMode.Create)) {
                    int k; while (left > 0 && (k = s.Read(buf, 0, (int)Math.Min(buf.Length, left))) > 0) { ct.ThrowIfCancellationRequested(); o.Write(buf, 0, k); left -= k; progress(i.Gz - left); }
                }
                if (left > 0) throw new IOException("连接中断");
            }
        }
        static bool Unpack(string gz, string to, string want) {
            var buf = new byte[1 << 18];
            try {
                using (var z = new GZipStream(File.OpenRead(gz), CompressionMode.Decompress)) using (var o = File.Create(to)) using (var sha = SHA256.Create()) {
                    int k; while ((k = z.Read(buf, 0, buf.Length)) > 0) { o.Write(buf, 0, k); sha.TransformBlock(buf, 0, k, null, 0); } sha.TransformFinalBlock(buf, 0, 0);
                    return BitConverter.ToString(sha.Hash).Replace("-", "").ToLowerInvariant() == want;
                }
            } catch (InvalidDataException) { return false; }
        }
    }
}
