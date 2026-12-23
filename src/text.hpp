// 文本处理：语言判断、PDF 断行修复、断句、术语匹配、标点规范。可移植，UTF-8。
#pragma once
#include "pinyin.hpp"
#include <ostream>
#include "nmt.hpp"
#include "morph.hpp"
#include <array>
#include <functional>
#include <string>
#include <vector>
#include <unordered_map>

namespace text {
using std::string; using std::vector;

inline bool isAl(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
inline bool isUp(char c) { return c >= 'A' && c <= 'Z'; }
inline bool isLo(char c) { return c >= 'a' && c <= 'z'; }
inline bool isDg(char c) { return c >= '0' && c <= '9'; }
inline bool isWd(char c) { return isAl(c) || isDg(c) || (c & 0x80); }
inline char lo(char c) { return isUp(c) ? c + 32 : c; }
inline string lower(string s) { for (char& c : s) c = lo(c); return s; }
inline string trim(const string& s) {
    size_t a = 0, b = s.size(); while (a < b && (uint8_t)s[a] <= ' ') ++a; while (b > a && (uint8_t)s[b - 1] <= ' ') --b; return s.substr(a, b - a);
}
inline uint32_t cp(const string& s, size_t i, int* len = nullptr) {
    uint8_t c = s[i]; int n = nmt::Spm::u8len(c); if (i + n > s.size()) n = 1;
    if (len) *len = n;
    uint32_t r = n == 1 ? c : n == 2 ? c & 31 : n == 3 ? c & 15 : c & 7;
    for (int k = 1; k < n; ++k) r = r << 6 | (s[i + k] & 63);
    return r;
}
inline bool isCjk(uint32_t c) { return (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0x3400 && c <= 0x4DBF) || (c >= 0xF900 && c <= 0xFAFF) || (c >= 0x20000 && c < 0x32000); }
inline size_t prevCh(const string& s, size_t i) { if (!i) return 0; --i; while (i > 0 && (s[i] & 0xC0) == 0x80) --i; return i; }
inline bool has(const string& s, const char* t) { return s.find(t) != string::npos; }

inline bool isChinese(const string& s) {
    int z = 0, w = 0; bool in = false;
    for (size_t i = 0; i < s.size();) { int n; if (isCjk(cp(s, i, &n))) ++z; bool a = isAl(s[i]); if (a && !in) ++w; in = a; i += n; }
    return z > 0 && z >= w;
}
inline int cjkCount(const string& s) { int z = 0; for (size_t i = 0; i < s.size();) { int n; z += isCjk(cp(s, i, &n)); i += n; } return z; }
// 是否应按“单词/短语”查词典（而不是整句翻译）
inline bool isPhrase(const string& s) {
    if (has(s, "\n")) return false;
    int z = cjkCount(s);
    if (isChinese(s)) return z <= 8 && !has(s, "，") && !has(s, "。") && !has(s, "；");
    int w = 1; for (char c : s) if (c == ' ') ++w;
    if (w > 6 || s.size() > 80) return false;
    char e = s.empty() ? 0 : s.back();
    return e != '?' && e != '!' && !(e == '.' && w > 3) && !has(s, ", ") && !has(s, "; ");
}

// 修复从 PDF 复制的文本：连字符断词、行内换行
inline vector<string> paragraphs(const string& in) {
    vector<string> lines(1), out; for (char c : in) { if (c == '\n') lines.emplace_back(); else if (c != '\r') lines.back() += c == '\t' ? ' ' : c; }
    for (string& l : lines) for (size_t k; (k = l.find("\xC2\xAD")) != string::npos;) l.erase(k, 2);
    string cur;
    auto flush = [&] { string t = trim(cur); if (!t.empty()) out.push_back(t); cur.clear(); };
    size_t avg = 0, cnt = 0; for (auto& l : lines) if (!trim(l).empty()) avg += trim(l).size(), ++cnt; if (cnt) avg /= cnt;
    for (auto& raw : lines) {
        string l = trim(raw);
        if (l.empty()) { flush(); continue; }
        if (!cur.empty()) {
            size_t p = prevCh(cur, cur.size()); uint32_t last = cp(cur, p); char f = l[0];
            bool term = last == '.' || last == '?' || last == '!' || last == ':' || last == 0x3002 || last == 0xFF1F || last == 0xFF01 || last == 0xFF1A;
            size_t ls = cur.rfind('\n'); size_t len = ls == string::npos ? cur.size() : cur.size() - ls - 1;
            if (last == '-' && cur.size() > 1 && isLo(cur[cur.size() - 2]) && isLo(f)) cur.pop_back();
            else if (term && !isLo(f) && len < avg * 4 / 5 + 1) flush();
            else if (isCjk(last) && isCjk(cp(l, 0))) {}
            else if (last < 0x3000) cur += ' ';
        }
        cur += l;
    }
    flush(); return out;
}

// 中文里被空格断开的小数（“体积仅12. 8 M”）：不是句号
inline bool splitDecimal(const string& p, size_t k) {
    if (p[k] != '.' || !k || !isDg(p[k - 1]) || k + 2 >= p.size() || p[k + 1] != ' ' || !isDg(p[k + 2])) return false;
    size_t a = k; while (a && isDg(p[a - 1])) --a; if (!a || !(p[a - 1] & 0x80)) return false; return !(k - a == 4 && (p[a] == '1' || p[a] == '2'));
}
// “……was detected.【Result】The……”“[Methods]”：摘要小标题的开头
inline bool headAt(const string& p, size_t i) {
    size_t b; if (!p.compare(i, 3, "【")) b = i + 3; else if (p[i] == '[') b = i + 1; else return false; while (b < p.size() && p[b] == ' ') ++b;
    for (const char* w : {"Objective", "Background", "Method", "Result", "Conclusion", "Significance", "Aim", "Purpose", "OBJECTIVE", "BACKGROUND", "METHOD", "RESULT", "CONCLUSION", "目的", "方法", "结果", "结论", "背景", "意义"}) if (!p.compare(b, strlen(w), w)) { size_t e = p.find_first_of("]\xE3", b + strlen(w)); return e != string::npos && e < b + strlen(w) + 16 && (p[e] == ']' || !p.compare(e, 3, "】")); }
    return false;
}
// 断句；兼顾 et al. / Fig. / sp. / spp. / f. sp. / var. / 属名缩写 (F. graminearum)
inline vector<string> sentences(const string& p) {
    static const char* abbr[] = {"al", "av", "avg", "qav", "fig", "figs", "sp", "spp", "ssp", "subsp", "var", "cv", "cvs", "pv", "pvs", "f", "e.g", "i.e", "vs", "cf", "dr", "prof", "mr", "mrs", "ms", "no", "nos", "vol", "eq", "ref", "refs", "tab", "approx", "ca", "etc", "st", "nov", "gen", "comb", "ex", "syn", "resp", "min", "max", "temp", "conc", "suppl", "ed", "eds", "inc", "ltd", "co", "viz"};
    vector<string> r; size_t st = 0;
    auto cut = [&](size_t e) { string s = trim(p.substr(st, e - st)); if (!s.empty()) r.push_back(s); st = e; };
    for (size_t i = 0; i < p.size();) {
        int n; uint32_t c = cp(p, i, &n); size_t e = i + n;
        if (i > st + 20 && (c == 0x3010 || c == '[') && headAt(p, i)) cut(i);
        if (c == 0x3002 || c == 0xFF01 || c == 0xFF1F || c == 0xFF1B) {
            while (e < p.size()) { int m; uint32_t d = cp(p, e, &m); if (d == 0x201D || d == 0xFF09 || d == 0x300D || d == 0x3002) e += m; else break; }
            cut(e);
        } else if ((c == '.' || c == '?' || c == '!')) {
            while (e < p.size() && (p[e] == ')' || p[e] == '"' || p[e] == '\'' || p[e] == ']')) ++e;
            uint32_t pc = i ? cp(p, prevCh(p, i)) : 0;
            if (c == '.' && e == i + 1 && e < p.size() && (isCjk(pc) || pc == '%' || pc == ')' || pc == 0xFF09 || pc == 0x201D || (isCjk(cp(p, e)) && pc != ' '))) {   // 中文论文常用半角句点
                size_t q = e; while (q < p.size() && p[q] == ' ') ++q; if (q < p.size() && (isCjk(pc) || isCjk(cp(p, q)))) { cut(e); i = e; continue; }
            }
            if (e < p.size() && p[e] == ' ') {
                size_t q = e; while (q < p.size() && p[q] == ' ') ++q;
                bool ok = q < p.size() && !isLo(p[q]) && p[q] != ',' && p[q] != ';' && p[q] != ')' && !splitDecimal(p, i);
                if (ok && c == '.') {
                    size_t b = i; while (b > st && (isAl(p[b - 1]) || p[b - 1] == '.')) --b;
                    string w = lower(p.substr(b, i - b));
                    if (w.size() == 1 && b < i && isUp(p[b]) && !(b && p[b - 1] == '-') && p[q] != '[') ok = false;                     // 人名、属名缩写
                    for (auto a : abbr) if (w == a) { ok = (w == "etc" || w == "al" || w == "spp" || w == "nov" || w == "no" || w == "min" || w == "max") && isUp(p[q]) && w != "no"; break; }
                }
                if (ok && c == '.' && i >= 2 && isLo(p[i - 1]) && isUp(p[i - 2]) && (i == 2 || !isAl(p[i - 3])) && q + 1 < p.size() && isUp(p[q]) && isUp(p[q + 1])) ok = false;      // 基因名 “Bc. ACTIN”
                if (ok) cut(e);
            }
        }
        i = e;
    }
    cut(p.size());
    // 过长的句子在分号/逗号处再切
    vector<string> o;
    for (auto& s : r) {
        string x = s;
        while (true) {
            bool zh = isChinese(x); size_t lim = 560; if (zh) { size_t e = 0, k = 0; for (lim = 0; lim < x.size() && e <= 360;) { int n; e += isCjk(cp(x, lim, &n)) ? 3 : (k++ % 3 == 0); lim += n; } if (e <= 360) lim = x.size(); }      // 中文按字数算，夹杂的学名、编号折算
            if (x.size() <= lim) break;
            size_t best = string::npos; double bs = 1e9; int dep = 0;
            for (size_t i = 0; i + 60 < x.size() && i < lim;) {
                int n; uint32_t c = cp(x, i, &n); dep += c == '(' || c == 0xFF08; dep -= (c == ')' || c == 0xFF09) && dep; double pen = i < 60 || (dep && zh) ? -1 : c == ';' || c == 0xFF1B ? 0 : c == 0xFF0C || (c == ',' && i + 1 < x.size() && (x[i + 1] == ' ' || (x[i + 1] & 0x80))) ? 120 : -1;
                if (pen >= 0) { double d = std::fabs((double)i - lim * 0.6) + pen; if (d < bs) bs = d, best = i + n; }
                i += n;
            }
            if (best == string::npos && zh && x.size() < lim + 200) break;
            if (best == string::npos) { size_t k = x.rfind(' ', lim); if (k == string::npos || k < 60) { k = lim; while (k && (x[k] & 0xC0) == 0x80) --k; } best = k; }
            o.push_back(trim(x.substr(0, best))); x = trim(x.substr(best));
        }
        if (!x.empty()) o.push_back(x);
    }
    return o;
}

// 中文译文标点规范：半角 → 全角
inline string fixZh(const string& s) {
    string r; size_t n = s.size(); vector<bool> full;
    auto cjkPrev = [&] { if (r.empty()) return false; uint32_t c = cp(r, prevCh(r, r.size())); return isCjk(c) || c == 0xFF09 || c == 0x201D || c == 0x300B; };
    bool zh = cjkCount(s) > 0;
    for (size_t i = 0; i < n; ++i) {
        char c = s[i], nx = i + 1 < n ? s[i + 1] : 0, pv = i ? s[i - 1] : 0;
        const char* f = nullptr; bool nz = nx && isCjk(cp(s, i + 1));
        if (zh) switch (c) {
            case ',': if (!(isDg(pv) && isDg(nx))) f = "，"; break;
            case ';': f = "；"; break;
            case ':': if (cjkPrev() || nz) f = "："; break;
            case '?': f = "？"; break;
            case '!': f = "！"; break;
            case '.': if (cjkPrev() || (!nx && !isDg(pv))) f = "。"; break;
            case '(': { bool z = cjkPrev() || nz; if (!z && isAl(nx) && !isDg(pv)) { size_t q = s.find(')', i); string in = q == string::npos ? "" : s.substr(i + 1, q - i - 1); z = in.size() > 1 && in.find_first_not_of("IVX") != string::npos; }
                if (z && isUp(nx)) { size_t q = s.find(')', i); if (q != string::npos && q - i < 7 && q + 1 < n && (isDg(s[q + 1]) || (uint8_t)s[q + 1] == 0xE2) && s.find_first_not_of("ABCHMNOPSaelo0123456789", i + 1) >= q) z = false; }      // Ca(NO3)2、(NH4)2SO4
                full.push_back(z); if (z) f = "（"; break; }
            case ')': { bool z = !full.empty() && full.back(); if (!full.empty()) full.pop_back(); if (z) f = "）"; break; }
        }
        if (zh && c == ' ' && nx && !r.empty()) { bool a = isCjk(cp(r, prevCh(r, r.size()))), b2 = nz; char q = r.back(); if ((a && (isAl(nx) || isDg(nx) || b2)) || (b2 && (isAl(q) || isDg(q)))) continue; }      // 中西文之间不留空格（界面另加细间距）
        if (f) { while (!r.empty() && r.back() == ' ') r.pop_back(); r += f; while (i + 1 < n && s[i + 1] == ' ') ++i; }
        else r += c;
    }
    return r;
}

// ---------------------------------------------------------------- 学名识别（只靠构词规则，不需要名录）
inline bool ends(const string& w, std::initializer_list<const char*> l) { for (auto x : l) { size_t n = strlen(x); if (w.size() > n && !w.compare(w.size() - n, n, x)) return true; } return false; }
inline bool latinGenus(const string& w) {        // Fusarium、Magnaporthe、Streptomyces……
    static const std::unordered_map<string, int> no = [] { std::unordered_map<string, int> m; for (auto x : {"Notes", "Surface", "After", "Average", "Conidiophores", "Conidiomata", "Basidiomata", "Nucleosides", "Filamentous", "Mycoviruses", "Further", "Shannon", "Coleoptera", "Lepidoptera", "Diptera", "Hymenoptera", "Hemiptera", "Leaf", "Since", "Because", "Once", "Hence", "Whereas", "These", "Those", "This", "Plus", "Thus", "Versus", "Previous", "Various", "Numerous", "Extra", "Data", "Media", "Bacteria", "Conidia", "Hyphae", "Mycelia", "Ascomata", "Asci", "Basidia", "Stromata", "Colonies", "Species", "Series", "Analyses", "Analysis", "Diseases", "Genes", "Isolates", "Leaves", "Samples", "Studies", "China", "India", "Africa", "America", "Australia", "Asia", "California", "Florida", "Canada", "Virginia", "Carolina", "Iowa", "Alabama", "Indiana", "Georgia", "Austria", "Russia", "Columbia", "Kenya", "Syria", "Tunisia", "Bulgaria", "Romania", "Slovakia", "Croatia", "Serbia", "Victoria", "Nigeria", "Ethiopia", "Uganda", "Tanzania", "Malaysia", "Indonesia", "Colombia", "Bolivia", "Venezuela", "Panama", "Costa", "Rica", "Korea", "Spores", "Strains", "Plates", "Types", "Values", "Images", "Species", "Maximum", "Minimum", "Medium", "Premium", "Spectrum", "Momentum", "Optimum", "Forum", "Album", "Status", "Virus", "Focus", "Bonus", "Consensus", "Census", "Campus", "Locus", "Fungus", "Genus", "Thallus", "Stimulus", "Nucleus", "Callus", "Citrus", "Basis", "Emphasis", "Hypothesis", "Synthesis", "Necrosis", "Chlorosis", "Apoptosis", "Mitosis", "Meiosis", "Axis", "Tennis", "Paris", "Results", "Discussion", "Methods", "References", "Bayesian", "Phylogenetic", "Illumina", "Sigma", "Alpha", "Beta", "Gamma", "Delta", "Formula", "Agenda", "Area", "Idea", "Era", "Camera", "Drama", "Plasma", "Pneumonia", "Leukemia", "Anemia", "Schema", "Stigma", "Enigma", "Dilemma", "Panorama", "Umbrella", "Criteria", "Phenomena", "Larvae", "Algae", "Antennae", "Formulae", "Vertebrae", "Trizma", "Nanodrop", "Olympus", "Agilent", "Morphologically", "Interestingly", "Hainan", "Yunnan", "Sichuan", "Total", "Other", "Several", "Multiple", "Some", "Many", "Most", "Both", "Each", "Fungal", "Bacterial", "Plant", "Host", "Cells", "Proteins", "Mutants", "Lineages", "Clades", "Genera", "Taxa", "Phyla", "Matrices", "Appendices", "Indices", "Vertices", "Hypotheses", "Diagnoses", "Prostheses", "Theses", "Crises", "Bases", "Axes"}) m[x] = 1; return m; }();
    if (w.size() < 4 || !isUp(w[0]) || no.count(w)) return false;
    for (size_t i = 1; i < w.size(); ++i) if (!isLo(w[i])) return false;
    if (ends(w, {"ceps", "thrips"})) return true;
    return ends(w, {"a", "um", "us", "is", "es", "ys", "ix", "ax", "ex", "yx", "ops", "opsis", "on", "as", "the", "ae", "oe", "ne", "phe", "che", "ce", "ge", "os", "yces", "yx", "er", "or", "ium", "ola", "ella", "mo", "go", "io", "yo", "ma"}) && !ends(w, {"ology", "ation", "ition", "ssion", "ness", "ics", "ence", "ance", "ture", "ages", "ates", "ings", "ments", "tions", "ers", "ors", "sions"});
}
inline bool latinEpithet(const string& w) {      // graminearum、oryzae、solani、infestans……
    static const std::unordered_map<string, int> no = [] { std::unordered_map<string, int> m; for (auto x : {"species", "fungi", "bacteria", "hyphae", "conidia", "mycelia", "spores", "data", "genera", "taxa", "phyla", "asci", "basidia", "ascomata", "stromata", "criteria", "media", "strata", "larvae", "algae", "loci", "nuclei", "foci", "stimuli", "radii", "thalli", "sclerotia", "haustoria", "appressoria", "oospora", "sporangia", "perithecia", "pycnidia", "acervuli", "rhizomorphs", "mycelium", "sclerotium", "conidium", "appressorium", "haustorium", "sporangium", "ascoma", "stroma", "virus", "fungus", "genus", "thallus", "status", "versus", "thus", "plus", "focus", "locus", "nucleus", "callus", "stimulus", "apparatus", "consensus", "various", "previous", "numerous", "analysis", "basis", "axis", "hypothesis", "synthesis", "necrosis", "chlorosis", "symbiosis", "apoptosis", "mitosis", "meiosis", "biogenesis", "pathogenesis", "genesis", "photosynthesis", "biosynthesis", "homeostasis", "autolysis", "hydrolysis", "electrophoresis", "diagnosis", "medium", "minimum", "maximum", "optimum", "spectrum", "serum", "septum", "phylum", "endothelium", "epithelium", "hymenium", "inoculum", "equilibrium", "calcium", "sodium", "potassium", "magnesium", "ammonium", "agar", "plasma", "lamina", "area", "formula", "dogma", "schema", "enigma", "leaves", "genes", "isolates", "strains", "diseases", "analyses", "types", "samples", "causes", "includes", "encodes", "uses", "does", "shares", "produces", "comprises", "contains", "becomes", "makes", "gives", "takes", "comes", "provides", "requires", "involves", "induces", "promotes", "enhances", "reduces", "regulates", "mediates", "indicates", "demonstrates", "infects", "belongs", "cells", "during", "against", "among", "through", "between", "infection", "complex", "effectors", "wilt", "blight", "within", "without", "also", "from", "with", "into", "this", "that", "were", "when", "which", "while", "clade", "group", "section", "race", "strain", "isolate", "causing", "caused", "races", "lines", "plants", "seedlings", "mutants", "proteins", "homologs", "orthologs", "populations", "communities", "sequences", "roots", "leaf", "stems", "seeds", "fruits", "hosts"}) m[x] = 1; return m; }();
    static const std::unordered_map<string, int> yes = [] { std::unordered_map<string, int> m; for (auto x : {"cepistipes", "abies", "robur", "suber", "vulgare", "cacao", "fujikuroi", "nivale", "pinaster", "crateriforme", "perfoliatum", "mays", "japonicae", "sake", "edodes", "domestica", "indica", "forme", "aestivale", "hiemale", "boreale", "australe", "fragile", "tenue", "turgidum", "commune", "triticale", "destructor", "loreyi", "notoginseng", "ginseng", "difficile", "quinoa", "mume", "julibrissin", "minowai", "heimuer", "dispar", "placentodes", "coccodes", "intraradices", "irregulare", "versatile", "rerio", "miltiorrhiza", "matsutake", "officinale", "orbiculare", "viride", "aureoviride", "biforme", "melanogaster", "ginkgo", "loti", "cerevisiae", "litura", "exigua", "frugiperda", "salmonis", "morganii"}) m[x] = 1; return m; }();
    static const std::unordered_map<string, int> no2 = [] { std::unordered_map<string, int> m; for (auto x : {"pathogens", "have", "trees", "pathogen", "larva", "pupa", "pupae", "mononematous", "macronematous", "micronematous", "gregarious", "borne", "convex", "ammonia", "index", "has", "was", "his", "its", "specimens", "colonies", "contributes", "continues", "then", "than", "remains", "appears", "seems", "forms", "grows", "secretes", "utilizes", "employs", "manipulates", "exhibits", "possesses", "represents", "plays", "acts", "alters", "affects", "leads", "invades", "colonizes", "penetrates", "are", "can", "could", "may", "might", "infected", "inoculated", "resistant", "specific", "derived", "dominated", "genomes", "genome", "phytotoxins", "toxins", "enzymes", "elicitors", "members", "relatives", "pathosystem", "outbreaks", "epidemics", "biomass", "biocontrol", "inocula", "hyphal", "conidial", "hydrocarbon", "hydrocarbons", "carbon", "subtitles", "residues", "plans", "region", "flavor", "flavour", "behavior", "behaviour", "phagocytosis", "bees", "issues", "values", "tissues", "techniques", "clues", "humans", "means", "lens", "colony", "regions", "nations", "cotton", "onion", "melon", "season", "erosion", "precision", "expression", "collection", "vector", "sensor", "tumor", "humor", "color", "odor", "error", "motor", "anterior", "posterior", "interior", "exterior", "minor", "major", "prior", "author", "donor", "corpus", "bus", "campus", "bonus", "surplus", "exodus", "crisis", "thesis", "tennis", "chassis", "oasis", "dialysis", "catalysis", "proteolysis", "lysis", "paralysis", "endocytosis", "exocytosis", "ptosis", "ferroptosis", "phytotoxin"}) m[x] = 1; return m; }();
    if (yes.count(w) || (w.size() > 7 && ends(w, {"iforme"}))) return true;
    if (w.size() < 4 || no.count(w) || no2.count(w)) return false;
    // gloeosporioides、siamense、monocytogenes、velutipes、loreyi：下面按英文词尾排除时会误伤，先认出来
    static const std::unordered_map<string, int> no3 = [] { std::unordered_map<string, int> m; for (auto x : {"defense", "intense", "immense", "expense", "license", "incense", "condense", "antisense", "nonsense", "missense", "offense", "suspense", "dispense", "recipes", "stripes", "steroids", "hydrogenes", "alkaloides"}) m[x] = 1; return m; }();
    if (w.size() > 6 && !no3.count(w) && ends(w, {"oides", "ense", "ogenes", "ipes", "yi"})) return true;
    for (char c : w) if (!isLo(c) && c != '-') return false;
    if (w.find('-') != string::npos && ends(w, {"positive", "negative", "tolerant", "resistant", "infected", "induced", "derived", "specific", "like"})) return false;
    return ends(w, {"oi", "ae", "um", "us", "is", "ii", "ei", "ni", "ri", "ti", "ci", "li", "di", "gi", "si", "vi", "ki", "bi", "mi", "pi", "wi", "zi", "hi", "xi", "ia", "ea", "sa", "na", "ta", "la", "ra", "da", "ca", "ma", "va", "ua", "ola", "cola", "ans", "ens", "oides", "odes", "ax", "ex", "ix", "yx", "ceps", "pes", "color", "fer", "ger", "xa", "ga", "ba", "ha", "pa", "ina", "arum", "orum", "ium", "ule", "ile", "ale", "are", "yces", "ops", "on", "or", "ax", "es", "e"}) && !ends(w, {"tion", "sion", "ness", "ing", "ence", "ance", "able", "ible", "ture", "tive", "ware", "sures", "ates", "ages", "ines", "ones", "ides", "izes", "ises", "ated", "ment", "tor", "ase", "ose", "ine", "ate", "ite", "ure", "ge", "ble", "ses", "ies", "ves", "ose", "ism", "nce", "one", "ore", "ive", "these", "are", "there", "here", "some", "sses", "ches", "shes", "tes", "nes", "les", "res", "ces", "mes", "des", "ges", "pes", "ke", "me", "se", "ce", "ide", "ade", "ude", "ode", "ene", "ane", "yme", "ype", "ope", "ape", "ake", "ale", "ile", "ole", "ule", "tle", "ple", "ble", "dle", "gle", "ue", "ee", "ie", "ye"});
}
// 弯引号、长短横等（E2 80 xx）换成等长的分隔符，否则 “cinerea’s” 会被看成一个词
inline string plainPunct(string m) { for (size_t i = 0; i + 2 < m.size(); ++i) if (m[i] == '\xE2' && m[i + 1] == '\x80') m[i] = m[i + 1] = m[i + 2] = '|', i += 2; return m; }
// 单独出现时是英文俗名或地名，后面跟着种加词才是属名：Citrus sinensis、Paris polyphylla
inline bool oddGenus(const string& w) { for (auto x : {"Citrus", "Paris", "Juglans", "Litchi", "Chilo", "Phoebe", "Alhagi", "Lablab", "Panax", "Allium", "Pyrus", "Malus", "Musa"}) if (w == x) return true; return false; }
struct Name { size_t beg, end; bool genus; };   // genus：单独出现的属名
// known：全文中已确认的属名（出现过“属名 种加词”），用来认出单独出现的属名
inline vector<Name> latinNames(const string& s0, const std::unordered_map<string, int>* known = nullptr) {
    const string s = plainPunct(s0);
    vector<Name> r; size_t n = s.size();
    auto word = [&](size_t i, bool hy = false) { size_t j = i; while (j < n && (isAl(s[j]) || (hy && s[j] == '-' && j + 1 < n && isLo(s[j + 1])))) ++j; return j; };
    for (size_t i = 0; i < n;) {
        if (!isUp(s[i]) || (i && (isWd(s[i - 1]) || s[i - 1] == '-'))) { ++i; continue; }
        size_t j = word(i), e = 0; bool abbr = false, only = false;
        if (j < n && s[j] == '.' && s[i] == 'L' && j == i + 1 && !r.empty() && r.back().end + 1 == i && s[i - 1] == ' ') { i = j; continue; }      // Lycium barbarum L. fields：L. 是命名人
        if (j < n && s[j] == '.' && j - i <= 3 && j + 1 < n && (s[j + 1] == ' ' || isLo(s[j + 1]))) {                 // F. graminearum / Ph. xxx
            size_t k = j + 1 + (s[j + 1] == ' '), m = word(k, true); if (k < n && isLo(s[k]) && m - k > 3 && (latinEpithet(s.substr(k, m - k)) || (j - i == 1 && m - k > 5 && !ends(s.substr(k, m - k), {"ing", "tion", "ed", "ly"})))) e = m, abbr = true;
        } else if (j - i > 3) {
            string g = s.substr(i, j - i); bool G = latinGenus(g) || oddGenus(g) || (known && known->count(g));
            if (ends(g, {"aceae", "ales", "mycota", "mycetes", "mycotina", "viridae", "mycetidae"}) && g != "Males" && g != "Scales" && g != "Females" && g != "Whales") { r.push_back({i, j, false}); i = j; continue; }
            if (G && j + 1 < n && s[j] == ' ' && isLo(s[j + 1])) { size_t m = word(j + 1, true); if (latinEpithet(s.substr(j + 1, m - j - 1))) e = m; }
            if (!e && j + 2 < n && s[j] == ' ' && isUp(s[j + 1])) { size_t m = word(j + 1); if (lower(s.substr(m, 9)) == " sp. nov." && latinEpithet(lower(s.substr(j + 1, m - j - 1)))) e = m; }      // 标题里种加词误作大写
            if (!e && G && (s.compare(j, 5, " spp.") == 0 || s.compare(j, 4, " sp.") == 0)) e = j, only = true;
            if (!e && known && known->count(g)) e = j, only = true;
            if (!e && g.size() > 7 && latinGenus(g) && ends(g, {"thrix", "myces", "monas", "bacter", "bacterium", "bacillus", "coccus", "spora", "phora", "sporium", "opsis", "cystis", "sphaeria", "sphaerella", "trichum", "derma", "cladium", "cladiella", "chaete", "porus", "porella"})) e = j, only = true;      // 词尾足够特别的属名，单独出现也认
        }
        if (!e) { i = j > i ? j : i + 1; continue; }
        for (bool more = !only; more;) {               // f. sp. tritici、var. xxx、pv. oryzae、subsp. xxx
            more = false; for (const char* k : {" f. sp. ", " f.sp. ", " var. ", " pv. ", " subsp. ", " ssp. ", " f. "}) { size_t q = strlen(k); if (s.compare(e, q, k)) continue; size_t m = word(e + q, true); if (m - e - q > 2 && isLo(s[e + q])) { e = m; more = true; } break; }
        }
        (void)abbr; r.push_back({i, e, only}); i = e;
    }
    return r;
}
// 通读全文得到的信息：出现过的属名、语境标记（#plant #fungi），以及论文自带的对照（银丝草菇 → Volvariella bombycina）
inline bool glued(const string& rest);
struct Doc : std::unordered_map<string, int> { vector<std::pair<string, string>> gloss; };
struct Pair { size_t beg, name, end; string to; bool latin; };        // [beg,name) 可能含多余前文的中文，[name,end) 外文部分
inline vector<Pair> pairs(const string& s) {
    vector<Pair> r; string m = s; for (char& c : m) if (c & 0x80) c = '|'; auto nm = latinNames(m);
    auto run = [&](size_t e) { size_t b = e; while (b) { size_t q = prevCh(s, b); uint32_t c = cp(s, q); if (isCjk(c)) { b = q; continue; }         // 中文名里可以夹 RNA、ATP 之类
            size_t k = b; while (k && s[k - 1] == ' ') --k; size_t w = k; while (w && (isUp(s[w - 1]) || isDg(s[w - 1]) || s[w - 1] == '-')) --w; if (k - w < 2 || k - w > 5 || !isUp(s[w]) || (w && isAl(s[w - 1]))) break;
            b = w; while (w && s[w - 1] == ' ') --w; if (w && isCjk(cp(s, prevCh(s, w)))) b = w; } return b; };
    for (auto& x : nm) {                                                             // 灰霉菌Botrytis cinerea、香栓孔菌(Trametes suaveolens)
        if (s.find(' ', x.beg) >= x.end) continue; size_t a = x.beg, e = x.end; while (a && s[a - 1] == ' ') --a;
        for (auto& b : {std::pair<const char*, const char*>{"(", ")"}, {"（", "）"}}) { size_t n = strlen(b.first); size_t e1 = e; if (e + 1 < s.size() && s[e] == ' ' && (isUp(s[e + 1]) || s[e + 1] == ')' || !s.compare(e + 1, 3, "）"))) while (e1 < s.size() && e1 - e < 32 && (isAl(s[e1]) || strchr(" .&-", s[e1]) || s[e1] == '\xC3' || (s[e1 - 1] == '\xC3' && (s[e1] & 0x80)))) ++e1;      // 命名人：(Verticillium dahliae Kleb.)
            if (a >= n && !s.compare(a - n, n, b.first) && (!s.compare(e, strlen(b.second), b.second) || (!s.compare(e1, strlen(b.second), b.second) && (e = e1)))) { a -= n; e += strlen(b.second); while (a && s[a - 1] == ' ') --a; break; } }
        if (!a || !isCjk(cp(s, prevCh(s, a)))) continue; r.push_back({run(a), a, e, s.substr(x.beg, x.end - x.beg), true});
    }
    for (size_t i = 3; i < s.size(); ++i) {                                          // 顶瓶梗霉属 Acrophialophora、曲霉科Aspergillaceae：不带括号的单个分类名
        if (!isUp(s[i])) continue; size_t e = i + 1, a = i; while (e < s.size() && isLo(s[e])) ++e; if (e - i < 5 || (e < s.size() && (isAl(s[e]) || isDg(s[e]) || s[e] == '-')) || (e + 1 < s.size() && s[e] == ' ' && isLo(s[e + 1]))) continue; while (a && s[a - 1] == ' ') --a; if (a < 9) continue;
        bool rank = false; for (const char* w : {"属", "科", "目", "纲", "门"}) rank |= !s.compare(a - 3, 3, w); if (!rank || !isCjk(cp(s, prevCh(s, a - 3)))) continue; bool over = false; for (auto& x : r) over |= i < x.end && e > x.name; if (!over) r.push_back({run(a), a, e, s.substr(i, e - i), false}); }
    for (size_t i = 0; i < s.size(); ++i) {                                          // 草酸氧化酶（oxalate oxidase，OXO）
        size_t n = s[i] == '(' ? 1 : !s.compare(i, 3, "（") ? 3 : 0; if (!n) continue; size_t e = std::min(s.find(')', i), s.find("）", i)); if (e == string::npos || e - i > 90) continue; string in = trim(s.substr(i + n, e - i - n)); e += s[e] == ')' ? 1 : 3;
        size_t a = i; while (a && s[a - 1] == ' ') --a; if (!a || !isCjk(cp(s, prevCh(s, a)))) continue; bool over = false; for (auto& x : r) over |= i < x.end && e > x.name; if (over) continue;
        size_t c = std::min(in.find(','), in.find("，")); string f = trim(in.substr(0, c)), ab; if (std::count_if(f.begin(), f.end(), isDg) > 2 && f.find(' ') == string::npos) continue;      // (cfcc87205)：菌株号不是名称
        if (c != string::npos) ab = trim(in.substr(c + (in[c] == ',' ? 1 : 3)));
        bool ok = f.size() > 4 && isAl(f[0]) && f.size() < 60, low = false; for (char ch : f) { ok &= isAl(ch) || isDg(ch) || strchr(" -'/", ch); low |= isLo(ch); } for (char ch : ab) ok &= isAl(ch) || isDg(ch) || strchr("-", ch); if (!ok || !low || ab.size() > 10) continue;
        size_t lc = 0; for (char ch : f) lc += isLo(ch); if (lc < f.size() / 2 || lc < 4) continue;                               // 菌株号、基因名不是英文名
        string z = s.substr(prevCh(s, a), a - prevCh(s, a)); size_t sp = f.find(' '); bool la = ab.empty() && isUp(f[0]) && sp != string::npos && f.find(' ', sp + 1) == string::npos && isLo(f[sp + 1]) && latinEpithet(f.substr(sp + 1)); for (const char* w : {"菌", "伞", "菇", "耳", "孢", "霉", "芝", "蕈"}) la |= z == w && ab.empty() && isUp(f[0]) && sp != string::npos && sp + 1 < f.size() && isLo(f[sp + 1]);
        if (la) { r.push_back({run(a), a, e, f, true}); continue; }
        bool one = true; for (size_t k = 1; k < f.size(); ++k) one &= !isUp(f[k]); for (const char* w : {"属", "门", "纲", "目", "科", "种", "菌", "霉", "孢", "类群"}) if (sp == string::npos || isLo(f[sp + 1])) one &= z != w && !(strlen(w) > 3 && a > 6 && !s.compare(a - 6, 6, w));      // Streptomyces、RiPPs 保留大写
        if (one && f.size() > 1 && isUp(f[0]) && !has(f, "virus") && !has(f, "viroid")) f[0] = lo(f[0]); r.push_back({run(a), a, e, ab.empty() ? f : f + " (" + ab + ")", false});
    }
    std::sort(r.begin(), r.end(), [](const Pair& a, const Pair& b) { return a.name < b.name; }); return r;
}
// 名称不会以这些词结尾；整个就是这些词时，后面的学名只是句子的下一个成分（“获得 P. sojae”“菌株（E. coli）”）
inline bool commonNoun(const string& z, bool latin) {
    static const char* all[] = {"真菌", "细菌", "病毒", "菌株", "病菌", "菌种", "病原", "病原物", "病原菌", "基因", "蛋白", "质粒", "克隆", "单细胞", "产生菌", "模式菌株", "野生型", "致病性", "其中", "分离物", "分离株", "生防菌", "拮抗菌", "内生菌", "植物", "寄主", "宿主", "昆虫", "害虫", "编码基因", "家族", "物种", "新种", "近缘种", "优势种", "定量", "方法", "分析法", "结论", "结果", "目的", "背景", "炭疽病菌", "青枯病菌"};
    for (const char* w : all) if (z == w) return true; if (!latin) return false;
    static const char* tail[] = {"获得", "接种", "提取", "根据", "表明", "导致", "导入", "转化至", "增强", "增加", "减少", "抑制", "促进", "研究", "克隆", "纯化", "敲除", "菌株", "基因", "蛋白", "野生型", "突变体", "可以", "能够", "并且", "以及", "同时", "其中", "尤其", "特别", "主要", "分别", "结论", "结果", "目的", "背景", "方法", "型", "性", "酶", "液", "物", "中"};
    for (const char* w : tail) if (z.size() >= strlen(w) && !z.compare(z.size() - strlen(w), string::npos, w)) return true; return false;
}
// （后面又跟着外文的那一处不算，它是另一个名字：芬尼克假丝酵母、黑马朗假丝酵母）
// 中文名从哪里开始：先切掉“鉴定为、接种、外源、的”等前文，再看全文是否在别处单独出现过
inline string glossName(const string& s, const Pair& x, bool latin) {
    static const char* stop[] = {"的", "为", "是", "对", "将", "把", "从", "由", "以", "用", "与", "和", "及", "或", "了", "在", "到", "于", "被", "即", "如", "等", "抵抗", "接种", "明确", "分离", "包括", "检测", "外源", "测定", "内源性", "具有", "施加", "研究", "分析", "鉴定", "获得", "进行", "添加", "属", "株", "引起", "表达", "采集", "野生", "一种", "病原菌", "病原", "真菌", "细菌", "通过", "针对", "产生", "含有", "降低", "提高", "合成", "筛选", "发现", "使", "并", "其", "叶片内", "体内", "细胞内", "植株", "叶片", "探明", "探究", "探索", "探讨", "确认", "评估", "防控", "防治", "制备", "构建", "研制", "选育", "说明", "表明", "导致", "背景", "目的", "利用", "采用", "一个", "一系列", "多种", "几种", "根据", "影响", "高多糖含量", "初步", "来源", "带有", "可分化形成", "菌株", "个"};
    string z = s.substr(x.beg, x.name - x.beg), k; size_t at = 0;
    for (const char* w : stop) for (size_t i = 0, n = strlen(w); (i = z.find(w, i)) != string::npos; i += n) { if (i + n >= z.size()) break; if ((!strcmp(w, "属") || !strcmp(w, "株") || !strcmp(w, "合成") || !strcmp(w, "表达")) && !latin) continue; if (cjkCount(z.substr(i + n)) >= 2) at = std::max(at, i + n); }
    if (latin) for (const char* w : {"培养", "转入", "导入", "栽培", "侵染", "感染", "喷施", "回接", "培育", "克隆", "敲除", "抑制", "拮抗", "诱导", "主要", "其中", "优势种", "优势菌", "属于", "分别", "以及", "新种", "新记录种", "寄生", "危害", "为害", "取食", "拮抗菌", "致病菌", "生防菌", "作物", "作物有", "盆栽植物", "寄主植物", "菌根植物", "种植区", "优化", "结实", "响应", "寄主", "建立", "扩增", "检索", "模式昆虫", "介体", "调查", "选取", "阐明", "靶向", "林龄", "内生真菌", "缺陷型", "地区", "三角洲", "种植", "只有", "内源"}) for (size_t i = 0, n = strlen(w); (i = z.find(w, i)) != string::npos; i += n) if (cjkCount(z.substr(i + n)) >= 2) at = std::max(at, i + n);
    if (latin || has(z, "属") || has(z, "门") || has(z, "菌") || ends(z, {"科", "目", "纲"})) for (size_t i = 0; (i = z.find("中", i)) != string::npos; i += 3) { if (cjkCount(z.substr(i + 3)) < 2) break; bool in = false; for (const char* w : {"华", "国", "间", "型", "度", "性", "海"}) in |= !z.compare(i + 3, 3, w); if (!in) at = std::max(at, i + 3); }
    z = trim(z.substr(at)); int n = cjkCount(z); if (n < 2 || commonNoun(z, latin) || (latin && z.size() > 6 && (!z.compare(z.size() - 6, 6, "细胞") || !z.compare(z.size() - 6, 6, "只有")))) return "";
    if (!latin) { size_t b = x.beg + at; while (b && s[b - 1] == ' ') --b; if (b && (isAl(s[b - 1]) || isDg(s[b - 1]) || s[b - 1] == '-')) return ""; int w = 1; for (char c : x.to.substr(0, x.to.find(" ("))) w += c == ' '; if (n * 2 < w * 3) return ""; }
    // 上一行：名称前半截是外文（乙酰 CoA 羧化酶），或中文明显比英文短，都是没取全
    for (const char* w : stop) if (strcmp(w, "属") && strcmp(w, "株") && strcmp(w, "植株") && strcmp(w, "叶片") && strcmp(w, "真菌") && strcmp(w, "细菌") && z.size() > strlen(w) && !z.compare(z.size() - strlen(w), string::npos, w)) return "";      // “均以 Alternaria alternata 为主”
    for (size_t i = 0; i < z.size();) { int m; cp(z, i, &m); string q = z.substr(i); if (cjkCount(q) < (latin ? 3 : 4)) break; if (cjkCount(q) > (latin ? 9 : 14)) { i += m; continue; } size_t c = 0, f = 0; while ((f = s.find(q, f)) != string::npos) { bool edge = !f; if (f) { uint32_t pc = cp(s, prevCh(s, f)); string pw = s.substr(prevCh(s, f), f - prevCh(s, f)); edge = !isCjk(pc); for (const char* w : stop) edge |= pw == w; } f += q.size(); size_t e = f; while (e < s.size() && s[e] == ' ') ++e; bool fo = e < s.size() && (isUp(s[e]) || s[e] == '(' || !s.compare(e, 3, "（")); c += edge || !fo; } if (c > 0) { if (i && n > 6) z = q; break; } i += m; }
    return cjkCount(z) <= (latin ? 9 : 14) ? z : "";
}
inline void swapAll(string& r, const char* a, const char* b);
inline bool waspText(const string& s) { bool in = false; for (const char* w : {"寄生蜂", "茧蜂", "小蜂", "赤眼蜂", "姬蜂", "肿腿蜂", "黑卵蜂", "瘿蜂", "树蜂", "叶蜂"}) in |= has(s, w); if (in) for (const char* w : {"蜜蜂", "熊蜂", "意蜂", "中蜂", "蜂群", "蜂王", "蜂巢"}) in &= !has(s, w); return in; }
inline string zhNorm(string s) { swapAll(s, "芽胞", "芽孢"); swapAll(s, "担胞子", "担孢子"); swapAll(s, "分生胞子", "分生孢子"); swapAll(s, "从枝菌根", "丛枝菌根"); return s; }      // 异体写法归一（等长，不影响位置）
inline void learnZh(const string& s0, Doc& d) {
    const string s = zhNorm(s0);
    { size_t b = 0; while (b < s.size() && s[b] == ' ') ++b; int n = 0; bool first = false; for (const char* w : {"目的", "背景", "方法", "结果", "结论"}) for (size_t i = b; (i = s.find(w, i)) != string::npos; i += 6) { size_t q = i; while (q > b && s[q - 1] == ' ') --q; string pc = q > b ? s.substr(prevCh(s, q), q - prevCh(s, q)) : ""; if (i == b) first |= n < 2 && (!strcmp(w, "目的") || !strcmp(w, "背景")) && glued(s.substr(i + 6, 40)); else if ((pc == "。" || pc == "." || pc == "；" || pc == ";") && glued(s.substr(i + 6, 40))) { ++n; break; } } if (first && n >= 2) d["#heads"] = 1; }
    auto h = [&](std::initializer_list<const char*> l) { for (auto w : l) if (has(s, w)) return true; return false; };
    if (h({"小麦"}) && h({"纹枯病"}) && !h({"水稻", "稻田", "稻株", "玉米"})) d["#sharp"] = 1;      // 小麦纹枯病是 sharp eyespot（Rhizoctonia cerealis），不是水稻的 sheath blight
    if (h({"子实体", "菇", "酵母", "大型真菌", "食用菌", "真菌菌株", "病原真菌", "菌物", "白僵菌", "绿僵菌", "菌丝", "分生孢子", "镰孢", "镰刀菌", "炭疽菌", "链格孢", "木霉"}) && !h({"细菌", "杆菌", "球菌", "弧菌", "链霉菌", "放线菌", "乳酸菌", "李斯特", "沙门", "单胞菌", "根瘤菌", "噬菌体", "菌群", "拮抗", "抑菌", "抑制率", "生防菌"})) d["#fungi"] = 1;
    for (auto& x : pairs(s)) { string z = glossName(s, x, x.latin); for (auto& g : d.gloss) if (z.size() > g.first.size() + 5 && !z.compare(0, g.first.size(), g.first)) z = z.substr(g.first.size()); if (z.empty() || commonNoun(z, x.latin)) continue; string t = x.to; if (!x.latin) t = t.substr(0, t.find(" (")); bool in = false; for (auto& g : d.gloss) if (g.first == z) { in = true; size_t a = g.second.find(". "), b = t.find(' '); if (x.latin && a != string::npos && a < 4 && b != string::npos && b > 3 && !g.second.compare(a + 1, string::npos, t, b, string::npos)) g.second = t; } if (!in) d.gloss.push_back({z, t}); }
}
inline void learnGenera(const string& s, Doc& known) {      // 读一遍全文：记住属名，判断是否植物病理语境
    { int n = 0; for (const char* w : {"Objective", "Background", "Method", "Result", "Conclusion"}) for (size_t i = 0; (i = s.find(w, i)) != string::npos; i += 6) { size_t q = i; while (q && s[q - 1] == ' ') --q; if (q && s[q - 1] != '.') continue; q = i + strlen(w); if (q < s.size() && s[q] == 's') ++q; if (q < s.size() && s[q] == ' ') ++q; if (q < s.size() && isUp(s[q])) { ++n; break; } } if (n >= 3) known["#heads"] = 1; }      // 摘要用小标题
    string l = lower(s); auto h = [&](const char* w) { return l.find(w) != string::npos; };
    if ((h("plant") || h("crop") || h("leaf") || h("leaves") || h("rice") || h("wheat") || h("maize") || h("tomato") || h("root") || h("cultivar")) && !h("patient") && !h("clinical")) known["#plant"] = 1;
    if (!h("patient") && !h("clinical") && !h("children")) { int n = 0; for (const char* w : {"insect", "aphid", "larva", "nymph", "parasitoid", "beetle", "moth", " mite", "instar", "ovipos", "pupa", "weevil", "borer", "locust", "hopper", "whitefl", "wasp", "predat", "psyllid", "thrips", "leafminer", "armyworm", "bollworm", "drosophila", "mosquito", "nematode", "fecundity", "emergence"}) n += h(w); if (n >= 2) known["#bug"] = 1; }      // 讲虫的论文：adult 是成虫
    for (auto& x : latinNames(s)) { string w = s.substr(x.beg, x.end - x.beg); size_t k = w.find(' '); if (k != string::npos && k > 3 && w[k - 1] != '.') { if (!oddGenus(w.substr(0, k))) known[w.substr(0, k)] = 1; } else if (x.genus) known[w] = 1; }
    for (const char* k : {"genus ", "Genus ", "genera "}) for (size_t i = 0; (i = s.find(k, i)) != string::npos;) {      // “the genus Xxx”“genera Xxx, Yyy and Zzz”
        i += strlen(k); for (;;) { size_t j = i; while (j < s.size() && isAl(s[j])) ++j; if (j - i < 4 || !isUp(s[i]) || !isLo(s[i + 1])) break; known[s.substr(i, j - i)] = 1; if (k[4] == 's') break; i = j; for (const char* c : {", and ", ", ", " and "}) if (!s.compare(i, strlen(c), c)) { i += strlen(c); break; } if (i == j) break; } } }

// ---------------------------------------------------------------- 术语库
struct Entry { vector<string> en, acc, bad; string zh, cat;      // zh 显示的译名，acc 也可接受的译法，bad 错误译法（出现即改正）
                bool soft = false, enOnly = false, latin = false, abbr = false, user = false; };
struct Hit { int id; uint32_t beg, end; };

// 词典译名过时、或兼作普通词的化学名，不作核对
static const char* const CHEM_SKIP[] = {"peptide", "synthase", "metabolite", "homogenate", "eluate", "phosphorylate", "macrolide"};
class Glossary {
public:
    vector<Entry> e;
    std::unordered_map<string, int> en, zh;      // 小写英文 / 中文译名 → 条目
    std::unordered_map<string, vector<int>> sp;  // "m. oryzae" → 学名
    std::function<string(const string&)> dict;   // 查普通词典；只用来核对化学名（见 chem）
    // 化学名、药名多为单义词，普通词典就能当核对依据，不必收进术语库。返回可接受的中文名；不是化学名则为空
    vector<string> chem(const string& w) const {
        vector<string> r; if (!dict || w.size() < 7) return r;
        static const char* suf[] = {"ine", "ol", "one", "ide", "ose", "ene", "ane", "in", "yl", "ite", "zole", " acid", "ate"}; bool ok = false; for (auto x : suf) ok |= w.size() > strlen(x) && !w.compare(w.size() - strlen(x), string::npos, x); if (!ok) return r;
        static const std::unordered_map<string, int> old = [] { std::unordered_map<string, int> m; for (auto x : CHEM_SKIP) m[x] = 1; return m; }(); if (old.count(w)) return r;
        string z = dict(w); size_t tag = string::npos; for (const char* t : {"[化]", "[药]", "[医]", "[生化]"}) if (tag == string::npos) if (tag = z.find(t); tag != string::npos) tag += strlen(t);
        if (tag == string::npos) { if (z.empty() || has(z, "a.") || has(z, "v.") || has(z, "adj.") || cjkCount(z) > 14) return r; tag = z.compare(0, 2, "n.") ? 0 : 2; }
        for (size_t i = tag; i < z.size();) { size_t e = i; while (e < z.size() && z[e] != ',' && z[e] != ';' && z[e] != '\n' && z[e] != '[') ++e; string t = trim(z.substr(i, e - i)); bool cj = t.size() >= 6 && t.size() <= 30; for (size_t k = 0; k < t.size() && cj;) { int n; cj = isCjk(cp(t, k, &n)); k += n; } if (cj) for (const char* q : {"素", "碱", "酸", "酯", "醇", "酮", "醛", "苷", "甙", "糖", "烯", "烷", "胺", "酶", "脂", "盐", "唑", "啶", "嗪", "酚", "醌", "肽", "酐", "醚", "炔", "苯", "酰", "霉素", "宁", "林", "平", "啉", "咪", "脲", "腈", "肟", "呤", "嘌呤", "物", "基"}) if (!t.compare(t.size() - strlen(q), string::npos, q)) { r.push_back(t); break; } while (e < z.size() && z[e] == '[') { e = z.find(']', e); if (e == string::npos) return r; ++e; break; } i = e + (e < z.size() && (z[e] == ',' || z[e] == ';' || z[e] == '\n')); }
        if (tag <= 2 && r.size() > 1) r.resize(1); for (size_t i = 0, n = r.size(); i < n; ++i) { string a = r[i]; for (size_t k; (k = a.find("甙")) != string::npos;) a.replace(k, 3, "苷"); if (a != r[i]) { r.push_back(a); if (!i) std::swap(r[0], r.back()); } for (const char* t : {"盐", "酯", "类", "物"}) if (a.size() > 9 && !a.compare(a.size() - 3, 3, t)) r.push_back(a.substr(0, a.size() - 3)); }
        return r;
    }
    std::unordered_map<string, vector<string>> ze;      // 中译英专用译名
    string enOf(const string& z, int id) const { auto i = ze.find(z); return i != ze.end() && !i->second.empty() && !e[id].user ? i->second[0] : e[id].en[0]; }
    // 中文名在术语库里对应的英文俗名（小写开头的）；没有则为空
    string common(const string& z) const {
        static const std::unordered_map<string, string> crop = {{"番茄", "tomato"}, {"棉花", "cotton"}, {"黄瓜", "cucumber"}, {"水稻", "rice"}, {"小麦", "wheat"}, {"玉米", "maize"}, {"大豆", "soybean"}, {"马铃薯", "potato"}, {"烟草", "tobacco"}, {"花生", "peanut"}, {"苹果", "apple"}, {"香蕉", "banana"}, {"柑橘", "citrus"}, {"西瓜", "watermelon"}, {"甜瓜", "melon"}, {"草莓", "strawberry"}, {"大麦", "barley"}, {"高粱", "sorghum"}, {"谷子", "foxtail millet"}, {"燕麦", "oat"}, {"甘蓝", "cabbage"}, {"萝卜", "radish"}, {"莴苣", "lettuce"}, {"菠菜", "spinach"}, {"洋葱", "onion"}, {"大蒜", "garlic"}, {"生姜", "ginger"}, {"甘蔗", "sugarcane"}, {"甘薯", "sweet potato"}, {"茶树", "tea plant"}, {"橡胶树", "rubber tree"}, {"苜蓿", "alfalfa"}, {"绿豆", "mung bean"}, {"豌豆", "pea"}, {"蚕豆", "faba bean"}, {"豇豆", "cowpea"}, {"菜豆", "common bean"}, {"芝麻", "sesame"}, {"向日葵", "sunflower"}, {"芒果", "mango"}, {"荔枝", "litchi"}, {"龙眼", "longan"}, {"枇杷", "loquat"}, {"猕猴桃", "kiwifruit"}, {"蓝莓", "blueberry"}, {"樱桃", "cherry"}, {"板栗", "chestnut"}, {"核桃", "walnut"}, {"石榴", "pomegranate"}, {"人参", "ginseng"}, {"茄子", "eggplant"}, {"辣椒", "pepper"}, {"葡萄", "grape"}, {"家蚕", "silkworm"}, {"斑马鱼", "zebrafish"}, {"小鼠", "mouse"}, {"果蝇", "fruit fly"}};
        if (auto c = crop.find(z); c != crop.end()) return c->second; auto h = zh.find(z); if (h == zh.end() || e[h->second].abbr || e[h->second].soft) return ""; string t = enOf(z, h->second); return isLo(t[0]) ? t : ""; }
    std::unordered_map<string, int> genera;      // 术语库里各双名的属名：单独出现时也照抄
    static string noParen(const string& s) {
        string r; int d = 0;
        for (size_t i = 0; i < s.size();) { int n; uint32_t c = cp(s, i, &n); if (c == 0xFF08 || c == '(') ++d; else if (c == 0xFF09 || c == ')') --d; else if (!d) r.append(s, i, n); i += n; }
        return trim(r);
    }
    static vector<string> split(const string& s, const string& sep) {
        vector<string> r; size_t a = 0; for (size_t k; (k = s.find(sep, a)) != string::npos; a = k + sep.size()) r.push_back(trim(s.substr(a, k - a)));
        r.push_back(trim(s.substr(a))); return r;
    }
    static string first(const string& z) { return noParen(split(z, "；")[0]); }
    void load(const string& data, bool user) {
        string cat = user ? "我的术语" : "";
        for (string& l : split(data, "\n")) {
            if (l.compare(0, 3, "\xEF\xBB\xBF") == 0) l.erase(0, 3);
            if (l.empty() || l[0] == '#') continue;
            if (l[0] == '[' && l.back() == ']') { cat = l.substr(1, l.size() - 2); continue; }
            size_t q = l.find('='); if (q == string::npos) q = l.find('\t'); if (q == string::npos) continue;
            if (l[0] == '<') {                                                     // <中文=首选英文^也可接受（词头即可）：只用于中译英；等号后留空表示不强制
                string v = trim(l.substr(q + 1)); vector<string> ok; size_t h = v.find('^'); if (string f = trim(v.substr(0, h)); !f.empty()) ok.push_back(f); if (h != string::npos) for (auto& w : split(v.substr(h + 1), "；")) if (!w.empty()) ok.push_back(w);
                for (auto& z : split(l.substr(1, q - 1), "|")) { ze[z] = ok; if (!ok.empty() && !zh.count(z)) { Entry y; y.en = {ok[0]}; y.zh = z; y.cat = cat; zh[z] = (int)e.size(); e.push_back(y); } } continue; }
            Entry x; string k = trim(l.substr(0, q)); x.zh = trim(l.substr(q + 1));
            size_t lt = x.zh.find('<'), hat; if (lt != string::npos) { for (auto& w : split(x.zh.substr(lt + 1), "；")) if (!w.empty()) x.bad.push_back(w); x.zh = trim(x.zh.substr(0, lt)); std::sort(x.bad.begin(), x.bad.end(), [](const string& a, const string& b) { return a.size() > b.size(); }); } x.cat = cat; x.user = user;
            if (!k.empty() && k[0] == '~') { x.soft = true; k = trim(k.substr(1)); }
            if (!k.empty() && k[0] == '>') { x.enOnly = true; k = trim(k.substr(1)); }
            if ((hat = x.zh.find('^')) != string::npos) { for (auto& w : split(x.zh.substr(hat + 1), "；")) if (!w.empty()) x.acc.push_back(w); x.zh = trim(x.zh.substr(0, hat)); }
            for (auto& w : split(k, "|")) if (!w.empty()) x.en.push_back(w);
            if (x.en.empty() || x.zh.empty()) continue;
            x.latin = cat == "病原物学名" || cat == "寄主植物" || cat == "药用植物"; if (x.en[0] == "barberry" || has(x.en[0], " virus")) x.latin = false;
            x.abbr = cat == "缩写";
            int id = (int)e.size();
            for (auto& w : x.en) { string lw = lower(w); if (user || !en.count(lw)) en[lw] = id; }
            for (auto& z : split(x.zh, "；")) { string t = noParen(z); if (cjkCount(t) > 1 && cat != "寄主植物" && (user || !zh.count(t) || (e[zh[t]].abbr && !x.abbr) || (e[zh[t]].soft && !x.soft))) zh[t] = id; }
            if (x.latin && cat != "寄主植物") {                                       // 中文菌名的别名也认；“根霉属”同时认“根霉”
                auto a = x.acc; for (auto& z : split(x.zh, "；")) if (string t = noParen(z); t.size() > 8 && !t.compare(t.size() - 3, 3, "属")) a.push_back(t.substr(0, t.size() - 3));
                for (auto& z : a) { string t = noParen(z); if (cjkCount(t) > 1 && !zh.count(t)) zh[t] = id; }
            }
            if (cat == "病原物学名") for (auto& w : x.en) if (size_t k = w.find(' '); k != string::npos && latinEpithet(w.substr(k + 1, w.find(' ', k + 1) - k - 1))) {      // 兼作普通词的除外（Glycine 甘氨酸、Tuber 块茎）
                static const char* no[] = {"Glycine", "Tuber", "Angelica", "Cannabis", "Sorghum", "Poria", "Capsicum", "Barley", "Cucumber", "Potato", "Rice", "Southern", "Tobacco", "Tomato", "Turnip"};
                string f = w.substr(0, k); bool skip = f.size() < 4 || !isUp(f[0]); for (auto n : no) skip |= f == n; for (size_t i = 1; i < f.size(); ++i) skip |= !isLo(f[i]); if (!skip) genera[f] = 1;
            }
            if (x.latin) for (size_t s = x.en[0].find(' '); s != string::npos; s = string::npos) sp[string(1, lo(x.en[0][0])) + ". " + lower(x.en[0].substr(s + 1))].push_back(id);
            e.push_back(x);
        }
    }
    int find(const string& w) const {            // 查英文（含简单复数还原、属名缩写）
        string k = lower(w); auto it = en.find(k); if (it != en.end()) return it->second;
        auto s = sp.find(k); if (s != sp.end()) return s->second[0];
        auto tr = [&](size_t cut, const char* add) { if (k.size() <= cut + 2) return -1; auto j = en.find(k.substr(0, k.size() - cut) + add); return j == en.end() || e[j->second].abbr ? -1 : j->second; };
        int r = -1; size_t n = k.size();
        if (n > 4 && k.compare(n - 3, 3, "ies") == 0) r = tr(3, "y");
        if (r < 0 && n > 3 && k.compare(n - 2, 2, "es") == 0) r = tr(2, "");
        if (r < 0 && n > 3 && k[n - 1] == 's' && k[n - 2] != 's') r = tr(1, "");
        return r;
    }
    vector<Hit> scan(const string& s0, bool zhText, bool nested = false) const {   // 最长匹配
        const string s = zhText ? s0 : plainPunct(s0);
        vector<Hit> r;
        if (zhText) {
            // 整词保护：这些词里碰巧含有术语（流感病毒 ≠ 感病），整个跳过；术语库里有更长的条目时以条目为准
            static const char* whole[] = {"上调查", "下调查", "上调控", "下调控", "上调节", "下调节", "上调整", "下调整", "上调制", "下调制", "回接触", "代数据", "代数量", "防治区域", "防治区别", "沙区域", "长沙区", "白沙区", "林分布", "林分别", "林分类", "林分离", "林分解", "复合种植", "复合种养", "复合种群", "分离鉴定出", "分离鉴定了", "分离鉴定得到", "细胞质量", "细胞核型", "恢复系统", "恢复系数", "保持系统", "保持系数", "葡萄糖", "胡萝卜素", "甜菜碱", "甜菜红", "大蒜素", "甘草酸", "甘草素", "甘草次酸", "人参皂", "银杏内酯", "黄芪甲苷", "丹参酮", "丹参素", "丹酚酸", "芝麻素", "亚麻酸", "亚麻油酸", "黄芩苷", "黄芩素", "黄连素", "黄连木", "杨梅素", "杨梅苷", "油菜素", "辣椒素", "辣椒红", "辣椒碱", "萝卜硫", "葡萄座腔菌", "葡萄孢", "百合科", "茄科", "菊科", "豆科", "松科", "核桃楸", "桃蚜", "人参果", "当归元", "黑麦酮", "蚕豆素", "豌豆素", "高粱红", "石榴红", "若虫害", "若虫口", "甘薯粉虱", "茶树花", "木薯淀粉", "玉米淀粉", "马铃薯淀粉", "马铃薯葡萄糖", "稻飞虱", "葡萄球菌", "葡萄酒", "葡聚糖", "流感病毒", "流感", "淀粉芽孢", "短链脂肪酸", "短链", "黑麦草", "三氯乙烯", "聚乙烯醇", "聚乙烯", "苯乙烯", "氯乙烯", "乙烯基", "富营养化", "浮游动物", "游动物", "传染性", "传染病", "传染", "传统", "种传染", "种传统", "种传播", "种传递", "种传代", "传播", "传感", "传递", "传代", "番茄红素", "苹果酸", "花生四烯酸", "新城疫病毒", "新城疫", "猪瘟", "多克隆位点", "多克隆抗体", "单克隆抗体", "单克隆", "克隆位点", "定位点", "位点特异性", "定位克隆", "种质量", "内分泌", "分泌物", "真菌剂", "抗菌剂", "杀菌剂", "细菌剂", "抑菌剂", "抗病毒药", "抗病毒", "假单胞菌", "单胞菌", "骨质增生", "中耳乳突", "多相关", "多相似", "生物体内", "机体内", "干酵母", "大白菜", "小白菜", "油菜籽", "玉米油", "玉米粉", "玉米芯", "玉米浆", "花生油", "花生壳", "大豆蛋白", "大豆油", "大豆异黄酮", "双核配合物", "核配合物", "核配体", "修复体", "复体外", "电子显微镜", "电子鼻", "电子商务", "电子", "棉纱布", "空间作用", "时间作用", "间作用", "田间作业", "柑橘青霉", "系统", "免耕作", "人参与", "酶活性", "和属性", "金属性", "属性", "非金属", "金属", "重金属", "附属", "归属", "株高产", "种类", "品种", "菌种类", "病种类", "变种类", "地区别", "应激酶", "刺激酶", "降解毒", "缓解毒", "分解毒", "了解毒", "裂解毒", "溶解毒", "遗传毒", "导致病", "抗菌物质", "抑菌物质", "菌物质", "肉桂酸", "肉桂醛", "肉桂油", "回收率", "混菌体系", "菌体系", "病症状", "大蓟马", "扩增效率", "病程度", "型变化", "型变异", "温室效应", "温室气体", "微生物组成", "微生物组合", "真菌组成", "细菌组成", "菌组成", "代谢组分", "根表面积", "根表面", "毛地黄", "蛋白质构", "品质构成", "甘油醛", "甘油酸", "甘油酯", "甘油三酯", "磷酸甘油", "阿拉伯糖醇", "糖体内", "线粒体内", "叶绿体内", "土壤病原", "土壤病害", "亚硝化", "亚硝酸盐还原", "黄绿木霉", "类诺卡氏菌", "假诺卡氏菌", "双斑潜蝇", "肠激酶", "黄单胞", "假单胞", "接触角", "田间作物", "季节间", "调节间接", "菌包括", "菌包含", "苹果锈病", "果锈病", "列当中", "结合模式", "耦合模式", "组合模式", "复合模式", "混合模式", "整合模式", "配合模式", "束丝藻", "环斑驳", "褪绿斑驳", "苯醚菌酯", "烯肟菌酯", "病虫草害", "虫草害", "跨膜转运", "牡丹江", "木兰科", "香紫苏醇", "乙酰乙酸乙酯", "放线菌酮", "放线菌素", "单作为", "血凝素", "中药剂", "羟脯氨酸", "胰蛋白酶抑制剂", "新属种", "磷酸化酶", "咔唑类", "噻唑类", "唑类似", "保水剂", "吸水剂", "脱水剂", "防水剂", "亚硝态氮", "间生长", "间生物", "多核苷酸", "多核糖", "同样地", "这样地", "一样地", "采样方", "取样方", "抽样方", "制样方", "多样方", "嗜酸性粒", "链生长", "蛋白鲜", "种茎叶", "种茎秆", "种茎腐", "十多度", "农药害", "半胱氨酸", "半胱天冬", "磺胺嘧啶", "降解磷", "溶解磷", "解磷酸", "抗性基因组合", "抗性基因组成", "同样方", "一样方", "核多核"};
            static const std::unordered_map<string, int> W = [] { std::unordered_map<string, int> m; for (auto w : whole) m[w] = 1; return m; }();
            for (size_t i = 0; i < s.size();) {
                int n; cp(s, i, &n); size_t be = 0, wh = 0; int id = -1, k = 0;
                for (size_t j = i; j < s.size() && k < 24; ++k) { int m; cp(s, j, &m); j += m; if (k < 1) continue; auto it = zh.find(s.substr(i, j - i)); if (it != zh.end()) be = j, id = it->second; if (W.count(s.substr(i, j - i))) wh = j; }
                if (wh > be) { i = wh; continue; }
                if (id >= 0 && !s.compare(i, be - i, "株高") && (s.compare(be, 3, "产") == 0 || s.compare(be, 3, "效") == 0 || s.compare(be, 3, "毒") == 0 || s.compare(be, 3, "抗") == 0 || (i && isDg(s[i - 1])))) id = -1;      // “1株高产菌”不是株高
                if (id >= 0) { auto nx = [&](std::initializer_list<const char*> l) { for (auto w : l) if (!s.compare(be, strlen(w), w)) return true; return false; };      // 黄斑病毒 ≠ 黄斑病；梭菌科 ≠ 梭菌；喷施水剂量 ≠ 水剂
                    if ((!s.compare(be - 3, 3, "病") && nx({"毒"})) || (!s.compare(be - 3, 3, "剂") && nx({"量"})) || (e[id].latin && nx({"科", "目", "纲", "亚科", "亚纲", "亚门"}) && !nx({"科学", "科技", "科研", "目前", "目的", "目标", "目录", "纲要"}))) id = -1; }
                if (id >= 0 && be - i > 6 && !s.compare(be - 6, 6, "细胞")) for (const char* w : {"质", "膜", "壁", "核", "器"}) if (!s.compare(be, 3, w)) { id = -1; break; }      // 表皮细胞质 = 表皮＋细胞质
                if (id >= 0 && be - i > 6 && !s.compare(be - 3, 6, "病害") && s.compare(be, 6, "害虫")) be += 3;      // 松材线虫病害 = 松材线虫病
                if (id >= 0) { r.push_back({id, (uint32_t)i, (uint32_t)be}); i = be; } else i += n;
            }
            return r;
        }
        for (size_t i = 0; i < s.size();) {
            if (!isWd(s[i]) || (i && (isWd(s[i - 1])))) { ++i; continue; }
            size_t be = 0; int id = -1;
            for (size_t j = i + 1, w = 0; j <= s.size() && w < 8 && j - i < 72; ++j) {
                if (j < s.size() && isWd(s[j])) continue;
                if (!isWd(s[j - 1])) continue;
                ++w; string key = s.substr(i, j - i); int f = find(key); if (f < 0 && has(key, "|||")) { for (size_t d; (d = key.find("|||")) != string::npos;) key.replace(d, 3, "-"); f = find(key); if (f < 0) f = find(s0.substr(i, j - i)); }      // host–pathogen = host-pathogen
                if (f >= 0 && e[f].abbr && s.substr(i, j - i) != e[f].en[0]) f = -1;
                if (f >= 0) { if (nested && id >= 0) r.push_back({id, (uint32_t)i, (uint32_t)be}); be = j, id = f; }
            }
            if (nested) { if (id >= 0) r.push_back({id, (uint32_t)i, (uint32_t)be}); while (i < s.size() && isWd(s[i])) ++i; continue; }      // 列出所有长短条目，不只最长的
            if (id >= 0) {
                if (e[id].latin) for (const char* a : {" (L.)", " L."}) if (s.compare(be, strlen(a), a) == 0) { be += strlen(a); break; }
                r.push_back({id, (uint32_t)i, (uint32_t)be}); i = be; continue;
            }
            if (isUp(s[i]) && i + 4 < s.size() && s[i + 1] == '.' && s[i + 2] == ' ' && isLo(s[i + 3])) {   // 未收录的 “F. xxx” → 原样保留
                size_t j = i + 3; while (j < s.size() && isLo(s[j])) ++j;
                if (j - i > 6 && (j == s.size() || !isWd(s[j]))) { r.push_back({-1, (uint32_t)i, (uint32_t)j}); i = j; continue; }
            }
            while (i < s.size() && isWd(s[i])) ++i;
        }
        return r;
    }
    // 需要核对的条目：译文里应当出现 ok 之一；没有出现时，用 target 占位重译
    // 种加词不像拉丁词尾（Listeria monocytogenes、Botrytis cinerea），但术语库里有这个双名：连种加词一起算
    void wholeName(const string& s, Name& x) const {
        if (s.find(' ', x.beg) < x.end || x.end >= s.size() || s[x.end] != ' ') return;
        size_t q = x.end + 1; while (q < s.size() && isLo(s[q])) ++q; if (q > x.end + 3) if (int id = find(s.substr(x.beg, q - x.beg)); id >= 0 && e[id].latin) x.end = q; }
    // “23个菌丝亲和群”“不同杀菌剂”：补进去的英文名用复数
    static string plural(const string& s, size_t b, size_t e, const string& t) {
        static const char* n[] = {"group", "strain", "isolate", "gene", "fungicide", "insecticide", "herbicide", "pesticide", "antibiotic", "compound", "disease", "pest", "crop", "wasp", "moth", "aphid", "beetle", "mite", "borer", "planthopper", "whitefly", "weed", "virus", "nematode", "factor", "lesion", "enzyme", "metabolite", "protein", "line", "cultivar", "variety", "mutant", "transformant", "marker", "primer", "race", "endophyte", "pathogen", "receptor", "toxin", "mycotoxin", "peptide", "promoter", "plasmid", "vector", "agent", "parasitoid", "predator", "plantation", "forest", "seedling", "effector", "fertilizer", "amendment", "elicitor", "hybrid", "haplotype", "genotype", "aggregate", "complex", "mushroom", "homolog", "inhibitor", "medium", "substrate", "component", "indicator", "pathotype", "host", "bacterium", "fungus", "beetle", "worm"};
        size_t k = t.find_last_of(" -"); string w = k == string::npos ? t : t.substr(k + 1); bool in = false; for (auto x : n) in |= w == x; if (!in) return t;
        if (e < s.size()) { bool ok = !isAl(s[e]) && !isDg(s[e]) && !((unsigned char)s[e] & 0x80); for (const char* x : {"对", "的", "和", "与", "及", "、", "中", "在", "均", "都", "为", "可", "能", "进", "具", "有", "被", "是", "以", "，", "。", "；", "（", "之", "分", "等", "引", "都", "同"}) ok |= !s.compare(e, 3, x); if (!ok) return t; }
        auto back = [&](const char* x) { size_t q = strlen(x); if (b >= q && !s.compare(b - q, q, x)) { b -= q; return true; } return false; }; bool m = false;
        for (const char* x : {"个", "种", "株", "类", "条", "份", "处", "组", "项", "对", "只", "头", "块", "套"}) if (back(x)) { m = true; break; }
        while (b && s[b - 1] == ' ') --b; if (b && isDg(s[b - 1])) { size_t a = b; while (a && (isDg(s[a - 1]) || s[a - 1] == '.')) --a; if (!m || s.substr(a, b - a) == "1" || (a && isAl(s[a - 1]))) return t; }
        else { bool q = false; for (const char* x : {"不同", "这些", "多种", "几种", "数种", "各类", "各种", "众多", "大量", "所有"}) q = q || back(x); if (!q && m) for (const char* x : {"两", "三", "四", "五", "六", "七", "八", "九", "十", "多", "几", "数", "各", "些"}) q = q || back(x); if (!q) return t; }
        if (w == "medium" || w == "bacterium") return t.substr(0, t.size() - 2) + "a"; if (w == "fungus") return t.substr(0, t.size() - 2) + "i"; if (t.back() == 'y') return t.substr(0, t.size() - 1) + "ies"; if (t.back() == 's' || t.back() == 'x') return t + "es"; return t + "s";
    }
    struct Item { uint32_t beg, end; string target; vector<string> ok; bool name; bool open = false; int need = 1; string def; };      // open：原文某处本来就写在左括号之后；def：“中文名(学名)”处，中文名在术语库里的英文俗名
    struct Fix { vector<string> ok; const vector<string>* bad; string to; };
    vector<Item> items(const string& norm, bool zhText, const Doc& known, vector<Fix>* fixes = nullptr) const {
        vector<Item> r; auto sub = [&](size_t a, size_t b) { return norm.substr(a, b - a); };
        auto add = [&](size_t a, size_t b, string t, vector<string> ok, bool name) { for (auto& x : r) if (a < x.end && b > x.beg) return; r.push_back({(uint32_t)a, (uint32_t)b, t, std::move(ok), name, name && (has(norm, ("(" + t).c_str()) || has(norm, ("[" + t).c_str()))}); };
        if (!zhText) for (size_t i = 0; (i = norm.find('(', i)) != string::npos; ++i) {            // 文献引用 (Jones et al. 2006)
            size_t j = norm.find_first_of("()", i + 1); if (j == string::npos || norm[j] != ')' || j - i > 160) continue;
            for (size_t k = i + 1; k + 4 <= j; ++k) if ((norm.compare(k, 2, "19") == 0 || norm.compare(k, 2, "20") == 0) && isDg(norm[k + 2]) && isDg(norm[k + 3]) && isAl(norm[i + 1])) { string t = sub(i, j + 1); if (has(t, "et al") || has(t, ", 19") || has(t, ", 20") || has(t, " & ") || has(t, " and ")) add(i, j + 1, t, {t.substr(1, t.size() - 2)}, true); break; }
        }
        if (!zhText) {                                                                              // 分类学惯用缩写原样保留
            string l = lower(norm);
            for (auto& p : {std::pair<const char*, const char*>{"sp. et gen. nov.", "新属新种"}, {"gen. et sp. nov.", "新属新种"}, {"gen. nov.", "新属"}, {"sp. nov.", "新种"}, {"comb. nov.", "新组合"}, {"nom. nov.", "新名称"}, {"stat. nov.", "新等级"}, {"var. nov.", "新变种"}, {"fam. nov.", "新科"}, {"et al.", "等"}})
                for (size_t i = 0, n = strlen(p.first); (i = l.find(p.first, i)) != string::npos; i += n) if (!i || !isAl(l[i - 1])) add(i, i + n, p.first, {p.first, p.second}, true);
        }
        if (!zhText) for (auto& p : {std::pair<const char*, const char*>{"-septate", "个隔膜"}, {"-celled", "个细胞"}, {"-spored", "个孢子"}})            // 1–3-septate → 具1–3个隔膜
            for (size_t i = 0, n = strlen(p.first); (i = norm.find(p.first, i)) != string::npos; i += n) { size_t b = i; while (b && !strchr(" ,;:", norm[b - 1])) --b; string d = sub(b, i); if (!d.empty() && (isDg(d[0]) || (d.size() > 2 && d[0] == '('))) add(b, i + n, "具" + d + p.second, {"具" + d + p.second, d + p.second}, false); }
        if (!zhText) {                                                                              // 22 phyla, 43 classes, 82 orders：单说 classes、orders 会译成“班级、订单”
            static const char* u[][3] = {{"phyla", "phylum", "个门"}, {"classes", "class", "个纲"}, {"orders", "order", "个目"}, {"families", "family", "个科"}, {"genera", "genus", "个属"}}; int kinds = 0; for (auto& x : u) for (size_t i = 0; (i = norm.find(string(" ") + x[0], i)) != string::npos; ++i) if (i && isDg(norm[i - 1])) { ++kinds; break; }
            if (kinds > 1) for (auto& x : u) for (int f = 0; f < 2; ++f) for (size_t i = 0, n = strlen(x[f]); (i = norm.find(string(" ") + x[f], i)) != string::npos; i += n) { size_t b = i, e = i + 1 + n; if (!b || !isDg(norm[b - 1]) || (e < norm.size() && isAl(norm[e]))) continue; while (b && isDg(norm[b - 1])) --b; if (b && isWd(norm[b - 1])) continue; string t = sub(b, i) + x[2]; add(b, e, t, {t, sub(b, i) + (x[2] + 3)}, false); }
            bool rank = has(norm, "phylum") || has(norm, "phyla") || has(norm, "genus") || has(norm, "genera") || has(norm, "family") || has(norm, "bacteri") || has(norm, "fung"); if (rank) for (auto& x : {std::pair<const char*, const char*>{"class level", "纲水平"}, {"order level", "目水平"}, {"phylum level", "门水平"}, {"family level", "科水平"}, {"genus level", "属水平"}}) for (size_t i = 0, n = strlen(x.first); (i = norm.find(x.first, i)) != string::npos; i += n) add(i, i + n, x.second, {x.second, string(x.second).substr(0, 3) + "级", string(x.second).substr(0, 3) + "的水平", string(x.second).substr(0, 3) + "一级"}, false);
            if (has(norm, "Shannon") || has(norm, "Simpson") || has(norm, "Chao")) for (const char* w : {"Ace", "Chao", "Chao1", "ACE", "Pielou", "Sobs"}) for (size_t i = 0, n = strlen(w); (i = norm.find(w, i)) != string::npos; i += n) if ((!i || !isWd(norm[i - 1])) && (i + n == norm.size() || !isWd(norm[i + n]))) add(i, i + n, w, {w}, true);
        }
        if (zhText) {                                                                               // “2门3纲10目14科22属”：连写的分类单元计数
            static const char* u[][3] = {{"门", "phylum", "phyla"}, {"纲", "class", "classes"}, {"目", "order", "orders"}, {"科", "family", "families"}, {"属", "genus", "genera"}, {"种", "species", "species"}, {"株", "strain", "strains"}};
            for (size_t i = 0; i < norm.size();) { if (!isDg(norm[i]) || (i && (isWd(norm[i - 1]) && !(norm[i - 1] & 0x80)))) { ++i; continue; }
                size_t p = i, end = i; vector<string> v; int last = -1; for (;;) { size_t j = p; while (j < norm.size() && isDg(norm[j])) ++j; if (j == p) break; string d = norm.substr(p, j - p); if (!norm.compare(j, 3, "个")) j += 3; int h = -1; for (int k = last + 1; k < 7; ++k) if (!norm.compare(j, 3, u[k][0])) h = k; if (h == 6) for (const char* w : {"能", "可", "具", "在", "对", "有", "属", "隶", "的", "菌"}) if (!norm.compare(j + 3, 3, w)) h = -1; if (h < 0) break; last = h; v.push_back(d + " " + u[h][d == "1" ? 1 : 2]); p = end = j + 3; if (!norm.compare(p, 3, "、")) p += 3; else if (norm[p] == ',' || norm[p] == ' ') ++p; else if (!norm.compare(p, 3, "和")) p += 3; }
                if (v.size() < 2) { while (i < norm.size() && isDg(norm[i])) ++i; continue; }
                string t; for (size_t k = 0; k < v.size(); ++k) t += (k ? k + 1 == v.size() ? " and " : ", " : "") + v[k]; vector<string> ok{t}; if (last == 6 && end < norm.size() && isCjk(cp(norm, end))) { bool of = true; for (const char* w : {"的", "为", "是", "在", "能", "可", "具", "均", "中", "和", "与", "有", "被", "分", "其", "进", "经", "隶", "属"}) of &= norm.compare(end, 3, w) != 0; if (of) t += " of", ok.insert(ok.begin(), t); } add(i, end, t, ok, true); i = end; }
        }
        if (zhText && known.count("#sharp")) for (size_t i = 0; (i = norm.find("纹枯病", i)) != string::npos; i += 9) { bool jun = !norm.compare(i + 9, 3, "菌"); size_t b = i >= 6 && !norm.compare(i - 6, 6, "小麦") && !jun ? i - 6 : i; string t = jun ? "Rhizoctonia cerealis" : b < i ? "wheat sharp eyespot" : "sharp eyespot"; add(b, i + (jun ? 12 : 9), t, {t, jun ? "R. cerealis" : "sharp eyespot"}, jun); }
        if (zhText) { for (auto& p : pinyin::places(norm)) add(p.beg, p.end, p.to, p.ok, true); for (auto& p : pinyin::regions(norm)) add(p.beg, p.end, p.to, p.ok, false); }      // 封丘县 → Fengqiu County；闽北 → northern Fujian
        if (!zhText) for (size_t i = 0; (i = norm.find(" generation", i)) != string::npos; i += 11) {      // T3 generation → T3代；BC3F2 generations
            size_t b = i, e = i + 11; while (b && (isUp(norm[b - 1]) || isDg(norm[b - 1]))) --b; if (i - b < 2 || i - b > 6 || !isUp(norm[b]) || !isDg(norm[i - 1]) || (b && isWd(norm[b - 1])) || !strchr("TFMBS", norm[b])) continue; if (e < norm.size() && norm[e] == 's') ++e; if (e < norm.size() && isAl(norm[e])) continue; string t = sub(b, i) + "代"; add(b, e, t, {t, sub(b, i) + " 代"}, false); }
        if (!zhText) {                                                                              // at jointing, heading and mature stages → 拔节期、抽穗期和成熟期
            static const std::unordered_map<string, std::pair<const char*, bool>> stage = {{"seedling", {"苗期", 0}}, {"tillering", {"分蘖期", 1}}, {"jointing", {"拔节期", 1}}, {"elongation", {"拔节期", 0}}, {"booting", {"孕穗期", 1}}, {"heading", {"抽穗期", 1}}, {"flowering", {"开花期", 0}}, {"anthesis", {"开花期", 1}}, {"filling", {"灌浆期", 1}}, {"grain-filling", {"灌浆期", 1}}, {"milk", {"乳熟期", 1}}, {"milky", {"乳熟期", 1}}, {"dough", {"蜡熟期", 1}}, {"mature", {"成熟期", 0}}, {"maturity", {"成熟期", 0}}, {"maturation", {"成熟期", 0}}, {"ripening", {"成熟期", 0}}, {"harvest", {"收获期", 0}}, {"harvesting", {"收获期", 0}}, {"regreening", {"返青期", 1}}, {"greening", {"返青期", 1}}, {"wintering", {"越冬期", 1}}, {"overwintering", {"越冬期", 1}}, {"budding", {"现蕾期", 1}}, {"squaring", {"现蕾期", 1}}, {"podding", {"结荚期", 1}}, {"silking", {"吐丝期", 1}}, {"tasseling", {"抽雄期", 1}}, {"fruiting", {"结果期", 0}}, {"larval", {"幼虫期", 1}}, {"pupal", {"蛹期", 1}}, {"nymphal", {"若虫期", 1}}, {"egg", {"卵期", 0}}, {"adult", {"成虫期", 0}}};
            const string l = lower(norm); for (const char* w : {" stage", " period"}) for (size_t i = 0, n = strlen(w); (i = l.find(w, i)) != string::npos; i += n) {
                size_t e = i + n; if (e < l.size() && l[e] == 's') ++e; if (e < l.size() && isAl(l[e])) continue; struct W { size_t b, e; const char* z; }; vector<W> v; bool sure = false; size_t p = i;
                for (;;) { size_t b = p; while (b && (isLo(l[b - 1]) || l[b - 1] == '-')) --b; if (b == p) break; auto it = stage.find(l.substr(b, p - b)); if (it == stage.end()) break; size_t b2 = b; if (it->first == "filling" && b > 5 && !l.compare(b - 6, 6, "grain ")) b2 = b - 6; if (it->first == "elongation" && b > 4 && !l.compare(b - 5, 5, "stem ")) b2 = b - 5; v.push_back({b2, p, it->second.first}); sure |= it->second.second; b = b2; size_t q = string::npos; for (const char* s : {", and ", " and ", ", or ", " or ", ", ", " to ", "/"}) if (size_t m = strlen(s); b >= m && !l.compare(b - m, m, s)) { q = b - m; break; } if (q == string::npos) break; p = q; }
                if (v.size() < 2 || !sure) continue; for (size_t k = 0; k < v.size(); ++k) { string z = v[k].z; add(v[k].b, k ? v[k].e : e, z, {z, z.substr(0, z.size() - 3)}, false); } } }
        if (!zhText) if (const string l = lower(norm); has(l, "rhizospher")) for (size_t i = 0; (i = l.find("bulk", i)) != string::npos; i += 4) {      // rhizosphere and bulk of sandy soil：bulk 单用也指非根际
            size_t e = i + 4; if ((i && isWd(l[i - 1])) || (e < l.size() && isWd(l[e]))) continue; bool no = false; for (const char* w : {" density", " soil", " phase", " sampl", " segreg", " weight", " volume"}) no |= !l.compare(e, strlen(w), w); if (!no) add(i, e, "非根际", {"非根际"}, false); }
        if (!zhText) for (auto& p : pinyin::cultivarsEn(norm)) add(p.beg, p.end, p.to, p.ok, isAl(p.to[0]));      // Jimai 22 → 济麦22
        if (!zhText) for (auto& p : pinyin::placesEn(norm)) add(p.beg, p.end, p.to, p.ok, false);      // Fengqiu County, Henan → 封丘县
        if (zhText && waspText(norm)) for (auto& w : {std::array<const char*, 4>{"子代成蜂", "offspring adult wasps", "adult offspring", "progeny"}, {"成蜂", "adult wasps", "adult parasitoid", "adults"}, {"雌蜂", "female wasps", "female parasitoid", "females"}, {"雄蜂", "male wasps", "male parasitoid", "males"}}) for (size_t k = 0, n = strlen(w[0]); (k = norm.find(w[0], k)) != string::npos; k += n) { string t = w[1]; add(k, k + n, t, {t, t.substr(0, t.size() - 1), w[2], w[3]}, false); }      // 论文讲寄生蜂时，“成蜂”不是 adult bees
        if (zhText) for (auto& c : pinyin::cultivars(norm)) { string t = c.to, u = t; size_t k = t.find(' '); if (k != string::npos) u.erase(k, 1); add(c.beg, c.end, t, k == string::npos ? vector<string>{t} : vector<string>{t, u, t.substr(0, k) + " No. " + t.substr(k + 1), t.substr(0, k) + "-" + t.substr(k + 1)}, true); }      // 济麦22 → Jimai 22
        if (zhText) {                                                                               // 论文自带的对照：定义处整体换成外文，其他地方按同一个名字译
            struct G { size_t b, e; string t; bool latin; string z; }; vector<G> v;
            for (auto& x : pairs(norm)) for (auto& g : known.gloss) if (size_t n = g.first.size(); x.name >= n && !norm.compare(x.name - n, n, g.first) && !x.to.compare(0, g.second.size(), g.second)) { size_t b = x.name - n; for (auto& q : v) if (b < q.e) b = string::npos; if (b != string::npos) v.push_back({b, x.end, x.to, x.latin, g.first}); break; }
            for (size_t i = 0; i < v.size();) {                                                     // 一长串“中文名(学名) 菌株号、……和……”合成一项，免得漏掉
                size_t j = i; string t; auto code = [&](size_t a) { size_t k = a; while (k < norm.size() && (isAl(norm[k]) || isDg(norm[k]) || norm[k] == '-' || norm[k] == '.')) ++k; return k; };
                size_t end = 0; for (;; ++j) { size_t a = v[j].e, q = a; while (q < norm.size() && norm[q] == ' ') ++q; size_t k = code(q); end = a; string one = v[j].t; if (k > q + 2 && isUp(norm[q]) && isDg(norm[k - 1])) one += " " + norm.substr(q, k - q), end = k;
                    if (j + 1 < v.size()) { string gap = trim(norm.substr(end, v[j + 1].b > end ? v[j + 1].b - end : 0)); if (v[j].latin && v[j + 1].latin && (gap == "、" || gap == "," || gap == "和" || gap == "及" || gap == "以及" || gap == "与")) { t += one + ", "; continue; } }
                    t += (j > i ? "and " : "") + one; break; }
                if (j - i >= 2) add(v[i].b, end, t, {t}, true); else for (size_t k = i; k <= j; ++k) { vector<string> ok{v[k].t}; size_t p = v[k].t.find(" ("); if (p != string::npos) ok.push_back(v[k].t.substr(0, p) + " " + v[k].t.substr(p + 2, v[k].t.size() - p - 3)); size_t n0 = r.size(); string cm = v[k].latin ? common(v[k].z) : "", full = v[k].t; if (size_t q = norm.find(v[k].t, v[k].b); v[k].latin && q < v[k].e) { size_t f = q + v[k].t.size(); while (f < v[k].e && norm[f] != ')' && norm.compare(f, 3, "）")) ++f; full = trim(norm.substr(q, f - q)); } string to = cm.empty() ? full : cm + " (" + full + ")"; add(v[k].b, v[k].e, to, ok, true);      // 有通用俗名的：brown planthopper (Nilaparvata lugens)
                     if (v[k].latin && r.size() > n0) { r.back().def = "pathogen|agent|shiitake mushroom|shiitake|button mushroom|straw mushroom|oyster mushroom|lion's mane mushroom|brewer's yeast|baker's yeast|budding yeast"; auto h = zh.find(v[k].z); if (h != zh.end()) { r.back().def += "|" + lower(enOf(v[k].z, h->second)); for (auto& w : e[h->second].en) r.back().def += "|" + lower(w); } } }
                i = j + 1;
            }
            auto gl = known.gloss; std::stable_sort(gl.begin(), gl.end(), [](auto& a, auto& b) { return a.first.size() > b.first.size(); });
            for (auto& g : gl) for (size_t i = 0; (i = norm.find(g.first, i)) != string::npos; i += g.first.size()) { size_t e = i + g.first.size(); if (isUp(g.second[0]) && !norm.compare(e, 3, "菌") && norm.compare(e, 6, "菌株") && norm.compare(e, 6, "菌丝") && norm.compare(e, 6, "菌落")) e += 3; if (!norm.compare(e, 3, "病") || !norm.compare(e, 3, "属") || !common(g.first).empty()) continue; add(i, e, g.second, {g.second}, isUp(g.second[0])); }
        }
        auto hits = scan(norm, zhText);
        auto variants = [&](const Entry& x) { vector<string> v; for (auto& z : split(x.zh, "；")) { string t = noParen(z); if (!t.empty()) v.push_back(t); if (x.latin && t.size() > 6 && t.compare(t.size() - 3, 3, "属") == 0) v.push_back(t.substr(0, t.size() - 3)); } v.insert(v.end(), x.acc.begin(), x.acc.end()); for (size_t i = 0, n = v.size(); i < n; ++i) if (v[i].size() > 6 && v[i].compare(v[i].size() - 3, 3, "的") == 0) v.push_back(v[i].substr(0, v[i].size() - 3)); return v; };
        // 学名：规则识别；术语库里有中文名的，译成中文名也算对
        string bare = norm; if (zhText) for (char& c : bare) if (c & 0x80) c = '|';      // “优势属为Pseudomonas”：学名紧挨汉字也有词边界
        auto lat = latinNames(bare, &known);
        if (zhText && dict) for (size_t i = 0; i < bare.size();) {                                  // 词典里没有、词尾像属名的外文词（Zymoseptoria）：照抄，不让模型拼错
            if (!isAl(bare[i])) { ++i; continue; } size_t j = i; while (j < bare.size() && (isAl(bare[j]) || isDg(bare[j]) || bare[j] == '-')) ++j; string w = bare.substr(i, j - i); size_t b = i; i = j;
            if (w.size() < 6 || !latinGenus(w) || !dict(lower(w)).empty()) continue; bool in = false; for (auto& x : lat) in |= b < x.end && j > x.beg; if (!in) lat.push_back({b, j, true}); }
        for (auto x : lat) {
            if (!zhText) { bool in = false; for (auto& h : hits) if (h.id >= 0 && h.beg <= x.beg && h.end > x.end && !e[h.id].latin && !e[h.id].soft && !e[h.id].abbr) in = true; if (in) continue; }      // “Fusarium wilt”整个是病名，不拆出属名
            wholeName(norm, x);
            string t = sub(x.beg, x.end); vector<string> ok{t}; int id = find(t); if (id >= 0 && e[id].latin && !zhText) for (auto& v : variants(e[id])) ok.push_back(v);
            add(x.beg, x.end, t, ok, true);
        }
        if (fixes && !zhText) {                                                                    // 改正表：长条目在前；套在里面的短条目也查
            auto v = scan(norm, false, true); std::stable_sort(v.begin(), v.end(), [](const Hit& a, const Hit& b) { return a.end - a.beg > b.end - b.beg; }); vector<int> seen;
            for (auto& h : v) if (std::find(seen.begin(), seen.end(), h.id) == seen.end()) seen.push_back(h.id), fixes->push_back({variants(e[h.id]), &e[h.id].bad, first(e[h.id].zh)});
        }
        for (auto& h : hits) {                                                                     // 术语
            if (h.id < 0) { string t = sub(h.beg, h.end); add(h.beg, h.end, t, {t}, true); continue; }
            const Entry& x = e[h.id]; if (zhText && !x.user) if (auto z = ze.find(sub(h.beg, h.end)); z != ze.end()) { if (!z->second.empty() && norm.compare(h.end, 6, "病菌")) { auto ok = z->second; string t = plural(norm, h.beg, h.end, ok[0]); if (t != ok[0]) ok.push_back(t); add(h.beg, h.end, t, ok, false); } continue; }
            if (x.soft || x.abbr || (zhText && x.enOnly)) continue; if (zhText && x.latin && h.beg >= 3 && !norm.compare(h.beg - 3, 3, "氏")) continue; string src = sub(h.beg, h.end);
            if (zhText && !x.latin && src.size() > 6 && !src.compare(src.size() - 3, 3, "病") && !norm.compare(h.end, 3, "菌") && norm.compare(h.end, 6, "菌株")) {      // “枯萎病菌”没有专条时：病名 + pathogen
                vector<string> ok; for (auto& w : x.en) for (const char* t : {" pathogen", " fung", " bacteri", "-causing", " causing", " caus", " agent"}) ok.push_back(w + t); for (auto& w : x.en) ok.push_back("pathogen of " + w); add(h.beg, h.end + 3, x.en[0] + " pathogen", ok, false); continue; }
            if (zhText) { vector<string> ok = x.en;
                for (auto& w : x.en) if (cjkCount(src) == 2 && w.find(' ') == string::npos) {                 // “接种、定殖、灭菌”也作动词：inoculated、colonizing 都算对
                    size_t n = w.size(); auto cut = [&](const char* suf, std::initializer_list<const char*> to) { size_t k = strlen(suf); if (n > k + 3 && !w.compare(n - k, k, suf)) { for (auto t : to) ok.push_back(w.substr(0, n - k) + t); return true; } return false; };
                    cut("ation", {"ate", "ates", "ated", "ating", "ed", "ing", "e", "es"}) || cut("ing", {"", "s", "ed", "e", "es"}) || cut("sion", {"re", "red", "ring", "res"}) || cut("tion", {"te", "ted", "ting", "tes"}); } string t = x.en.size() > 1 && !x.latin ? x.en[1] : x.en[0]; if (!x.latin) if (string q = plural(norm, h.beg, h.end, t); q != t) ok.push_back(q), t = q; add(h.beg, h.end, t, ok, x.latin); }
            else { vector<string> ok = variants(x); if (x.latin) ok.insert(ok.begin(), src); add(h.beg, h.end, x.latin ? src : first(x.zh), ok, x.latin); }
        }
        if (!zhText && dict) for (size_t i = 0; i < norm.size();) {                                  // 化学名：译文对不上词典时按词典改译
            if (!isLo(norm[i]) || (i && (isWd(norm[i - 1]) || norm[i - 1] == '-'))) { ++i; continue; } size_t j = i; while (j < norm.size() && isLo(norm[j])) ++j;
            if (j < norm.size() && (isWd(norm[j]) || norm[j] == '-')) { i = j; continue; } size_t e = !norm.compare(j, 5, " acid") ? j + 5 : j; string w = sub(i, e);
            auto tail = [](const string& x, const char* t) { size_t n = strlen(t); return x.size() >= n && !x.compare(x.size() - n, n, t); };       // 复合名（sodium chloride、methyl jasmonate）整体交给模型，不拆开核对
            size_t p0 = i; while (p0 > 0 && isLo(norm[p0 - 1 - (norm[p0 - 1] == ' ' && p0 == i)])) p0 -= 1 + (norm[p0 - 1] == ' ' && p0 == i); size_t q0 = e; if (q0 + 1 < norm.size() && norm[q0] == ' ') { ++q0; while (q0 < norm.size() && isLo(norm[q0])) ++q0; }
            string pv = trim(sub(p0, i)), nx = trim(sub(e, q0)); bool salt = false; for (const char* t : {"ide", "ate", "ite", "acid", "ether", "ester", "ase", "glycol", "alcohol", "sodium", "potassium", "calcium"}) salt |= tail(nx, t);
            if (tail(w, "ide") || tail(w, "ate") || tail(w, "ite")) for (const char* t : {"ium", "ic", "yl", "ine", "ous", "ver", "zinc", "iron", "lead", "per", "gen", "ene", "nickel", "cobalt", "mercury", "mono", "di", "an", "in", "um", "ose", "ol", "acid"}) salt |= tail(pv, t);
            if (!salt && find(w) < 0) { auto z = chem(w); if (z.empty() && w.back() == 's') z = chem(w.substr(0, w.size() - 1)); if (!z.empty()) { string t = z[0]; add(i, e, t, z, false); } } i = e; }
        // 基因/菌株编号（MoNte1、ΔMoatg1、HOB3、Rpi-vnt1.1）与大写缩写（EVs → EV）
        static const char* unit[] = {"mL", "kDa", "mM", "pH", "kb", "dB", "kPa", "MPa", "mRNA", "tRNA", "rRNA", "RNAs", "DNA", "RNA", "PCR", "mg", "nM", "NaCl", "MgCl2", "H2O", "CO2", "O2", "USA", "II", "III", "IV", "VI", "VII", "VIII", "IX", "XI"};
        for (size_t i = 0; i < norm.size();) {
            int n; uint32_t c = cp(norm, i, &n);
            if (isDg(norm[i]) && (!i || !(isAl(norm[i - 1]) || isDg(norm[i - 1]) || norm[i - 1] == '.' || norm[i - 1] == '-'))) {      // 数字开头的菌株号：13ID-1
                size_t j = i, k; while (j < norm.size() && isDg(norm[j])) ++j; k = j; while (k < norm.size() && isUp(norm[k])) ++k; size_t q = k + (k < norm.size() && norm[k] == '-');
                if (j - i < 5 && k >= j + 2 && q < norm.size() && isDg(norm[q])) { while (q < norm.size() && isDg(norm[q])) ++q; if (q == norm.size() || !isAl(norm[q])) { string w = sub(i, q); add(i, q, w, {w}, true); i = q; continue; } }
                if (j - i < 3 && k >= j + 2 && (k == norm.size() || !isLo(norm[k]))) { string w = sub(i, k); if (k >= j + 3) add(i, k, w, {w}, true); i = k; continue; } }      // 3HNR
            if (!isAl(norm[i]) && c != 0x394) { i += n; while (isDg(norm[i - 1]) && i < norm.size() && isAl(norm[i])) ++i; continue; }
            size_t b = i, u = 0, l = 0, d = 0, up2 = 0; i += n;
            if (isUp(norm[b])) ++u; else if (isLo(norm[b])) ++l;
            while (i < norm.size() && (isAl(norm[i]) || isDg(norm[i]) || norm[i] == '_' || ((norm[i] == '-' || norm[i] == '.') && i + 1 < norm.size() && (isDg(norm[i + 1]) || (norm[i] == '-' && d + up2 > 0 && isUp(norm[i + 1]))) ))) { if (isUp(norm[i])) ++u, ++up2; else if (isLo(norm[i])) ++l; else if (isDg(norm[i])) ++d; ++i; }
            size_t q = i; if (l == 1 && norm[q - 1] == 's' && u > 1) --q, --l;                     // RNAs → RNA
            bool code = (d && u && q - b > 2) || (up2 && l && q - b > 2) || (u >= 2 && !l && q - b >= 2); string w = sub(b, q);
            for (auto x : unit) if (w == x) code = false; if (size_t h = w.find('-'); h != string::npos && h + 2 == w.size() && w[h + 1] <= '3') for (const char* x : {"mL", "L", "kg", "g", "hm", "ha", "m", "cm", "mol", "min", "d", "h", "s", "a"}) if (!w.compare(0, h, x) && (w[0] != 'L' || (b > 1 && !norm.compare(b - 2, 2, "·")))) code = false;      // mL-1、hm-2 是单位
            if (code && !(q < i && zhText)) { if (w == "H2O2") add(b, i, w, {w, "过氧化氢", "hydrogen peroxide"}, true); else add(b, i, w, {w}, true); }
        }
        std::sort(r.begin(), r.end(), [](const Item& a, const Item& b) { return a.beg < b.beg; });
        if (zhText) for (size_t i = 0; i + 1 < r.size(); ++i) {                                     // 戊唑醇＋水分散粒剂 → tebuconazole water dispersible granules：合成一项，免得一长串药剂占位太多、词序错乱
            Item& a = r[i]; const Item& b = r[i + 1]; if (a.end != b.beg || a.name || b.name || b.end - b.beg < 6 || norm.compare(b.end - 3, 3, "剂")) continue; bool form = false; for (const char* w : {"granule", "powder", "concentrate", "suspension", "emulsion", "solution", "dispersion", "agent", "generator"}) form |= has(b.target, w); if (!form || !isLo(b.target[0])) continue;
            vector<string> ok; for (size_t p = 0; p < a.ok.size() && p < 4; ++p) for (size_t q = 0; q < b.ok.size() && q < 6; ++q) ok.push_back(a.ok[p] + " " + b.ok[q]); a.target += " " + b.target; a.ok = ok; a.end = b.end; r.erase(r.begin() + (long)i + 1); }
        if (zhText) for (auto& x : r) if (!x.name && x.ok.size() > 1) x.ok.erase(std::remove_if(x.ok.begin() + 1, x.ok.end(), [&](const string& w) {      // 原文括号里已有缩写“苯丙氨酸解氨酶（PAL）”，译文里的 PAL 不能证明全称译对了
            if (w.size() < 2 || w == x.target || !std::any_of(w.begin(), w.end(), isUp) || has(w, " ")) return false; for (size_t i = 0; (i = norm.find("(" + w, i)) != string::npos; ++i) if (i + 1 + w.size() >= norm.size() || !isAl(norm[i + 1 + w.size()])) return true; return false; }), x.ok.end());
        if (zhText) for (auto& x : r) if (x.name && (has(x.target, " ") || (x.target.size() > 5 && isUp(x.target[0]) && isLo(x.target[1]) && isLo(x.target.back())))) { int c = 0; for (auto& y : r) c += y.target == x.target; x.need = (c + 1) / 2; if (!has(x.target, " ")) for (auto& y : r) for (size_t i = 0; (i = y.target.find(x.target + " ", i)) != string::npos; ++i) ++x.need; }      // 同一学名出现多次，译文只留一次就是漏译或乱译
        return r;
    }
};

inline bool sameNumbers(const string& a, const string& b) {     // 原文中两位以上的数字是否都保留
    for (size_t i = 0; i < a.size();) { if (!isDg(a[i])) { ++i; continue; } size_t j = i; while (j < a.size() && isDg(a[j])) ++j; if (j - i > 1 && !has(b, a.substr(i, j - i).c_str())) return false; i = j; }
    return true;
}
inline void swapAll(string& r, const char* a, const char* b) { size_t n = strlen(a), m = strlen(b); for (size_t k = 0; (k = r.find(a, k)) != string::npos; k += m) r.replace(k, n, b); }
typedef Glossary::Item Item;
// 英式拼写改美式（国内期刊的英文摘要几乎都用美式）
inline string american(string r) {
    static const char* t[][2] = {{"defence", "defense"}, {"ignalling", "ignaling"}, {"abelled", "abeled"}, {"abelling", "abeling"}, {"odelling", "odeling"}, {"mould", "mold"}, {"grey", "gray"}, {"fibre", "fiber"}, {"olour", "olor"}, {"sulph", "sulf"}, {"tumour", "tumor"}, {"ehaviour", "ehavior"}, {"eighbour", "eighbor"}, {"avour", "avor"}, {"nalyse", "nalyze"}, {"atalyse", "atalyze"}, {"ydrolyse", "ydrolyze"}, {"tilis", "tiliz"}, {"haracteris", "haracteriz"}, {"olonis", "oloniz"}, {"ecognis", "ecogniz"}, {"ptimis", "ptimiz"}, {"inimis", "inimiz"}, {"aximis", "aximiz"}, {"ocalis", "ocaliz"}, {"terilis", "teriliz"}, {"ertilis", "ertiliz"}, {"ummaris", "ummariz"}, {"rganisation", "rganization"}, {"omologue", "omolog"}, {"rthologue", "rtholog"}, {"aralogue", "aralog"}, {"nalogue", "nalog"}, {"centre", "center"}, {"litre", "liter"}, {"aluminium", "aluminum"}, {"oestrogen", "estrogen"}, {"haemo", "hemo"}, {"plough", "plow"}};
    for (auto& x : t) if (has(r, x[0])) for (size_t i = 0, n = strlen(x[0]); (i = r.find(x[0], i)) != string::npos; ++i) { if (!strcmp(x[0], "tilis") && !(i && (r[i - 1] == 'u' || r[i - 1] == 'U')) ) continue; if (!strcmp(x[0], "nalyse") && r[i + n] == 's') continue; if (x[0][n - 1] == 's' && x[0][n - 2] == 'i' && i + n < r.size() && !strchr("eai", r[i + n])) continue; r.replace(i, n, x[1]); } return r;
}
inline bool found(const string& out, const string& lout, const string& w, bool enOut) {
    if (!enOut || cjkCount(w)) {
        if (has(out, w.c_str())) return true;
        if (enOut || w.find(' ') == string::npos || !cjkCount(w)) return false; string k = w; for (size_t i = 0; (i = k.find(' ', i)) != string::npos;) k.erase(i, 1); return has(out, k.c_str());      // RNA 沉默 = RNA沉默
    }
    string k = lower(w); size_t n = k.size(); if (n > 5 && k[n - 1] == 's' && k[n - 2] != 's') k.pop_back(); if (n > 5 && k.back() == 'y') k.pop_back();      // 单复数
    if (enOut) if (string u = american(k); u != k) for (size_t i = 0; (i = lout.find(u, i)) != string::npos; ++i) if (!i || !isAl(lout[i - 1])) return true;
    for (size_t i = 0; (i = lout.find(k, i)) != string::npos; ++i) if (!i || !isAl(lout[i - 1])) return true;
    return false;
}
// 学名译错的两种样子：模型自己编一个中文名放在学名前，“肉毒杆菌（Botrytis cinerea）”；双名只译一半，“大麻sativa”
inline bool badName(const Item& x, const string& out) {
    const string& t = x.target; size_t sp = t.find(' ');
    if (sp != string::npos && !has(out, t.c_str())) { size_t e = t.find(' ', sp + 1); string w = t.substr(sp + 1, e == string::npos ? e : e - sp - 1); if (w.size() > 3 && isLo(w[0]) && has(out, w.c_str())) return true; }
    if (x.open) return false;
    const string k = "（" + t; for (size_t i = 0; (i = out.find(k, i)) != string::npos; i += k.size()) {
        if (!i || !isCjk(cp(out, prevCh(out, i)))) continue; string h = out.substr(0, i); bool ok = false;
        for (size_t j = 1; j < x.ok.size(); ++j) ok |= h.size() >= x.ok[j].size() && !h.compare(h.size() - x.ok[j].size(), x.ok[j].size(), x.ok[j]);
        for (const char* w : {"病", "枯", "疫", "锈", "害", "症", "腐", "真菌", "细菌", "卵菌", "病菌", "病原", "原体", "原物", "原菌", "物种", "新种", "菌株", "植物", "酵母", "线虫", "寄主", "宿主", "属", "菌种", "子囊菌", "担子菌", "内生菌"}) { size_t n = strlen(w); ok |= h.size() >= n && !h.compare(h.size() - n, n, w); }
        if (!ok) return true;
    }
    return false;
}
inline bool satisfied(const Item& x, const string& out, const string& lout, bool enOut) {
    if (!enOut && x.name && badName(x, out)) return false;
    if (x.name && x.target[0] == '(' && has(x.target, ", ")) { string k = out; swapAll(k, "，", ", "); swapAll(k, "（", "("); swapAll(k, "）", ")"); return has(k, x.target.substr(0, x.target.size() - 1).c_str()); }      // 引文：标点可以是全角
    if (enOut && !x.def.empty()) {              // 玉蜀黍平脐蠕孢(Bipolaris maydis)：中文名另译了一遍（多半是编的），学名缩在括号里，不算译对；括号前是“……病菌”或术语库里的俗名才行
        for (auto& w : x.ok) for (size_t i = 0; (i = out.find(w, i)) != string::npos; i += w.size()) {
            if (!i || out[i - 1] != '(') return true; size_t e = i - 1; while (e && out[e - 1] == ' ') --e; if (e && out[e - 1] == 's') --e; string h = lout.substr(0, e);
            for (auto& q : Glossary::split(x.def, "|")) if (q.size() > 3 && h.size() >= q.size() && !h.compare(h.size() - q.size(), q.size(), q)) return true; }
        return false; }
    if (enOut && x.name && isUp(x.target[0]) && (x.need > 1 || has(x.target, " "))) { for (auto& w : x.ok) { int c = 0; for (size_t i = 0; (i = out.find(w, i)) != string::npos; i += w.size()) ++c; if (c >= x.need) return true; } return false; }
    if (!enOut && x.name && x.target.size() < 12 && isUp(x.target[0]) && !has(x.target, " ")) {      // 编号、缩写要整个对上：IDDR 不算 IDD
        bool any = false; for (auto& w : x.ok) for (size_t i = 0; (i = out.find(w, i)) != string::npos; i += w.size()) { any = true; if (w[0] & 0x80) return true; auto al = [](char c) { return isAl(c) || isDg(c); }; char a = i ? out[i - 1] : 0, b = i + w.size() < out.size() ? out[i + w.size()] : 0; if (!(al(a) && isUp(a)) && !(al(b) && b != 's')) return true; } if (any) return false; }
    for (auto& w : x.ok) if (found(out, lout, w, enOut)) return true; return false; }

// 占位：把条目换成模型会原样照抄的代号，译完再还原
inline bool hostDisease(const string& s, const Item& a, const Item& b) {
    if (a.end != b.beg || a.name || b.name || !isLo(a.target[0]) || !(!s.compare(b.end - 3, 3, "病") || !s.compare(b.end - 6, 6, "病菌"))) return false;
    static const std::unordered_map<string, int> H = [] { std::unordered_map<string, int> m; for (auto w : {"水稻", "小麦", "玉米", "大麦", "燕麦", "谷子", "高粱", "大豆", "花生", "油菜", "棉花", "马铃薯", "甘薯", "木薯", "烟草", "甘蔗", "甜菜", "向日葵", "芝麻", "番茄", "辣椒", "茄子", "黄瓜", "西瓜", "甜瓜", "南瓜", "苦瓜", "丝瓜", "冬瓜", "西葫芦", "白菜", "大白菜", "甘蓝", "萝卜", "莴苣", "生菜", "芹菜", "菠菜", "韭菜", "大蒜", "洋葱", "大葱", "生姜", "芋头", "莲藕", "豇豆", "菜豆", "豌豆", "蚕豆", "绿豆", "芦笋", "草莓", "苹果", "梨", "桃", "葡萄", "柑橘", "香蕉", "芒果", "荔枝", "龙眼", "火龙果", "猕猴桃", "樱桃", "蓝莓", "石榴", "枇杷", "杨梅", "番木瓜", "菠萝", "核桃", "板栗", "枸杞", "茶树", "油茶", "橡胶树", "咖啡", "桑树", "杨树", "人参", "三七", "丹参", "百合", "菊花", "月季", "牡丹", "芍药", "兰花", "康乃馨", "百日草", "苜蓿", "香菇", "平菇", "双孢蘑菇", "金针菇"}) m[w] = 1; return m; }();
    return H.count(s.substr(a.beg, a.end - a.beg)) > 0;
}
struct Mask { string text; vector<std::pair<string, string>> code; vector<int> need; };
inline Mask mask(const string& norm, const vector<Item>& ts, const vector<char>& use, bool zhSrc, const char* fmt) {
    Mask m; size_t at = 0;
    for (size_t t = 0; t < ts.size(); ++t) if (use[t]) {
        auto& x = ts[t]; string to = x.target; size_t end = x.end;
        if (zhSrc && t + 1 < ts.size() && use[t + 1] && hostDisease(norm, x, ts[t + 1])) { to += " " + ts[t + 1].target; end = ts[t + 1].end; ++t; }      // 百日草＋炭疽病 → zinnia anthracnose，合用一个代号
        size_t k = 0; while (k < m.code.size() && m.code[k].second != to) ++k;
        if (k == m.code.size()) {
            char b[32]; int n = (int)k + 1;
            do snprintf(b, sizeof b, fmt, n++); while (has(norm, b) || std::any_of(m.code.begin(), m.code.end(), [&](auto& c) { return c.first == b; }));
            m.code.push_back({b, to}); m.need.push_back(0);
        }
        ++m.need[k];
        if (zhSrc && at && at == x.beg) m.text += "的";                 // 相邻术语：X1X2 → X1的X2
        m.text += norm.substr(at, x.beg - at);
        if (!zhSrc && !x.name) for (const char* a : {"A ", "An ", "a ", "an "}) { size_t q = strlen(a); if (m.text.size() >= q && !m.text.compare(m.text.size() - q, q, a) && (m.text.size() == q || m.text[m.text.size() - q - 1] == ' ')) { m.text.resize(m.text.size() - q); break; } }     // a new species → 新种
        if (zhSrc && !m.text.empty() && (isAl(m.text.back()) || isDg(m.text.back()))) m.text += ' ';          // 代号与英文、数字之间留空，免得粘在一起
        m.text += m.code[k].first; at = end; if (zhSrc && at < norm.size() && (isAl(norm[at]) || isDg(norm[at]))) m.text += ' ';
    }
    m.text = trim(m.text + norm.substr(at)); return m;
}
inline string unmask(const Mask& m, const string& r, bool strict = true) {       // 代号缺失时返回空串；strict = false 时能还原几个算几个
    string o; vector<int> got(m.code.size(), 0);
    for (size_t i = 0; i < r.size();) {
        size_t k = m.code.size();
        if (isUp(r[i]) && i && isLo(r[i - 1])) { size_t q = i; while (q < r.size() && isUp(r[q])) ++q; if (q < r.size() && isDg(r[q])) for (auto& c : m.code) if (!r.compare(i, c.first.size(), c.first) && !(i + c.first.size() < r.size() && isDg(r[i + c.first.size()]))) { o += '-'; break; } }
        if (isAl(r[i]) && !(i && (isDg(r[i - 1]) || (isAl(r[i - 1]) && (o.empty() || o.back() != '-'))))) for (k = 0; k < m.code.size(); ++k) {
            const string& c = m.code[k].first; if (r.compare(i, c.size(), c)) continue;
            char nx = i + c.size() < r.size() ? r[i + c.size()] : 0; if (!isDg(nx) && (!isAl(nx) || (nx == 's' && !(i + c.size() + 1 < r.size() && isAl(r[i + c.size() + 1]))))) break;
        }
        if (k < m.code.size()) {
            ++got[k]; bool z = cjkCount(m.code[k].second) > 0;
            if (z) while (!o.empty() && o.back() == ' ') o.pop_back();
            if (z && !o.empty() && (isAl(o.back()) || isDg(o.back()))) o += ' ';
            o += m.code[k].second; i += m.code[k].first.size(); if ((z || o.back() == 's') && i < r.size() && r[i] == 's') ++i;
            if (z) while (i < r.size() && r[i] == ' ' && i + 1 < r.size() && (r[i + 1] & 0x80)) ++i;
        } else o += r[i++];
    }
    size_t ok = 0; for (size_t k = 0; k < m.code.size(); ++k) { if (got[k] > m.need[k] + 1 || (strict && !got[k]) || (!strict && has(o, m.code[k].first.c_str()))) return ""; ok += got[k] > 0; }
    return ok ? o : "";
}

// 通用模型的多义词偏差 → 本学科词义（仅当原文出现对应英文词时修正）
inline string fixSense(const string& src, string r) {
    static const char* t[][3] = {
        {"mediat", "调解", "介导"}, {"pot ", "锅", "盆栽"}, {"challenged", "挑战了", "攻毒接种了"}, {"attenuat", "衰减", "减弱"}, {"enrich", "丰富了", "富集了"}, {"enrich", "地丰富", "地富集"}, {"localiz", "本地化", "定位"}, {"expression", "表情", "表达"}, {"knockout", "淘汰", "敲除"}, {"parasit", "寄生虫", "寄生物"}, {"overwinter", "过冬", "越冬"}, {"mutant", "变种人", "突变体"}, {"candida", "念珠球菌", "念珠菌"},
        {"plant", "工厂", "植物"}, {"plant", "厂房", "植物"}, {"host", "主机", "寄主"}, {"host", "宿主", "寄主"}, {"host", "东道主", "寄主"},
        {"isolate", "隔离株", "分离株"}, {"isolate", "隔离点", "分离株"}, {"isolate", "隔离物", "分离物"}, {"isolate", "隔离", "分离"}, {"isolation", "隔离", "分离"},
        {"strain", "应变", "菌株"}, {"strain", "毒株", "菌株"}, {"culture", "文化", "培养物"}, {"medium", "媒体", "培养基"}, {"media", "媒体", "培养基"}, {"medium", "介质", "培养基"}, {"media", "介质", "培养基"},
        {"lesion", "病变", "病斑"}, {"colony", "殖民地", "菌落"}, {"colonies", "殖民地", "菌落"}, {"race", "种族", "生理小种"}, {"rust", "生锈", "锈病"}, {"rust", "铁锈", "锈病"},
        {"rice", "大米", "水稻"}, {"blight", "枯萎病", "疫病"}, {"gall", "胆汁", "瘿瘤"}, {"smut", "污垢", "黑粉病"}, {"scab", "痂", "疮痂病"}, {"pustule", "脓疱", "疱斑"}, {"primer", "底漆", "引物"}, {"vector", "矢量", "载体"},
        {"infect", "传染", "侵染"}, {"resistan", "耐药性", "抗性"}, {"tissue", "纸巾", "组织"}, {"stem", "干细胞", "茎"}, {"plug", "插头", "菌丝块"}, {"plug", "塞子", "菌丝块"}, {"lawn", "草坪", "菌苔"}, {"crown", "皇冠", "根颈"},
        {"potato", "土豆", "马铃薯"}, {"cap", "盖子", "菌盖"}, {"cap", "帽子", "菌盖"}, {"gills", "鳃", "菌褶"}, {"susceptible", "易感", "感病"}, {"infected", "受感染", "受侵染"}, {"spores", "芽孢", "孢子"}, {"cyst", "囊肿", "包囊"}, {"resistan", "抵抗力", "抗性"}, {"mantle", "地幔", "菌套"}, {"product", "PCR产品", "PCR产物"}, {"two replica", "复制", "重复"}, {"three replica", "复制", "重复"}, {"four replica", "复制", "重复"}, {"five replica", "复制", "重复"}, {"six replica", "复制", "重复"}};
    string s = lower(src);
    const bool contagion = has(s, "infectious disease");
    for (size_t k = 0; (k = r.find("显着", k)) != string::npos;) r.replace(k, 6, "显著");
    if (!has(s, "company") && !has(s, "corporation") && !has(s, "inc.") && !has(s, "ltd")) for (size_t k = 0; (k = r.find("公司", k)) != string::npos;) r.erase(k, 6);   // 学名后被误加的“公司”
    if (has(s, "spore") || has(s, "conidi") || has(s, "sclerot")) for (size_t k = 0; (k = r.find("发芽", k)) != string::npos; k += 6) r.replace(k, 6, "萌发");
    // “处理” 与 “治疗”：非临床语境一律译作处理
    if (has(s, "treat") && !has(s, "patient") && !has(s, "clinic") && !has(s, "therap") && !has(s, "human")) for (size_t k = 0; (k = r.find("治疗", k)) != string::npos; k += 6) r.replace(k, 6, "处理");
    if (has(s, "pepper") && !has(s, "black pepper") && !has(s, "piper") && !has(s, "peppercorn")) for (size_t k = 0; (k = r.find("胡椒", k)) != string::npos; k += 6) r.replace(k, 6, "辣椒");
    if (has(s, "conservation") && (has(s, "terminal") || has(s, "domain") || has(s, "sequence") || has(s, "protein") || has(s, "effector") || has(s, "evolution"))) for (size_t k = 0; (k = r.find("保护", k)) != string::npos; k += 6) if (r.compare(k, 9, "保护性")) r.replace(k, 6, "保守性");
    if (has(s, "spp.")) for (size_t k = 0; (k = r.find("pp.", k)) != string::npos; k += 4) if (!k || r[k - 1] != 's') r.insert(k, "s");      // Listeria spp. 被译成 pp.
    if (has(s, "family") && (has(s, "aceae") || has(s, "genera") || has(s, "genus") || has(s, "taxa") || has(s, "taxon")) && !has(s, "gene famil") && !has(s, "protein famil") && !has(s, "kinase")) for (size_t k = 0; (k = r.find("家族", k)) != string::npos; k += 3) r.replace(k, 6, "科");
    if (has(s, "ntercropping, as")) for (size_t k = 0; (k = r.find("间作为", k)) != string::npos; k += 12) r.replace(k, 9, "间作作为");
    for (auto& x : t) {
        bool w = false; for (size_t k = 0; (k = s.find(x[0], k)) != string::npos; ++k) if (!k || !isAl(s[k - 1])) { w = true; break; }
        if (w && !(x[1] == string("干细胞") && has(s, "stem cell"))) for (size_t k = 0; (k = r.find(x[1], k)) != string::npos; k += strlen(x[2])) r.replace(k, strlen(x[1]), x[2]);
    }
    if (contagion) swapAll(r, "侵染病", "传染病");      // 传染病不是侵染病
    auto any = [&](std::initializer_list<const char*> l) { for (auto w : l) if (has(s, w)) return true; return false; };
    if (has(s, "activit") && !any({"human activ", "anthropogenic", "daily", "social", "outdoor", "farming", "agricultural activ", "economic", "volcan", "physical activ", "microbial activit", "biological activities in", "these activities", "life activit", "vital activit", "feeding activ", "flight activ", "foraging", "management activ", "seismic", "tectonic", "locomot", "mining", "logging", "production activ", "metabolic activities"})) swapAll(r, "活动", "活性");      // 漆酶活动
    if (has(s, "incubat") && !any({"egg", "hatch", "brood"})) swapAll(r, "孵化", "培养");
    if (has(s, "field") && !any({"on-site", "on site", "in situ", "onsite", "spot"})) swapAll(r, "现场", "田间");
    if (has(s, "first report")) for (const char* w : {"第一份报告", "第一次报告", "第一篇报告", "第一个报告", "首份报告"}) swapAll(r, w, "首次报道");
    if (has(s, "review") && !any({"peer review", "peer-review", "reviewer"})) for (const char* w : {"审查", "审阅", "审视"}) swapAll(r, w, "综述");
    if (any({"leaf", "leaves"})) swapAll(r, "叶子", "叶片");
    if (has(s, "scab")) for (const char* w : {"粉状结疮痂病", "粉疮痂病病", "粉状疮痂病", "粉疮痂病"}) if (has(s, "powdery") || has(s, "ongospora")) swapAll(r, w, "粉痂病"); swapAll(r, "疮痂病病", "疮痂病");
    if (has(s, "spawning") && any({"flush", "mushroom", "fruiting", "substrate", "casing"})) swapAll(r, "产卵", "播种");
    if (has(s, " + ")) for (size_t i = 0; (i = r.find(" +", i)) != string::npos; ++i) if (i && (r[i - 1] & 0x80) && i + 2 < r.size() && ((r[i + 2] & 0x80) || (r[i + 2] == ' ' && i + 3 < r.size() && (r[i + 3] & 0x80)))) r.replace(i, r[i + 2] == ' ' ? 3 : 2, "+");
    if (has(s, "resistan") && any({"cultivar", "pathotype", "variet", "breeding", "blast", "oryzae", "xoo ", "rice", "wheat"}) && !any({"antibiotic", "drug", "multidrug", "clinical"})) swapAll(r, "耐药", "抗性");
    swapAll(r, "细胞菌株", "细胞株"); if (has(s, "bran")) { swapAll(r, "米麸", "米糠"); swapAll(r, "大豆麸", "豆皮"); }
    if (has(s, "biomass") && !any({"energy", "fuel", "biofuel", "ethanol", "lignocellul", "feedstock", "refinery"})) swapAll(r, "生物质", "生物量");
    if (any({"larva", "insect", "moth", "beetle", "oviposit", "pupa", "instar", "aphid", "whitefl", "pest", "nymph", "adults of", "female adult", "male adult", ". adult"}) && has(s, "adult") && !any({"patient", "people", "human", "child"})) for (auto& x : {std::pair<const char*, const char*>{"女性成年人", "雌成虫"}, {"男性成年人", "雄成虫"}, {"女性成人", "雌成虫"}, {"男性成人", "雄成虫"}, {"雌性成人", "雌成虫"}, {"雄性成人", "雄成虫"}, {"女性和男性", "雌性和雄性"}, {"成年人", "成虫"}, {"成人", "成虫"}}) swapAll(r, x.first, x.second);
    for (auto& x : {std::pair<const char*, const char*>{"在这项研究中", "本研究中"}, {"这项研究", "本研究"}, {"在本文中", "本文"}, {"生理和生化", "生理生化"}, {"盆栽实验", "盆栽试验"}, {"田间实验", "田间试验"}, {"温室实验", "温室试验"}}) swapAll(r, x.first, x.second);
    for (const char* w : {"水稻", "小麦", "玉米", "番茄", "棉花", "香蕉", "大豆", "马铃薯", "黄瓜", "西瓜", "花生", "油菜", "苹果", "草莓", "烟草", "辣椒", "葡萄", "柑橘"}) swapAll(r, (string(w) + w).c_str(), w);      // rice bakanae → 水稻水稻恶苗病
    for (size_t k = 0; (k = r.find("-yl", k)) != string::npos; ++k) if (k && isDg(r[k - 1]) && (k + 3 >= r.size() || !isAl(r[k + 3]))) r.replace(k, 3, "-基");      // 哌嗪-1-yl
    return r;
}
// 通用模型不认识的专业动词/说法 → 先换成它能理解的英文同义说法
inline string plainEnglish(string s) {
    static const char* t[][2] = {
        {"overwinters as", "overwinters in the form of"}, {"overwinter as", "overwinter in the form of"}, {"overwintered as", "overwintered in the form of"}, {"oversummer", "survive the summer"}, {"oversummers", "survives the summer"},
        {"encyst", "form cysts"}, {"encysts", "forms cysts"}, {"encysted", "formed cysts"}, {"until runoff", "until the liquid drips off"}, {"until run-off", "until the liquid drips off"}, {"to runoff", "until the liquid drips off"},
        {"days post inoculation", "days after inoculation"}, {"days post-inoculation", "days after inoculation"}, {"hours post inoculation", "hours after inoculation"}, {"hours post-inoculation", "hours after inoculation"}, {"dpi", "days after inoculation"}, {"hpi", "hours after inoculation"},
        {"reisolating", "isolating again"}, {"reisolated", "isolated again"}, {"re-isolated", "isolated again"}, {"sporulates", "produces spores"}, {"sporulate", "produce spores"}, {"sporulated", "produced spores"}, {"parasitizes", "is parasitic on"}, {"parasitize", "are parasitic on"}, {"showed reduced", "showed lower"}, {"exhibited reduced", "showed lower"}, {"displayed reduced", "showed lower"}, {"complemented with", "supplemented with"}};
    for (auto& x : t) for (size_t k = 0, n = strlen(x[0]); (k = s.find(x[0], k)) != string::npos;) {
        if ((k && (isAl(s[k - 1]) || (s[k - 1] == '-' && x[0][n - 1] != 'd'))) || (k + n < s.size() && (isAl(s[k + n]) || isDg(s[k + n])))) { k += n; continue; }
        if (!strcmp(x[0], "dpi") || !strcmp(x[0], "hpi")) { size_t j = k; while (j && s[j - 1] == ' ') --j; if (!j || !isDg(s[j - 1])) { k += n; continue; } if (j == k) { s.insert(k, " "); ++k; } }   // 仅 “3 dpi” 这种用法
        s.replace(k, n, x[1]); k += strlen(x[1]);
    }
    return s;
}

inline string applyFixes(string r, const vector<Glossary::Fix>& fx) {      // 错误译法 → 标准译名（译文别处的正确译名不动）
    for (auto& f : fx) for (auto& b : *f.bad) {
        bool other = false; for (auto& g : fx) if (&g != &f) for (auto& w : g.ok) if (has(w, b.c_str())) other = true;
        if (other) continue;
        for (size_t k = 0; (k = r.find(b, k)) != string::npos;) {
            bool in = false; for (auto& w : f.ok) { size_t q = w.find(b); if (q != string::npos && k >= q && r.compare(k - q, w.size(), w) == 0) in = true; }     // 错译恰是正译的一部分
            if (in) { k += b.size(); continue; } r.replace(k, b.size(), f.to); k += f.to.size();
        }
    }
    return r;
}
// 编号、基因名抄错一位（Lmo0175 → Lmo015）：原文里只有一个差一个字符的编号时，改回来
inline string fixCodes(const string& src, string r) {
    auto toks = [](const string& s) { vector<std::pair<size_t, string>> v; for (size_t i = 0; i < s.size();) { if (!isAl(s[i]) && !isDg(s[i])) { ++i; continue; } size_t j = i; bool d = false, a = false; while (j < s.size() && (isAl(s[j]) || isDg(s[j]))) d |= isDg(s[j]), a |= isAl(s[j]), ++j; if (d && a && isAl(s[i]) && j - i >= 4) v.push_back({i, s.substr(i, j - i)}); i = j; } return v; };
    auto alike = [](const string& a, const string& b) { size_t n = a.size(), m = b.size(); if (n + 1 < m || m + 1 < n) return false; size_t i = 0; while (i < n && i < m && a[i] == b[i]) ++i; size_t k = 0; while (k < n - i && k < m - i && a[n - 1 - k] == b[m - 1 - k]) ++k; return n - i - k <= 1 && m - i - k <= 1; };
    auto S = toks(src), T = toks(r); for (size_t t = T.size(); t--;) { bool in = false; const string* to = nullptr; int c = 0; for (auto& x : S) { in |= x.second == T[t].second; if (alike(x.second, T[t].second) && !(to && *to == x.second)) to = &x.second, ++c; } if (!in && c == 1) r.replace(T[t].first, T[t].second.size(), *to); }
    return r;
}
// 整词替换，保留句首大写
inline void swapWord(string& r, const char* a, const char* b) {
    size_t n = strlen(a), m = strlen(b); for (size_t k = 0; k + n <= r.size(); ++k) { if ((r[k] | 32) != (a[0] | 32) || (isUp(a[0]) && !isUp(r[k])) || r.compare(k + 1, n - 1, a + 1) || (k && isAl(r[k - 1])) || (k + n < r.size() && isAl(r[k + n]))) continue; bool up = isUp(r[k]); r.replace(k, n, b); if (up && isLo(r[k])) r[k] -= 32; k += m - 1; }
}
// 中译英：通用模型在本学科固定译偏的词。第一列是原文条件：a&b 都要有，!c 不能有，a/b 有一个即可
struct EnFix { const char *cond, *bad, *good; };
inline bool condOk(const string& src, const char* c) {
    bool ok = true; for (auto& t : Glossary::split(c, "&")) { bool neg = t[0] == '!', any = false; for (auto& w : Glossary::split(neg ? t.substr(1) : t, "/")) any |= has(src, w.c_str()); ok &= any != neg; } return ok;
}
inline const vector<EnFix>& enFixes() {
    static const vector<EnFix> t = {
        {"暹罗", "Siamese Colletotrichum", "Colletotrichum"}, {"暹罗", "Siam Colletotrichum", "Colletotrichum"}, {"黑胫病&马铃薯/油菜", "black shank", "blackleg"}, {"挂膜", "hanging film", "biofilm formation"}, {"挂膜", "film hanging", "biofilm formation"}, {"挂膜", "film-hanging", "biofilm formation"}, {"回收率", "recovery rate", "recovery"}, {"回收率", "recovery rates", "recoveries"}, {"表明/显示/发现/证明/说明", "trials shows that", "trials show that"}, {"表明/显示/发现/证明/说明", "trials indicates that", "trials indicate that"}, {"表明/显示/发现/证明/说明", "experiments shows that", "experiments show that"}, {"表明/显示/发现/证明/说明", "experiments indicates that", "experiments indicate that"}, {"表明/显示/发现/证明/说明", "tests shows that", "tests show that"}, {"表明/显示/发现/证明/说明", "tests indicates that", "tests indicate that"}, {"表明/显示/发现/证明/说明", "results shows that", "results show that"}, {"表明/显示/发现/证明/说明", "results indicates that", "results indicate that"}, {"表明/显示/发现/证明/说明", "studies shows that", "studies show that"}, {"表明/显示/发现/证明/说明", "studies indicates that", "studies indicate that"}, {"表明/显示/发现/证明/说明", "assays shows that", "assays show that"}, {"表明/显示/发现/证明/说明", "assays indicates that", "assays indicate that"}, {"表明/显示/发现/证明/说明", "analyses shows that", "analyses show that"}, {"表明/显示/发现/证明/说明", "analyses indicates that", "analyses indicate that"}, {"亚硝态氮", "sub-nitrate nitrogen", "nitrite nitrogen"}, {"亚硝态氮", "nitrous nitrogen", "nitrite nitrogen"}, {"亚硝态氮", "nitrosyl nitrogen", "nitrite nitrogen"},
        {"抗性/抗药性/抗病/耐药", "adversarial", "resistance"}, {"抗性&!对峙", "confrontation", "resistance"}, {"暹罗", "Siam spindle Colletotrichum", "Colletotrichum"}, {"荚膜", "pod", "capsule"}, {"荚膜", "pods", "capsules"},
        {"扩增", "expand", "amplify"}, {"扩增", "expands", "amplifies"}, {"扩增", "expanded", "amplified"}, {"扩增", "expanding", "amplifying"}, {"扩增", "expansion", "amplification"}, {"条带", "strip", "band"}, {"条带", "strips", "bands"},
        {"防效/防治效果/防治效", "anti-effect", "control efficacy"}, {"防效/防治效果", "anti-efficacy", "control efficacy"}, {"防效/防治效果", "anti-effectiveness", "control efficacy"}, {"防效/防治效果", "prevention and control effect", "control efficacy"}, {"防效/防治效果", "prevention and control effects", "control effects"}, {"防效/防治效果", "prevention and treatment effect", "control efficacy"}, {"防效/防治效果", "prevention and treatment effects", "control effects"}, {"防效/防治效果", "prevention effect", "control efficacy"}, {"防效/防治效果", "disease prevention and control efficacy", "control efficacy"},
        {"防治", "prevention and treatment", "prevention and control"}, {"防治", "prevent and treat", "prevent and control"}, {"防治", "preventing and treating", "preventing and controlling"},
        {"生防", "bioprotective", "biocontrol"}, {"生防", "biopreventive", "biocontrol"}, {"生防", "biodefense", "biocontrol"}, {"生防", "bioprevention", "biocontrol"}, {"生防", "biological prevention", "biological control"}, {"生防", "bioprotection", "biocontrol"}, {"生防", "biosecurity", "biocontrol"}, {"生防", "bio-defense", "biocontrol"}, {"生防", "bio-prevention", "biocontrol"}, {"生防", "prophylactic", "biocontrol"}, {"生防", "bio-control", "biocontrol"}, {"生防", "bio-proof", "biocontrol"}, {"生防", "bioproof", "biocontrol"}, {"生防", "bio-prophylaxis", "biocontrol"}, {"生防", "bio-prophylactic", "biocontrol"}, {"生防", "prophylaxis", "biocontrol"}, {"枣&!椰枣/海枣", "date trees", "jujube trees"}, {"枣&!椰枣/海枣", "date tree", "jujube tree"}, {"枣&!椰枣/海枣", "date fruit", "jujube fruit"}, {"枣&!椰枣/海枣", "date fruits", "jujube fruits"}, {"枣&!椰枣/海枣", "dates", "jujubes"}, {"枣&!椰枣/海枣", "date orchard", "jujube orchard"}, {"枣&!椰枣/海枣", "date orchards", "jujube orchards"},
        {"侵染&!虫", "infest", "infect"}, {"侵染&!虫", "infests", "infects"}, {"侵染&!虫", "infested", "infected"}, {"侵染&!虫", "infesting", "infecting"}, {"侵染&!虫", "infestation", "infection"}, {"侵染&!虫", "infestations", "infections"}, {"侵染&!虫", "infestion", "infection"},
        {"分离&菌/病原/病毒/样品&!色谱/层析/柱/过滤/离心/性状", "separated", "isolated"}, {"分离&菌/病原/病毒/样品&!色谱/层析/柱/过滤/离心/性状", "separate", "isolate"}, {"分离&菌/病原/病毒/样品&!色谱/层析/柱/过滤/离心/性状", "separation", "isolation"},
        {"登录号", "login number", "accession number"}, {"登录号", "login numbers", "accession numbers"}, {"登录号", "login", "accession"},
        {"平板", "tablet", "plate"}, {"平板", "tablets", "plates"}, {"平板", "flat-plate", "plate"}, {"平板", "flat", "plate"}, {"平板", "flats", "plates"},
        {"运动能力/运动性&菌", "exercise ability", "motility"}, {"运动能力/运动性&菌", "athletic ability", "motility"}, {"运动能力/运动性&菌", "movement ability", "motility"}, {"运动能力/运动性&菌", "ability to exercise", "motility"}, {"运动能力/运动性&菌", "ability to move", "motility"}, {"运动能力/运动性&菌", "exercise capacity", "motility"}, {"运动能力/运动性&菌", "motor ability", "motility"}, {"运动能力/运动性&菌", "mobility", "motility"}, {"运动能力/运动性&菌", "sports ability", "motility"},
        {"灌根", "rooting", "root irrigation"}, {"种皮", "seed skin", "seed coat"}, {"种皮", "seed skins", "seed coats"}, {"石油烃", "oil hydrocarbon", "petroleum hydrocarbon"}, {"石油烃", "oil hydrocarbons", "petroleum hydrocarbons"},
        {"串联质谱", "cascade mass spectrometry", "tandem mass spectrometry"}, {"串联质谱", "series mass spectrometry", "tandem mass spectrometry"}, {"规律&!法律/定律", "law", "pattern"}, {"规律&!法律/定律", "laws", "patterns"}, {"规律&!法律/定律", "rule", "pattern"}, {"规律&!法律/定律", "rules", "patterns"},
        {"多基因&!性状/控制/遗传", "polygenic", "multi-gene"}, {"多基因&!性状/控制/遗传", "polygenetic", "multi-gene"}, {"吐温", "twain", "Tween"}, {"吐温", "Twain", "Tween"}, {"促生", "progeneration", "growth promotion"}, {"促生", "proliferative", "growth-promoting"}, {"促生", "promoting birth", "growth promotion"},
        {"抑菌圈", "bacteriostatic circle", "inhibition zone"}, {"抑菌圈", "bacteriostatic ring", "inhibition zone"}, {"抑菌圈", "antibacterial circle", "inhibition zone"}, {"保幼激素", "infant hormone", "juvenile hormone"}, {"保幼激素", "infant hormones", "juvenile hormones"},
        {"接种", "seeding", "inoculation"}, {"结实", "bearing fruit", "fruiting"}, {"出菇", "mushroom emergence", "fruiting"}, {"褐变", "brown change", "browning"}, {"茎", "stalk rot", "stem rot"}, {"", "can not", "cannot"}, {"柯赫/科赫", "Koch's law", "Koch's postulates"}, {"柯赫/科赫", "Koch's Law", "Koch's postulates"}, {"柯赫/科赫", "Koch law", "Koch's postulates"}, {"柯赫/科赫", "Koch's rule", "Koch's postulates"}, {"柯赫/科赫", "Koch's rules", "Koch's postulates"},
        {"金针菇", "golden needle mushrooms", "Flammulina velutipes"}, {"金针菇", "golden needle mushroom", "Flammulina velutipes"}, {"猴头菇", "monkey head mushrooms", "Hericium erinaceus"}, {"猴头菇", "monkey head mushroom", "Hericium erinaceus"}, {"杏鲍菇", "apricot abalone mushrooms", "Pleurotus eryngii"}, {"杏鲍菇", "apricot abalone mushroom", "Pleurotus eryngii"}, {"茶树菇", "tea tree mushrooms", "Cyclocybe aegerita"}, {"茶树菇", "tea tree mushroom", "Cyclocybe aegerita"}, {"鸡腿菇", "chicken leg mushrooms", "Coprinus comatus"}, {"鸡腿菇", "chicken leg mushroom", "Coprinus comatus"}, {"半致死/致死中", "half-lethal", "median lethal"}, {"半致死/致死中", "half lethal", "median lethal"}, {"半致死/致死中", "semi-lethal", "median lethal"}, {"离体叶", "ex vivo", "detached"}, {"牛肉膏", "beef paste", "beef extract"}, {"牛肉膏", "beef cream", "beef extract"}, {"", "fungi mycelial", "fungal mycelial"}, {"分离物/分离株", "separator", "isolate"}, {"分离物/分离株", "separators", "isolates"}, {"位&氨基酸/残基/位点", "bits", "positions"}, {"位&氨基酸/残基/位点", "bit", "position"}, {"柯赫/科赫", "Kochian law", "Koch's postulates"}, {"柯赫/科赫", "Koch's rule", "Koch's postulates"}, {"流动相", "flow phase", "mobile phase"}, {"β", "beta", "β"}, {"α", "alpha", "α"}, {"γ&!射线/辐", "gamma", "γ"}, {"病菌/病原&!病毒&!噬菌体", "virus", "pathogen"}, {"病菌/病原&!病毒&!噬菌体", "viruses", "pathogens"}, {"病菌/病原", "this bacteria are", "this pathogen is"}, {"病菌/病原", "this bacteria is", "this pathogen is"}, {"", "this bacteria are", "this bacterium is"}, {"", "this bacteria is", "this bacterium is"}, {"病菌/病原", "this bacteria was", "this pathogen was"}, {"", "this bacteria was", "this bacterium was"}, {"病菌/病原", "this bacteria were", "this pathogen was"}, {"", "this bacteria were", "this bacterium was"}, {"病菌/病原", "this bacteria has", "this pathogen has"}, {"病菌/病原", "this bacteria have", "this pathogen has"},
        {"抑菌&!抑菌剂/细菌", "bacteriostatic", "antimicrobial"}, {"抑菌率", "bacteriostatic rate", "inhibition rate"}, {"抑菌率", "bacteriostatic rates", "inhibition rates"}, {"抑菌率", "antimicrobial rate", "inhibition rate"}, {"抑菌率", "antimicrobial rates", "inhibition rates"}, {"抑菌率", "antibacterial rate", "inhibition rate"}, {"抑菌率", "antibacterial rates", "inhibition rates"}, {"抑菌率", "antifungal rate", "inhibition rate"}, {"重寄生", "re-parasitic", "mycoparasitic"}, {"重寄生", "reparasitic", "mycoparasitic"}, {"重寄生", "re-parasitism", "mycoparasitism"}, {"重寄生", "reparasitism", "mycoparasitism"}, {"重寄生", "heavy parasitic", "mycoparasitic"}, {"重寄生", "heavy parasitism", "mycoparasitism"}, {"重寄生", "re-parasite", "mycoparasite"}, {"根腐", "root corruption", "root rot"}, {"根腐", "root decay", "root rot"}, {"根腐", "root rotting", "root rot"}, {"茎腐/茎基腐", "stem corruption", "stem rot"}, {"腐霉&!酸", "rot mold", "Pythium"}, {"草酸盐", "oxalic acid salt", "oxalate"}, {"草酸盐", "oxalic acid salts", "oxalates"}, {"原生质/原生质体", "protoplasm", "protoplast"}, {"原生质/原生质体", "protoplasts conversion", "protoplast transformation"}, {"原生质/原生质体", "protoplast conversion", "protoplast transformation"}, {"回接", "back-connection", "re-inoculation"}, {"龄&虫", "age larvae", "instar larvae"}, {"龄&虫", "years old", "instar"}, {"嫁接", "graft connection", "grafting"}, {"拮抗", "antagonizing bacteria", "antagonistic bacteria"}, {"转化子", "converter", "transformant"}, {"转化子", "converters", "transformants"}, {"敲除", "knock-out", "knockout"},
        {"寄生蜂", "parasitic bee", "parasitoid wasp"}, {"寄生蜂", "parasitic bees", "parasitoid wasps"}, {"寄生蜂", "parasite bee", "parasitoid wasp"}, {"寄生蜂", "parasitic wasps bees", "parasitoid wasps"}, {"毒性&锈菌/白粉菌/生理小种/毒性基因/毒性频率/毒性谱", "toxicity", "virulence"}, {"毒性&锈菌/白粉菌/生理小种/毒性基因/毒性频率/毒性谱", "toxicological", "virulence"}, {"毒性&锈菌/白粉菌/生理小种/毒性基因/毒性频率/毒性谱", "toxic", "virulent"}, {"速效", "fast-acting", "available"}, {"速效", "quick-acting", "available"}, {"速效", "rapid-acting", "available"}, {"分离&菌/病原/疫霉&!性状/遗传/后代", "segregation", "isolation"}, {"分离&菌/病原/疫霉&!性状/遗传/后代", "Segregation", "Isolation"}, {"冗余分析", "redundant analysis", "redundancy analysis"}, {"冗余分析", "Redundant analysis", "Redundancy analysis"}, {"水平", "at the genera level", "at the genus level"}, {"水平", "At the genera level", "At the genus level"}, {"菌门", "fungal gate", "fungal phylum"}, {"菌门", "bacterial gate", "bacterial phylum"}, {"门", "fungal gates", "fungal phyla"}, {"脱毒", "detoxification seedling", "virus-free seedling"}, {"脱毒", "detoxified seedlings", "virus-free seedlings"}, {"脱毒", "detoxification seedlings", "virus-free seedlings"}, {"脱毒", "detoxified seedling", "virus-free seedling"}, {"脱毒", "detoxified", "virus-free"}, {"我国", "our country", "China"}, {"我国", "Our country", "China"}, {"我国", "our country's", "China's"},
        {"菌株", "Breed", "Strain"}, {"菌株", "breed", "strain"}, {"菌株", "breeds", "strains"}, {"感病", "susceptible's", "diseased"},
        {"条带", "stripes", "bands"}, {"条带", "stripe", "band"},
        {"共生", "symbiosis bacteria", "symbiotic bacteria"}, {"共生", "symbiosis bacterial", "symbiotic bacterial"}, {"共生", "symbiosis fungi", "symbiotic fungi"}, {"共生", "symbiosis microbe", "symbiotic microbe"}, {"基因&聚合&!聚合酶/聚合物", "polymerization", "pyramiding"}, {"毒性&致病型/毒性分化/毒力频率&!杀/药剂", "toxic differentiation", "virulence differentiation"}, {"毒性&致病型/毒性分化/毒力频率&!杀/药剂", "toxicity differentiation", "virulence differentiation"}, {"大田", "Daejeon", "open-field"}, {"土壤养分/养分/有效", "effective nutrient", "available nutrient"}, {"土壤养分/养分/有效", "effective nutrients", "available nutrients"}, {"脲酶", "urea activity", "urease activity"},
        {"门分类/门水平/门的水平/门级", "the gate", "phylum"}, {"门分类/门水平/门的水平/门级", "gate level", "phylum level"}, {"", "On phylum level", "At the phylum level"}, {"", "on phylum level", "at the phylum level"}, {"", "On the phylum level", "At the phylum level"}, {"", "on the phylum level", "at the phylum level"}, {"", "at phylum level", "at the phylum level"}, {"", "At phylum level", "At the phylum level"}, {"", "On genus level", "At the genus level"}, {"", "on genus level", "at the genus level"}, {"", "On the genus level", "At the genus level"}, {"", "on the genus level", "at the genus level"}, {"", "at genus level", "at the genus level"}, {"", "At genus level", "At the genus level"}, {"", "On family level", "At the family level"}, {"", "on family level", "at the family level"}, {"", "On the family level", "At the family level"}, {"", "on the family level", "at the family level"}, {"", "at family level", "at the family level"}, {"", "At family level", "At the family level"}, {"", "On order level", "At the order level"}, {"", "on order level", "at the order level"}, {"", "On the order level", "At the order level"}, {"", "on the order level", "at the order level"}, {"", "at order level", "at the order level"}, {"", "At order level", "At the order level"}, {"", "On class level", "At the class level"}, {"", "on class level", "at the class level"}, {"", "On the class level", "At the class level"}, {"", "on the class level", "at the class level"}, {"", "at class level", "at the class level"}, {"", "At class level", "At the class level"}, {"", "On species level", "At the species level"}, {"", "on species level", "at the species level"}, {"", "On the species level", "At the species level"}, {"", "on the species level", "at the species level"}, {"", "at species level", "at the species level"}, {"", "At species level", "At the species level"}, {"门分类", "classification level of phylum", "phylum level"}, {"门分类", "door classification", "phylum classification"},
        {"瞬时", "instantaneous silencing", "transient silencing"}, {"瞬时", "Instantaneous silencing", "Transient silencing"}, {"瞬时", "instantaneously silencing", "transiently silencing"}, {"瞬时", "Instantaneously silencing", "Transiently silencing"}, {"瞬时", "instantaneously silenced", "transiently silenced"}, {"瞬时", "instantaneous expression", "transient expression"}, {"瞬时", "Instantaneous expression", "Transient expression"}, {"瞬时", "instantaneously expressed", "transiently expressed"}, {"过表达/超表达/超量表达", "overexpressed plants", "overexpression plants"}, {"过表达/超表达/超量表达", "overexpressed lines", "overexpression lines"}, {"过表达/超表达/超量表达", "overexpressed strains", "overexpression strains"},
        {"处理&!加工/图像/数据/信号/信息/语言/文本/软件/处理时间/猎物", "processing", "treatment"}, {"处理时间&捕食/猎物/功能反应/搜寻/攻击", "processing time", "handling time"}, {"处理时间&捕食/猎物/功能反应/搜寻/攻击", "treatment time", "handling time"}, {"处理时间&捕食/猎物/功能反应/搜寻/攻击", "processing times", "handling times"}, {"有机磷&土壤/无机磷/全磷/总磷&!农药/杀虫剂/残留", "organophosphorus", "organic phosphorus"}, {"菌门/真菌门", "fungal portals", "fungal phyla"}, {"菌门/真菌门", "bacterial portals", "bacterial phyla"}, {"虫株", "worm strains", "strains"}, {"虫株", "worm strain", "strain"}, {"虫株", "insect strains", "strains"}, {"虫株", "insect strain", "strain"}, {"林间", "inter-forest", "forest"}, {"全氮", "all nitrogen", "total nitrogen"}, {"全氮", "all-nitrogen", "total nitrogen"}, {"全氮", "full nitrogen", "total nitrogen"}, {"羽化", "feathering", "emergence"}, {"羽化", "feathered", "emerged"}, {"羽化", "feather", "emerge"},
        {"转基因", "genetically modified", "transgenic"}, {"转基因", "Genetically modified", "Transgenic"}, {"转基因", "genetically engineered", "transgenic"}, {"表达载体/克隆载体/质粒载体/敲除载体/沉默载体/干扰载体/双元载体/载体构建/构建载体/重组载体", "carrier", "vector"}, {"表达载体/克隆载体/质粒载体/敲除载体/沉默载体/干扰载体/双元载体/载体构建/构建载体/重组载体", "carriers", "vectors"},
        {"叶&!叶鞘/刀/叶身", "blades", "leaves"}, {"叶&!叶鞘/刀/叶身", "blade", "leaf"}, {"防", "anti-control effect", "control effect"}, {"防", "anti-control effects", "control effects"}, {"防", "anti-control", "control"}, {"组&!临床/患者/病人", "treatment arm", "treatment group"}, {"组&!临床/患者/病人", "treatment arms", "treatment groups"}, {"组&!临床/患者/病人", "control arm", "control group"}, {"组&!临床/患者/病人", "control arms", "control groups"}, {"适配体", "adaptor", "aptamer"}, {"适配体", "adaptors", "aptamers"}, {"适配体", "adapter", "aptamer"}, {"适配体", "adapters", "aptamers"}, {"封闭剂&!土壤/水泥", "closure agent", "blocking agent"}, {"封闭剂&!土壤/水泥", "sealing agent", "blocking agent"}, {"封闭剂&!土壤/水泥", "closing agent", "blocking agent"}, {"防效/防治效果", "defense effect", "control efficacy"}, {"防效/防治效果", "defense effects", "control efficacy"}, {"防效/防治效果", "defence effect", "control efficacy"}, {"防效/防治效果", "defense efficacy", "control efficacy"}, {"防效/防治效果", "defensive effect", "control efficacy"}, {"防效/防治效果", "defense effectiveness", "control efficacy"}, {"防效/防治效果", "prevention efficacy", "control efficacy"}, {"防效/防治效果", "preventive effect", "control efficacy"}, {"防效/防治效果", "preventive efficacy", "control efficacy"},
        {"病树/病株/病叶/病果/病枝/病薯/病粒/病蔓/病茎", "disease trees", "diseased trees"}, {"病树/病株/病叶/病果/病枝/病薯/病粒/病蔓/病茎", "disease tree", "diseased tree"}, {"病株/病叶/病果/病枝/病薯/病粒/病蔓/病茎", "disease plants", "diseased plants"}, {"病株/病叶/病果/病枝/病薯/病粒/病蔓/病茎", "disease leaves", "diseased leaves"}, {"病株/病叶/病果/病枝/病薯/病粒/病蔓/病茎", "disease leaf", "diseased leaf"}, {"病株/病叶/病果/病枝/病薯/病粒/病蔓/病茎", "disease fruits", "diseased fruits"}, {"病株/病叶/病果/病树", "sick plants", "diseased plants"}, {"病株/病叶/病果/病树", "sick leaves", "diseased leaves"}, {"病株/病叶/病果/病树", "sick trees", "diseased trees"},
        {"超表达/过表达/超量表达", "superexpression", "overexpression"}, {"超表达/过表达/超量表达", "super-expression", "overexpression"}, {"超表达/过表达/超量表达", "hyperexpression", "overexpression"}, {"超表达/过表达/超量表达", "superexpressed", "overexpressing"}, {"超表达/过表达/超量表达", "super-expressed", "overexpressing"}, {"超表达/过表达/超量表达", "superexpressing", "overexpressing"}, {"超表达/过表达/超量表达", "super-expressing", "overexpressing"}, {"超表达/过表达/超量表达", "hyperexpressing", "overexpressing"}, {"超表达/过表达/超量表达", "hyperexpressed", "overexpressing"}, {"细胞质", "cell quality", "cytoplasm"}, {"细胞质", "cellular quality", "cytoplasm"},
        {"生理生化", "physiological biochemical", "physiological and biochemical"}, {"成虫&!幼虫/若虫", "worms", "adults"}, {"虫量/虫口", "worms", "insects"}, {"梳理", "combs through", "summarizes"}, {"梳理", "combs", "summarizes"}, {"梳理", "combed", "summarized"},
        {"展望", "looks forward to", "discusses"}, {"展望", "look forward to", "discuss"}, {"展望", "looking forward to", "discussing"}, {"展望", "looked forward to", "discussed"}, {"展望", "looks ahead to", "discusses"}, {"展望", "look ahead to", "discuss"}, {"", "real-time fluorescence quantitative PCR", "real-time fluorescent quantitative PCR"}, {"", "fungus's", "fungal"}, {"", "D-Arabic sugar", "D-arabinose"}, {"阿拉伯糖", "L-Arabic sugar", "L-arabinose"}};
    return t;
}
// 门、纲一级的名称中文文献通用中文名：译文里照抄的 Proteobacteria 换成变形菌门；括注里的不动
inline void phyla(const string& src, string& r) {
    static const char* t[][2] = {{"Ascomycota", "子囊菌门"}, {"Basidiomycota", "担子菌门"}, {"Chytridiomycota", "壶菌门"}, {"Mucoromycota", "毛霉门"}, {"Glomeromycota", "球囊菌门"}, {"Zygomycota", "接合菌门"}, {"Oomycota", "卵菌门"}, {"Rozellomycota", "罗兹菌门"}, {"Mortierellomycota", "被孢霉门"}, {"Kickxellomycota", "梳霉门"}, {"Proteobacteria", "变形菌门"}, {"Pseudomonadota", "假单胞菌门"}, {"Firmicutes", "厚壁菌门"}, {"Bacillota", "芽孢杆菌门"}, {"Bacteroidetes", "拟杆菌门"}, {"Bacteroidota", "拟杆菌门"}, {"Acidobacteria", "酸杆菌门"}, {"Acidobacteriota", "酸杆菌门"}, {"Actinobacteriota", "放线菌门"}, {"Actinomycetota", "放线菌门"}, {"Chloroflexi", "绿弯菌门"}, {"Chloroflexota", "绿弯菌门"}, {"Gemmatimonadetes", "芽单胞菌门"}, {"Gemmatimonadota", "芽单胞菌门"}, {"Planctomycetes", "浮霉菌门"}, {"Planctomycetota", "浮霉菌门"}, {"Verrucomicrobia", "疣微菌门"}, {"Verrucomicrobiota", "疣微菌门"}, {"Nitrospirae", "硝化螺旋菌门"}, {"Nitrospirota", "硝化螺旋菌门"}, {"Myxococcota", "黏球菌门"}, {"Cyanobacteriota", "蓝细菌门"}, {"Patescibacteria", "髌骨菌门"}, {"Crenarchaeota", "泉古菌门"}, {"Euryarchaeota", "广古菌门"}, {"Thaumarchaeota", "奇古菌门"}, {"Alphaproteobacteria", "α-变形菌纲"}, {"Betaproteobacteria", "β-变形菌纲"}, {"Gammaproteobacteria", "γ-变形菌纲"}, {"Deltaproteobacteria", "δ-变形菌纲"}, {"Sordariomycetes", "粪壳菌纲"}, {"Dothideomycetes", "座囊菌纲"}, {"Eurotiomycetes", "散囊菌纲"}, {"Leotiomycetes", "锤舌菌纲"}, {"Agaricomycetes", "伞菌纲"}, {"Tremellomycetes", "银耳纲"}, {"Bacilli", "芽孢杆菌纲"}, {"Clostridia", "梭菌纲"}};
    int n = 0;
    for (auto& x : t) { size_t q = strlen(x[0]); if (src.find(x[0]) == string::npos) continue; ++n;
        for (size_t k = 0; (k = r.find(x[0], k)) != string::npos;) {
            size_t e = k + q; if ((k && (isWd(r[k - 1]) && !(r[k - 1] & 0x80))) || (e < r.size() && isAl(r[e])) || (k > 1 && (r[k - 1] == '(' || r[k - 1] == '-')) || (k > 2 && !r.compare(k - 3, 3, "（"))) { k = e; continue; }
            if (k && r[k - 1] == ' ' && k > 1 && (r[k - 2] & 0x80)) --k, ++q; e = k + q; if (e + 1 < r.size() && r[e] == ' ' && (r[e + 1] & 0x80)) ++e; for (const char* s : {"门", "纲"}) if (!r.compare(e, 3, s)) e += 3; q = strlen(x[0]); r.replace(k, e - k, x[1]); k += strlen(x[1]); if (r[k] == '(') if (size_t c = r.find_first_of("()", k + 1); c != string::npos && r[c] == ')') r.replace(c, 1, "）"), r.replace(k, 1, "（"); } }
    if (n) for (auto& x : {std::pair<const char*, const char*>{"Actinobacteria", "放线菌"}, {"Cyanobacteria", "蓝细菌"}}) if (src.find(x.first) != string::npos) for (size_t k = 0, q = strlen(x.second); (k = r.find(x.second, k)) != string::npos; k += q) if (r.compare(k + q, 3, "门") && r.compare(k + q, 3, "纲") && r.compare(k + q, 3, "属")) r.insert(k + q, "门");
}
// 复数名词直接修饰后面的名词时用单数或形容词：fruiting bodies development → fruiting body development
inline void attributive(string& r) {
    static const char* n[][2] = {{"fruiting bodies", "fruiting body"}, {"hyphae", "hyphal"}, {"conidia", "conidial"}, {"sporangia", "sporangial"}, {"sclerotia", "sclerotial"}, {"zoospores", "zoospore"}, {"urediniospores", "urediniospore"}, {"mycelium", "mycelial"}, {"mycelia", "mycelial"}, {"spores", "spore"}, {"experiments", "experiment"}, {"trials", "trial"}, {"tests", "test"}, {"lesions", "lesion"}, {"seedlings", "seedling"}, {"microorganisms", "microbial"}, {"metabolites", "metabolite"}, {"fungicides", "fungicide"}};
    static const char* h[] = {"growth", "development", "formation", "production", "germination", "yield", "stage", "stages", "differentiation", "number", "numbers", "weight", "size", "area", "areas", "diameter", "morphology", "quantitative", "extract", "extracts", "polysaccharides", "quality", "length", "density", "concentration", "suspension", "community", "communities", "diversity", "biomass", "results", "data", "polysaccharide", "color", "treatment", "sensitivity", "resistance"};
    for (auto& x : n) for (size_t k = 0, q = strlen(x[0]); (k = r.find(x[0], k)) != string::npos; k += q) { if ((k && isAl(r[k - 1])) || k + q >= r.size() || r[k + q] != ' ') continue; size_t e = k + q + 1; while (e < r.size() && isAl(r[e])) ++e; string w = r.substr(k + q + 1, e - k - q - 1); bool in = false; for (const char* y : h) in |= w == y; if ((w == "results" || w == "data") != (!strcmp(x[1], "experiment") || !strcmp(x[1], "trial") || !strcmp(x[1], "test"))) in = false; if (in && w == "results" && !r.compare(e, 4, " in ")) in = false; if (in) r.replace(k, q, x[1]); }
}
// 作物名作定语不用复数：grapes rhizosphere soil → grape rhizosphere soil
inline void cropAttr(string& r) {
    static const char* n[][2] = {{"grapes", "grape"}, {"tomatoes", "tomato"}, {"potatoes", "potato"}, {"peanuts", "peanut"}, {"soybeans", "soybean"}, {"bananas", "banana"}, {"cucumbers", "cucumber"}, {"strawberries", "strawberry"}, {"apples", "apple"}, {"pears", "pear"}, {"peaches", "peach"}, {"peppers", "pepper"}, {"watermelons", "watermelon"}, {"kiwifruits", "kiwifruit"}, {"jujubes", "jujube"}, {"mangoes", "mango"}, {"eggplants", "eggplant"}, {"sunflowers", "sunflower"}, {"onions", "onion"}};
    static const char* h[] = {"rhizosphere", "root", "roots", "leaf", "leaves", "plant", "plants", "seedling", "seedlings", "fruit", "fruits", "seed", "seeds", "stem", "stems", "variety", "varieties", "cultivar", "cultivars", "field", "fields", "field", "soil", "orchard", "orchards", "tree", "trees", "wilt", "disease", "diseases", "canker", "anthracnose", "scab", "blight", "tuber", "tubers", "cultivation", "production", "yield", "growth", "branches", "genotypes", "germplasm"};
    for (auto& x : n) for (size_t k = 0, q = strlen(x[0]); (k = r.find(x[0], k)) != string::npos; k += q) { if ((k && isAl(r[k - 1])) || k + q >= r.size() || r[k + q] != ' ') continue; size_t e = k + q + 1; while (e < r.size() && isAl(r[e])) ++e; string w = r.substr(k + q + 1, e - k - q - 1); for (const char* y : h) if (w == y) { r.replace(k, q, x[1]); break; } }
}
// 英文“50, 100, 150 kg”译成“50,100,150公斤”会被读成一个大数，改用顿号
inline string numberList(const string& src, string r) {
    for (size_t i = 1; i + 2 < src.size(); ++i) { if (src[i] != ',' || src[i + 1] != ' ' || !isDg(src[i + 2]) || !(isDg(src[i - 1]) || src[i - 1] == '%')) continue; auto num = [&](char c) { return isDg(c) || c == '.' || c == '%'; }; size_t a = i, e = i + 2; while (a && num(src[a - 1])) --a; while (e < src.size() && num(src[e])) ++e; while (e > i + 3 && src[e - 1] == '.') --e;
        string x = src.substr(a, i - a), y = src.substr(i + 2, e - i - 2), k = x + "," + y; for (size_t p = 0; (p = r.find(k, p)) != string::npos; p += x.size()) if (!(p && (isDg(r[p - 1]) || r[p - 1] == '.')) && !(p + k.size() < r.size() && isDg(r[p + k.size()]))) r.replace(p + x.size(), 1, "、"); }
    return r;
}
// 虫龄：5-year-old nymph、3 instar larvae → 5th instar nymph、3rd instar larvae
inline void instars(const string& src, string& r) {
    bool in = false; for (const char* w : {"龄若虫", "龄幼虫", "龄若螨", "龄幼螨", "龄期", "龄蚜", "龄的幼虫", "龄和", "龄、", "龄末", "龄初", "龄后期", "龄早期"}) in |= has(src, w); if (!in) return;
    auto ord = [](char d) { return string(1, d) + (d == '1' ? "st" : d == '2' ? "nd" : d == '3' ? "rd" : "th"); };
    for (const char* w : {"-year-old", " year old", " years old", "-year old", "-year", "-instar", " instar", "-aged", "-age"}) for (size_t k = 1, n = strlen(w); (k = r.find(w, k)) != string::npos; ++k) {
        if (!isDg(r[k - 1]) || (k > 1 && (isDg(r[k - 2]) || r[k - 2] == '.')) || (k + n < r.size() && isAl(r[k + n]))) continue; bool ins = has(string(w), "instar"); if (!ins) { bool bug = false; for (const char* q : {" nymph", " larva", " mite", " instar"}) bug |= !r.compare(k + n, strlen(q), q); if (!bug) continue; }
        bool twice = !r.compare(k + n, 7, " instar"); string o = ord(r[k - 1]); size_t a = k - 1; r.replace(a, 1 + n, o + (twice ? "" : " instar"));
        for (size_t b = a;;) {                                                                       // 1, 2 and 3 instar
            size_t j = b; while (j && (r[j - 1] == ' ' || r[j - 1] == ',')) --j; for (const char* c : {"and", "or", "to"}) if (size_t m = strlen(c); j >= m + 1 && !r.compare(j - m, m, c) && r[j - m - 1] == ' ') { j -= m; break; } while (j && (r[j - 1] == ' ' || r[j - 1] == ',')) --j;
            if (j == b || !j || !isDg(r[j - 1]) || (j > 1 && (isDg(r[j - 2]) || r[j - 2] == '.' || isAl(r[j - 2])))) break; string x = ord(r[j - 1]); r.replace(j - 1, 1, x); k += x.size() - 1; b = j - 1; } }
}
// 抗硫酸铜突变体：anti-copper sulfate mutant → copper sulfate-resistant mutant；抗灰霉病育种 → gray mold resistance breeding
inline void antiNames(const string& src, string& r) {
    if (!has(src, "抗")) return;
    static const char* what[] = {"blight", "rot", "wilt", "rust", "mildew", "mold", "mould", "spot", "smut", "scab", "canker", "anthracnose", "disease", "diseases", "virus", "drought", "salt", "salinity", "cold", "heat", "lodging", "insect", "insects", "pest", "pests", "nematode", "stress", "sulfate", "fungicide", "herbicide", "glyphosate", "carbendazim", "blast", "bunt", "mosaic", "eyespot", "huanglongbing", "blackleg", "clubroot", "adversity", "acid", "copper", "bacterial"};
    static const char* thing[] = {"mutant", "mutants", "strain", "strains", "line", "lines", "variety", "varieties", "cultivar", "cultivars", "germplasm", "germplasms", "material", "materials", "plant", "plants", "marker", "markers", "isolate", "isolates", "hybrid", "hybrids", "seedling", "seedlings", "wheat", "rice", "tomato", "cotton", "maize", "rootstock", "rootstocks", "accessions", "resources", "mark", "marks", "label", "tag", "progeny", "transformant", "transformants", "population", "populations"};
    static const char* trait[] = {"gene", "genes", "breeding", "molecular", "identification", "evaluation", "level", "levels", "grade", "ability", "performance", "locus", "loci", "QTL", "QTLs", "mechanism", "mechanisms", "effect", "effects", "capacity", "function", "functions", "research", "reaction", "source", "sources", "response", "responses", "type", "types", "properties", "traits", "trait", "characteristics", "signaling", "signal", "pathway", "related", "protein", "proteins"};
    auto in = [](const string& w, const char* const* b, size_t n) { for (size_t i = 0; i < n; ++i) if (w == b[i]) return true; return false; };
    for (size_t k = 0; (k = r.find("nti-", k)) != string::npos; ++k) {
        if (!k || (r[k - 1] != 'a' && r[k - 1] != 'A') || (k > 1 && isWd(r[k - 2]))) continue; size_t b = k + 4, i = b, last = 0; string w; bool cap = r[k - 1] == 'A';
        for (int n = 0; n < 6 && i < r.size(); ++n) { size_t j = i; while (j < r.size() && isAl(r[j])) ++j; if (j == i) break; w = r.substr(i, j - i);
            if (last) { bool t = in(w, thing, sizeof thing / sizeof *thing), q = in(w, trait, sizeof trait / sizeof *trait); if (t || q) { string mid = r.substr(b, last - b); if (mid == "adversity") mid = "stress"; if (mid == "diseases" || mid == "insects" || mid == "pests") mid.pop_back(); if (mid == "bacterial") break; string x = t ? mid + "-resistant " : mid + " resistance "; if (cap && isLo(x[0])) x[0] -= 32; r.replace(k - 1, i - k + 1, x); break; } }
            last = in(lower(w), what, sizeof what / sizeof *what) ? j : 0; if (j >= r.size() || (r[j] != ' ' && r[j] != '-')) break; i = j + 1; } }
}
inline string polish(const string& src, string r, bool zhSrc, const vector<Glossary::Fix>& fx = {}, bool plant = false, bool fungi = false) {           // 译文整理
    r = fixCodes(src, trim(r));
    if (zhSrc) for (size_t i = 0; i < src.size();) {                                               // 小写的基因名照旧小写：gapdh 不写成 Gapdh
        if (!isAl(src[i])) { ++i; continue; } size_t j = i; bool low = true; while (j < src.size() && isAl(src[j])) low &= isLo(src[j]) != 0, ++j; string w = src.substr(i, j - i), W = w; bool wd = i && (isWd(src[i - 1]) || src[i - 1] == ' ') && !(src[i - 1] & 0x80); i = j; if (!low || wd || w.size() < 3) continue; W[0] -= 32;
        for (size_t k = 0; (k = r.find(W, k)) != string::npos; k += W.size()) if (!(k && isAl(r[k - 1])) && !(k + W.size() < r.size() && isAl(r[k + W.size()]))) r[k] = w[0]; }
    if (!zhSrc) {
        r = fixZh(applyFixes(fixSense(src, r), fx)); r = numberList(src, r); phyla(src, r); string l = lower(src);
        if (has(l, "aggregat") && (has(l, "soil") || has(l, " mm"))) for (auto& x : {std::pair<const char*, const char*>{"骨料", "团聚体"}, {"大聚集物", "大团聚体"}, {"微聚集物", "微团聚体"}, {"聚集体", "团聚体"}, {"聚合体", "团聚体"}}) swapAll(r, x.first, x.second);
        if (has(l, "aphid") || has(l, "parasitoid") || has(l, "avenae")) { swapAll(r, "木乃伊", "僵蚜"); swapAll(r, "僵蚜蚜虫", "僵蚜"); swapAll(r, "蚜虫僵蚜", "僵蚜"); } if (has(l, "finger")) { swapAll(r, "手指打印", "指纹"); swapAll(r, "指印", "指纹"); }
        if (has(l, "conductive to") && !has(l, "electr") && !has(l, "thermal")) for (auto& x : {std::pair<const char*, const char*>{"是导电的", "是有利的"}, {"具有导电性", "有利"}, {"有导电性", "有利"}, {"导电", "有利"}}) swapAll(r, x.first, x.second);      // conducive to 的常见误拼
        for (const char* w : {"The 1H", "The1H", "The 13C", "The13C"}) swapAll(r, w, strpbrk(w, "1")); if (has(l, " bp") || has(l, " kda") || has(l, "pcr")) { swapAll(r, "预期波段", "预期条带"); swapAll(r, "波段", "条带"); }
        for (const char* w : {"明显", "显著", "主要", "分别", "进一步", "同时"}) { string d = string(w) + w; if (has(r, d.c_str())) swapAll(r, d.c_str(), w); }
        for (auto& x : {std::pair<const char*, const char*>{"西红柿", "番茄"}, {"毛毛虫", "毛虫"}, {"土豆", "马铃薯"}}) swapAll(r, x.first, x.second); if (!has(l, "oil")) swapAll(r, "油田", "田地"); swapAll(r, "的的", "的"); for (const char* w : {"。", "，", "、", "；", "："}) while (has(r, (string(w) + w).c_str())) swapAll(r, (string(w) + w).c_str(), w); swapAll(r, "病病害", "病"); swapAll(r, "口气孔", "气孔"); swapAll(r, "期期", "期"); for (size_t k = 0; (k = r.find("属属", k)) != string::npos; k += 3) if (r.compare(k + 6, 3, "于") && r.compare(k + 6, 3, "性")) r.erase(k, 3); for (const char* w : {"和", "的", "与", "、", "，", "。", "；", "及", "在", "是", "等", "对", "（", "）", "为"}) swapAll(r, (string("病病") + w).c_str(), (string("病") + w).c_str()); for (size_t k = 0; (k = r.find("性性", k)) != string::npos; k += 3) { bool w = false; for (const char* q : {"状", "别", "质", "能", "行", "征"}) w |= !r.compare(k + 6, 3, q); if (!w) r.erase(k, 3); }
        if (has(l, "multiplex")) for (const char* w : {"多路复用", "多路"}) swapAll(r, w, "多重"); if (has(l, "branches") && !has(l, "branches of")) for (const char* w : {"植物", "树", "猕猴桃", "健康", "患病", "一年生", "病害"}) swapAll(r, (string(w) + "分支").c_str(), (string(w) + "枝条").c_str());
        if (has(l, "dominant") && !has(l, "gene") && !has(l, "allel") && !has(l, "recessive") && !has(l, "inherit") && !has(l, "mutation") && !has(l, "negative")) for (auto& x : {std::pair<const char*, const char*>{"显性细菌", "优势细菌"}, {"显性真菌", "优势真菌"}, {"显性菌", "优势菌"}, {"显性属", "优势属"}, {"显性物种", "优势种"}, {"显性的", "优势的"}, {"主导属", "优势属"}, {"主导门", "优势门"}}) swapAll(r, x.first, x.second); swapAll(r, "寄生物物", "寄生物"); for (const char* w : {" L. plants", " L.plants"}) swapAll(r, w, " L.植株");
        if (plant && has(l, "pathogen") && !has(l, "vir") && !has(l, "nematod") && !has(l, "phytoplasma") && !has(l, "human") && !has(l, "animal") && !has(l, "clinic")) swapAll(r, "病原体", "病原菌");
        if (plant && has(l, "control")) for (auto& x : {std::pair<const char*, const char*>{"预防和控制", "防控"}, {"控制效果", "防治效果"}, {"生物控制", "生物防治"}, {"害虫控制", "害虫防治"}, {"病害控制", "病害防治"}, {"疾病控制", "病害防治"}, {"化学控制", "化学防治"}, {"控制功效", "防治效果"}}) swapAll(r, x.first, x.second);
        if (plant && has(l, "disease")) for (size_t k = 0; (k = r.find("疾病", k)) != string::npos; k += 6) r.replace(k, 6, "病害");
        auto lh = [&](std::initializer_list<const char*> q) { for (auto w : q) if (has(l, w)) return true; return false; };
        if (fungi) {                                                                                // 英译中时 fungi 表示“讲虫的论文”
            if (has(l, "adult")) for (auto& x : {std::pair<const char*, const char*>{"女性成年人", "雌成虫"}, {"男性成年人", "雄成虫"}, {"女性成人", "雌成虫"}, {"男性成人", "雄成虫"}, {"雌性成人", "雌成虫"}, {"雄性成人", "雄成虫"}, {"成年人", "成虫"}, {"成人", "成虫"}, {"成体", "成虫"}, {"成年雌性", "雌成虫"}, {"成年雄性", "雄成虫"}}) swapAll(r, x.first, x.second);
            for (auto& x : {std::pair<const char*, const char*>{"女性", "雌性"}, {"男性", "雄性"}, {"雌性成虫", "雌成虫"}, {"雄性成虫", "雄成虫"}, {"寄生虫蜂", "寄生蜂"}}) swapAll(r, x.first, x.second); if (has(l, "nymph")) swapAll(r, "仙女", "若虫"); if (has(l, "prey")) swapAll(r, "猎物物", "猎物"); if (has(l, "handling time")) for (const char* w : {"处理时间", "操作时间", "搬运时间"}) if (!has(r, "处理猎物时间") && !has(r, "处理时间")) swapAll(r, w, "处理时间");
        }
        if (has(l, "stress") && (plant || lh({"fung", "bacteri", "yeast", "strain", "drought", "salt", "saline", "tolerance", "pathogen", "infect", "soil"})) && !lh({"pressure", "patient", "anxiety", "depressi", "psycholog", "mental", "stressed the", "stress the", "stressed that", "stresses the", "shear", "tensile", "mechanical", "clinical", " mice", "mouse"})) {      // 胁迫，不是压力、应力
            for (const char* w : {"应力", "压力"}) swapAll(r, w, "胁迫"); if (plant && !lh({"oxidative stress", "er stress", "endoplasmic", "stress granule", "stress response", "nutritional"})) swapAll(r, "应激", "胁迫"); swapAll(r, "胁迫胁迫", "胁迫"); }
        if (has(l, "habitat") && !fungi && lh({"soil", "fung", "bacteri", "microb", "vegetation", "plant", "microorganism", "forest"}) && !lh({"bird", "mammal", "fish", "wildlife", "insect", "animal", "amphib"})) swapAll(r, "栖息地", "生境");
        if (has(l, "layer") && has(l, "soil")) { swapAll(r, "土壤层中", "土层中"); swapAll(r, "根际层土壤层", "根际土层"); swapAll(r, "米土壤层", "米土层"); swapAll(r, "cm土壤层", "cm土层"); swapAll(r, "cm 土壤层", "cm 土层"); }
        if (lh({" band", "bands"}) && lh({"pcr", "gel", "electrophor", "amplif", "blot", "dna", "rna", "protein"})) for (const char* w : {"DNA带", "RNA带", "蛋白带", "蛋白质带", "期望带", "预期带", "目标带", "目的带", "扩增带", "杂交带", "特异带", "特异性带", "电泳带"}) { string t = w; t.insert(t.size() - 3, "条"); swapAll(r, w, t.c_str()); }
        if (lh({"transgenic", "overexpress", "mutant", "wild-type", "wild type", "plant"})) for (const char* w : {"烟草", "番茄", "水稻", "小麦", "玉米", "大豆", "棉花", "拟南芥", "马铃薯", "油菜", "黄瓜", "辣椒", "植物", "植株", "本氏烟"}) { swapAll(r, (string("转基因") + w + "菌株").c_str(), (string("转基因") + w + "株系").c_str()); swapAll(r, (string("转基因") + w + "线").c_str(), (string("转基因") + w + "株系").c_str()); swapAll(r, (string("过表达") + w + "菌株").c_str(), (string("过表达") + w + "株系").c_str()); }
        if (lh({"on-line", "online"})) for (const char* w : {"上线分析", "上线软件", "上线工具", "上线数据库", "上线预测", "线上分析"}) swapAll(r, w, (string("在线") + (w + 6)).c_str());
        if (has(l, "blocked with") || has(l, "blocking buffer") || has(l, "blocking solution")) { swapAll(r, "阻断缓冲液", "封闭缓冲液"); swapAll(r, "阻断液", "封闭液"); if (lh({"bsa", "milk", "serum", "electrode", "membrane", "gelatin"})) swapAll(r, "阻断", "封闭"); }
        if (has(l, "stump")) for (const char* w : {"树桩", "木桩", "残桩"}) swapAll(r, w, "伐桩");
        for (const char* w : {"小麦", "水稻", "玉米", "棉花", "大豆", "番茄", "黄瓜", "马铃薯", "苹果", "柑橘", "葡萄", "烟草", "花生", "油菜", "甘薯", "辣椒", "茄子", "西瓜", "甜瓜", "草莓", "香蕉", "茶树", "甘蔗", "大麦", "谷子", "高粱"}) for (const char* q : {"的", "中的", "上的"}) swapAll(r, (string(w) + q + w).c_str(), w);      // sharp eyespot of wheat → 小麦的小麦纹枯病
        if (has(l, " class") && lh({"bacteria", "mycetes", "phylum", "phyla", "archae", "genera", "microb", "fungal", "neae", "bacter"})) for (const char* w : {"优势类", "丰富的类", "主要类", "主导类", "占优势的类"}) for (size_t k = 0, n = strlen(w); (k = r.find(w, k)) != string::npos; k += n) { bool no = false; for (const char* q : {"群", "型", "别", "似", "胡", "黄", "萜", "固"}) no |= !r.compare(k + n, 3, q); if (!no) r.replace(k + n - 3, 3, "纲"); }      // the most abundant class
        if (has(l, "emergence")) { bool see = false; for (const char* w : {"seedling", "wheat", "rice", "maize", "corn", "crop", "plant", "soybean", "field", "seed", "cotton"}) see |= has(l, (string(w) + " emergence").c_str()); see |= has(l, "emergence of seedling");      // 出苗，不是出现
            if (see) for (const char* w : {"幼苗出现", "幼苗的出现", "苗木出现", "幼苗出苗", "种子出现", "苗期出现", "苗情出现"}) swapAll(r, w, "出苗"); if (see) for (const char* w : {"小麦", "水稻", "玉米", "作物", "植物", "植株", "大豆", "棉花", "田间"}) { swapAll(r, (string(w) + "出现").c_str(), (string(w) + "出苗").c_str()); swapAll(r, (string(w) + "的出现").c_str(), (string(w) + "出苗").c_str()); }
            if (see || (plant && !fungi && lh({"after emergence", "before emergence"}))) { swapAll(r, "出现后", "出苗后"); swapAll(r, "出现前", "出苗前"); } }
        static const char* ro[][2] = {{"i", "一"}, {"ii", "二"}, {"iii", "三"}, {"iv", "四"}, {"v", "五"}, {"vi", "六"}}; if (has(src, "(i)")) for (auto& x : ro) for (size_t k; (k = r.find(string("（") + x[1] + "）")) != string::npos;) r.replace(k, 9, string("（") + x[0] + "）");
        return r;
    }
    instars(src, r); antiNames(src, r); if (waspText(src)) for (auto& x : {std::pair<const char*, const char*>{"bees", "wasps"}, {"bee", "wasp"}, {"Bees", "Wasps"}, {"Bee", "Wasp"}}) swapWord(r, x.first, x.second);
    if (has(src, "病菌")) { bool bac = false; for (const char* w : {"细菌", "杆菌", "球菌", "单胞菌", "放线菌", "链霉菌", "菌群", "欧文氏", "青枯", "根瘤菌", "乳酸菌", "内生菌", "有益菌", "拮抗菌", "生防菌", "益生菌"}) bac |= has(src, w); if (!bac) for (auto& x : {std::pair<const char*, const char*>{"bacteria", "pathogens"}, {"Bacteria", "Pathogens"}, {"bacterium", "pathogen"}, {"bacterial", "pathogen"}, {"Bacterial", "Pathogen"}}) swapWord(r, x.first, x.second); }      // “溃疡病菌”是真菌还是细菌，原文没说
    if (!has(src, "细菌")) for (auto& x : {std::pair<const char*, const char*>{"athogenic bacterial", "athogenic"}, {"athogenic bacteria", "athogens"}, {"athogenic bacterium", "athogen"}, {"bacterial pathogen", "pathogen"}}) swapAll(r, x.first, x.second);      // 病原菌不一定是细菌
    if (fungi && !has(r, "ntibacterial")) for (auto& x : {std::pair<const char*, const char*>{"his bacteria ", "his fungus "}, {" bacterial", " fungal"}, {" bacteria", " fungi"}, {" bacterium", " fungus"}, {"Bacteria", "Fungi"}}) swapAll(r, x.first, x.second);
    r = american(r);
    if (has(src, "接种") && !has(src, "疫苗") && !has(src, "免疫")) for (auto& x : {std::pair<const char*, const char*>{"vaccinat", "inoculat"}, {"Vaccinat", "Inoculat"}}) swapAll(r, x.first, x.second);
    if (has(src, "株") && !has(src, "植株") && !has(src, "植物")) for (auto& x : {std::pair<const char*, const char*>{"fungi plants", "fungal strains"}, {"bacteria plants", "bacterial strains"}, {"strain plants", "strains"}}) swapAll(r, x.first, x.second);      // 955 株大型真菌
    swapAll(r, "disease disease", "disease"); for (size_t k = 0; (k = r.find(" sp.)", k)) != string::npos; ++k) { size_t o = r.rfind(" (", k); if (o == string::npos || k - o > 40) continue; string G = r.substr(o + 2, k - o - 2); if (G.size() > 3 && G.find(' ') == string::npos && o >= G.size() && !r.compare(o - G.size(), G.size(), G)) { r.erase(k + 4, 1); r.erase(o, G.size() + 2); k = o; } }      // Serratia (Serratia sp.) → Serratia sp.
    if (has(src, "头") && !has(src, "头孢") && !has(src, "头部")) { bool bug = false; for (const char* w : {"虫", "螨", "蚜", "蛾", "蝽", "蜂", "蚧", "螟", "虱", "蝇", "甲", "象", "捕食"}) bug |= has(src, w); if (bug) for (size_t k = 0; (k = r.find(" head", k)) != string::npos; ++k) if (k && isDg(r[k - 1]) && !(k + 5 < r.size() && isAl(r[k + 5]) && r.compare(k + 5, 1, "s"))) r.replace(k, r.compare(k, 6, " heads") ? 5 : 6, " individuals"); }
    if (has(src, "处理") && !has(src, "加工")) for (size_t k = 0; (k = r.find(" processing", k)) != string::npos; k += 11) { size_t a = k; while (a && (isUp(r[a - 1]) || isDg(r[a - 1]) || r[a - 1] == '+' || r[a - 1] == '-')) --a; if (k - a >= 2 && isUp(r[a])) r.replace(k, 11, " treatment"); }      // LP processing → LP treatment
    for (size_t k = 0; (k = r.find(" (", k)) != string::npos; ++k) { size_t e = r.find(')', k); if (e == string::npos) break; size_t n = e - k - 2; if (n > 7 && k >= n && !r.compare(k - n, n, r, k + 2, n)) r.erase(k, e + 1 - k); }      // Ovulinia azaleae (Ovulinia azaleae)
    swapAll(r, "【", "["); swapAll(r, "】", "]"); swapAll(r, "C FU/", " CFU/"); swapAll(r, "  CFU/", " CFU/"); if (has(src, "活力") && has(src, "酶")) swapAll(r, "vitality", "activity"); if (has(src, "初筛")) swapAll(r, "primary sieve", "primary screening");
    if (has(src, "病斑")) swapAll(r, "plaque", "lesion"); if (has(src, "感病植株")) swapAll(r, "diseased plants", "susceptible plants");
    if (size_t k = src.find("除"); k != string::npos) if (string c = src.substr(k, std::min({src.find(";", k), src.find("；", k), src.size()}) - k); has(c, "均") && !has(c, "还") && !has(c, "也")) for (const char* w : {"外，另外", "外,另外", "外，其", "外,其"}) if (src.find(w, k) != string::npos) { swapAll(r, "in addition to", "except for"); swapAll(r, "In addition to", "Except for"); break; }      // 除 A 外，其余均……：A 不在其列
    if (has(src, "固定化")) for (auto& x : {std::pair<const char*, const char*>{" fixed ", " immobilized "}, {" fixation", " immobilization"}}) swapAll(r, x.first, x.second);
    if (has(src, "亲缘")) { swapAll(r, "most recently related", "most closely related"); swapAll(r, "most recent kinship", "closest relationship"); swapAll(r, "nearest kinship", "closest relationship"); swapAll(r, "closest kinship", "closest relationship"); swapAll(r, "recent relationship", "close relationship"); }
    if (has(src, "淀粉酶产色链霉菌")) { swapAll(r, "amylase color-producing Streptomyces", "Streptomyces"); swapAll(r, "amylase-producing chromogenic Streptomyces", "Streptomyces"); swapAll(r, "amylase-producing Streptomyces", "Streptomyces"); }
    if (has(src, "挂膜")) { swapAll(r, "hanging membranes", "biofilm formation"); swapAll(r, "hanging membrane", "biofilm formation"); swapAll(r, "membrane hanging", "biofilm formation"); }
    for (auto& x : enFixes()) if (condOk(src, x.cond)) swapWord(r, x.bad, x.good); if (has(src, "根表")) { swapAll(r, "root table", "root surface"); swapAll(r, "root tables", "root surfaces"); } if (has(src, "沙县")) { swapAll(r, "sand county", "Sha County"); swapAll(r, "Sand county", "Sha County"); swapAll(r, "Sand County", "Sha County"); } if (has(src, "加标回收")) { swapAll(r, "standardised recovery", "spiked recovery"); swapAll(r, "standardized recovery", "spiked recovery"); swapAll(r, "standard recovery", "spiked recovery"); }
    if (!has(src, "|||")) while (has(r, "|||")) swapAll(r, "|||", "||");
    if (has(src, "团聚")) { swapAll(r, "gglomerates", "ggregates"); swapAll(r, "gglomerate", "ggregate"); swapAll(r, "gglomeration", "ggregation"); } if (has(src, "解磷") || has(src, "溶磷")) for (const char* w : {"dephosphorus-dissolving", "phosphorus-dissolving", "phosphorus-dissolved", "phosphate-dissolving", "phosphorus dissolving", "phosphate dissolving", "dephosphorizing", "dephosphorylating"}) swapAll(r, w, "phosphate-solubilizing");
    attributive(r); cropAttr(r); if (has(src, "大田")) swapAll(r, " Open-field", " open-field");
    for (const char* w : {"Rice", "Wheat", "Maize", "Tomato", "Cotton", "Soybean", "Potato"}) for (size_t k = 1; (k = r.find(w, k)) != string::npos; ++k) if (k > 1 && r[k - 1] == ' ' && (isLo(r[k - 2]) || r[k - 2] == ',') && k + strlen(w) < r.size() && r[k + strlen(w)] == ' ' && k + strlen(w) + 1 < r.size() && !isUp(r[k + strlen(w) + 1])) r[k] = lo(r[k]);      // 句中作物名小写
    for (auto& x : {std::pair<const char*, const char*>{" a inhibi", " an inhibi"}, {" a effect", " an effect"}, {" a isolate", " an isolate"}, {" a antag", " an antag"}, {" a endo", " an endo"}, {" a antifungal", " an antifungal"}}) swapAll(r, x.first, x.second);
    for (size_t k = 0; (k = r.find("n ", k)) != string::npos; k += 2) {                              // an Gram-negative → a Gram-negative
        if (!k || (r[k - 1] != 'a' && r[k - 1] != 'A') || (k > 1 && r[k - 2] != ' ' && r[k - 2] != '(') || k + 3 >= r.size()) continue;
        char c = r[k + 2] | 32; if (isLo(c) && isLo(r[k + 3]) && !strchr("aeiouh", c)) r.erase(k, 1);
    }
    static const char* pl[] = {"onidia", "yphae", "ppressoria", "austoria", "clerotia", "scospores", "asidiospores", "eliospores", "rediniospores", "hlamydospores", "porangia", "oospores", "ospores", "scomata", "ycnidia", "erithecia", "ungi", "acteria", "onidiophores", "ruiting bodies"};
    for (size_t i = 0; i < r.size(); ++i) {                              // 中文名和学名都译成学名，连着出现两遍：Diaporthe Diaporthe、Colletotrichum truncatum C. truncatum → 留一遍
        if (!isUp(r[i]) || (i && (isWd(r[i - 1]) || r[i - 1] == '-'))) continue; size_t g = i + 1; while (g < r.size() && isLo(r[g])) ++g; if (g - i < 5 || g >= r.size() || r[g] != ' ') { i = g - 1; continue; }
        string G = r.substr(i, g - i); auto end = [&](size_t k) { return k >= r.size() || !(isAl(r[k]) || isDg(r[k]) || r[k] == '-'); }; size_t m = g + 1; bool par = r[m] == '('; if (par) ++m;
        if (!r.compare(m, G.size(), G) && end(m + G.size())) { if (!par) r.erase(g, G.size() + 1); else if (r[m + G.size()] == ')') r.erase(g, G.size() + 3); continue; }
        if (!par && r[m] == G[0] && m + 3 < r.size() && r[m + 1] == '.' && isLo(r[m + 2 + (r[m + 2] == ' ')])) { r.erase(i, m - i); if (r[i + 2] != ' ') r.insert(i + 2, " "); i += 3; continue; }
        if (par) continue; size_t t = m; while (t < r.size() && isLo(r[t])) ++t; if (t - m < 4 || t >= r.size() || r[t] != ' ') continue; string T = r.substr(m, t - m); size_t q = t + 1; bool pq = r[q] == '('; if (pq) ++q;
        size_t x = q; if (!r.compare(x, G.size() + 1, G + " ")) x += G.size() + 1; else if (r[x] == G[0] && r[x + 1] == '.') x += 2 + (r[x + 2] == ' '); else continue;
        if (r.compare(x, T.size(), T) || !end(x + T.size())) continue; x += T.size(); if (pq) { if (r[x] != ')') continue; ++x; } r.erase(t, x - t);
    }
    for (auto p : pl) for (auto& v : {std::pair<const char*, const char*>{" is ", " are "}, {" was ", " were "}, {" has ", " have "}}) {   // 复数名词的主谓一致
        string k = string(p) + v.first; for (size_t q = 0; (q = r.find(k, q)) != string::npos; q += k.size()) { size_t w = r.rfind(' ', q); string h; if (w != string::npos && w) { size_t c = r.find_last_of(",.;", w - 1); h = r.substr(c == string::npos ? 0 : c, w - (c == string::npos ? 0 : c) + 1); } if (!has(h, " of ") && !has(h, " on ") && !has(h, " in ") && !has(h, " by ")) r.replace(q + strlen(p), strlen(v.first), v.second); }
    }
    for (size_t k = 0; (k = r.find(" and ", k)) != string::npos; k += 5) {      // 梳理和总结 → summarized and summarized，留一个
        size_t b = k; while (b && isLo(r[b - 1])) --b; size_t n = k - b, e = k + 5 + n; if (n > 4 && !(b && isWd(r[b - 1])) && !r.compare(k + 5, n, r, b, n) && (e >= r.size() || !(isWd(r[e]) || r[e] == '-'))) r.erase(k, 5 + n); }
    if (has(src, "叶")) { swapAll(r, "leaf flakes", "leaves"); swapAll(r, "leaf slices", "leaves"); swapAll(r, "leaf sheets", "leaves"); }
    if (!r.empty() && isLo(r[0]) && !(r.size() > 1 && isUp(r[1]))) r[0] -= 32;
    return r;
}
// 模型卡住，反复输出同一小段（5,5,5,4,5,5……）
inline bool looping(const string& s) {
    vector<string> w; for (size_t i = 0; i < s.size();) { if (!isWd(s[i])) { ++i; continue; } size_t j = i; if (s[i] & 0x80) { int n; cp(s, i, &n); j = i + (size_t)n; } else while (j < s.size() && isWd(s[j]) && !(s[j] & 0x80)) ++j; w.push_back(s.substr(i, j - i)); i = j; }
    for (size_t p = 1; p <= 8; ++p) { size_t run = 0, most = 0; for (size_t i = p; i < w.size(); ++i) { run = w[i] == w[i - p] ? run + 1 : 0; most = std::max(most, run); } if (most >= std::max<size_t>(8, 3 * p)) return true; }
    if (w.size() < 60) return false; for (size_t a = 0; a + 60 <= w.size(); a += 20) { vector<string> u(w.begin() + (long)a, w.begin() + (long)a + 60); std::sort(u.begin(), u.end()); if (std::unique(u.begin(), u.end()) - u.begin() < 13) return true; } return false;
}
// ---------------------------------------------------------------- 数字核对
struct Num { string s; size_t at; double v, w, j; bool code; };      // v 原值；w 乘上“万”“million”之后；j 把“1 000”连起来读；code：编号的一部分
inline vector<Num> numbersIn(const string& t) {
    vector<Num> r; size_t n = t.size(), in = 0; double joined = 0;      // in：正处在“14 559 107”中间，后两截跟着整个数走
    for (size_t i = 0; i < n;) {
        if (!isDg(t[i])) { ++i; continue; } size_t b = i; string d; auto run = [&] { while (i < n && isDg(t[i])) d += t[i++]; }; run();
        while (i + 3 < n && t[i] == ',' && isDg(t[i + 1]) && isDg(t[i + 2]) && isDg(t[i + 3]) && !(i + 4 < n && isDg(t[i + 4])) && i - b <= 3 + 4 * (size_t)std::count(t.begin() + (long)b, t.begin() + (long)i, ',')) { ++i; run(); }
        if (i + 1 < n && t[i] == '.' && isDg(t[i + 1])) { d += '.'; ++i; run(); }
        Num x{t.substr(b, i - b), b, atof(d.c_str()), 0, 0, false}; x.w = x.j = x.v; if (b < in) { x.w = x.j = joined; }
        x.code = (b && isAl(t[b - 1])) || (b > 1 && (t[b - 1] == '-' || t[b - 1] == '_') && isAl(t[b - 2])) || (i < n && isUp(t[i])) || (i + 1 < n && t[i] == '-' && isUp(t[i + 1]));
        if (d.size() <= 3) { size_t k = i; string q = d; while (k + 3 < n && t[k] == ' ' && isDg(t[k + 1]) && isDg(t[k + 2]) && isDg(t[k + 3]) && !(k + 4 < n && isDg(t[k + 4]))) q += t.substr(k + 1, 3), k += 4; if (k > i && b >= in) { if (k + 1 < n && t[k] == '.' && isDg(t[k + 1])) { q += t[k++]; while (k < n && isDg(t[k])) q += t[k++]; } x.j = joined = atof(q.c_str()); in = k; } }
        size_t k = i; while (k < n && (t[k] == ' ' || t[k] == '-')) ++k; static const std::pair<const char*, double> u[] = {{"百万", 1e6}, {"千万", 1e7}, {"万", 1e4}, {"亿", 1e8}, {"千", 1e3}, {"百", 1e2}, {"million", 1e6}, {"billion", 1e9}, {"thousand", 1e3}, {"hundred", 1e2}}; for (auto& m : u) if (!t.compare(k, strlen(m.first), m.first)) { x.w = x.v * m.second; break; }
        r.push_back(x);
    }
    return r;
}
// 这个数在另一种语言的句子里有没有着落：同样的数字、换算后的大数，或者写成了文字（三种 = three）
inline bool numIn(const Num& x, const string& t, const string& lt, const vector<Num>& ns) {
    auto eq = [](double a, double b) { return std::abs(a - b) <= 1e-9 * std::max(1.0, std::abs(a)); };
    for (auto& y : ns) for (double a : {x.v, x.w, x.j}) for (double b : {y.v, y.w, y.j}) if (eq(a, b)) return true;
    double v = x.v; if (v != std::floor(v) || v > 1e6) return false; int n = (int)v;
    static const char* d[] = {"", "一", "二", "三", "四", "五", "六", "七", "八", "九"}; static const char* en[] = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"}; static const char* te[] = {"", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"};
    static const char* more[] = {"", "单 首 每 a_ an_ single first once january", "两 双 倍 半 second both double twice half bi pair february", "third triple triplicate thrice march", "fourth quarter quadr april", "fifth may penta", "sixth june hexa", "seventh july", "eighth august octo", "ninth september", "tenth october decade", "eleventh november", "twelfth december dozen"};
    if (n <= 1) return true; if (n < 100) { string z = n < 10 ? d[n] : string(n < 20 ? "" : d[n / 10]) + "十" + d[n % 10]; if (has(t, z.c_str())) return true; if (has(lt, n < 20 ? en[n] : te[n / 10])) return true; }
    if (n < 13) for (auto& w : Glossary::split(more[n], " ")) if (has(lt, w.c_str())) return true;
    if (n == 100 && (has(t, "百") || has(lt, "hundred") || has(lt, "centur"))) return true; if (n == 1000 && (has(t, "千") || has(lt, "thousand"))) return true;
    return false;
}
inline bool rawNum(const string& d, const string& t) { for (size_t i = 0; (i = t.find(d, i)) != string::npos; ++i) if (!(i && isDg(t[i - 1])) && !(i + d.size() < t.size() && isDg(t[i + d.size()]))) return true; return false; }
// a 里的数字，b 里找不到着落的（“20世纪80年代 = 1980s”之类不查）
inline vector<Num> lostNumbers(const string& a, const string& b) {
    string la = lower(a), lb = lower(b); bool age = has(a, "世纪") || has(a, "年代") || has(b, "世纪") || has(b, "年代") || has(la, "century") || has(lb, "century"); auto x = numbersIn(a), y = numbersIn(b); vector<Num> r;
    for (auto& n : x) if (!n.code && !rawNum(n.s, b) && !numIn(n, b, lb, y) && !(age && n.v >= 10 && n.v < 2100)) r.push_back(n); return r;
}
// 译文里的学名，原文没有、术语库也对不上的：多半是模型编的。half：属名对得上（查术语库、词典），只是种名没有依据
struct Ghost { string name; bool half; };
inline vector<Ghost> ghostNames(const string& src, const string& out, const vector<Item>& items, const std::unordered_map<string, int>* genera, const Glossary* gl) {
    vector<Ghost> r; const string m = plainPunct(out); auto inItems = [&](const string& k) { for (auto& x : items) { if (has(x.target, k.c_str())) return true; for (auto& o : x.ok) if (has(o, k.c_str())) return true; } return false; };
    auto gloss = [&](const string& w) { if (!gl || !gl->dict) return false; string z = gl->dict(w); if (z.empty()) z = gl->dict(lower(w));      // 普通词典的释义里有原文的说法：Salmonella = 沙门氏菌
        for (size_t i = 0; i < z.size();) { int n; if (!isCjk(cp(z, i, &n))) { i += n; continue; } size_t e = i; while (e < z.size() && isCjk(cp(z, e, &n))) e += n; string q = z.substr(i, e - i); i = e; if (q.size() > 6 && ends(q, {"属", "科"})) q.erase(q.size() - 3); if (q.size() >= 6 && has(src, q.c_str())) return true; } return false; };
    for (auto& n : latinNames(m, genera)) {
        string w = m.substr(n.beg, n.end - n.beg); size_t a = 0; while (a < w.size() && w[a] != ' ' && w[a] != '.') ++a; string g = w.substr(0, a), k = g; if (ends(g, {"aceae", "ales", "mycota", "mycetes", "mycotina", "viridae", "mycetidae"})) continue;
        if (!n.genus) { if (a < w.size() && w[a] == '.') ++a; while (a < w.size() && w[a] == ' ') ++a; size_t e = a; while (e < w.size() && (isLo(w[e]) || w[e] == '-')) ++e; if (e > a) k = w.substr(a, e - a); }
        if (k.size() < 4 || k == "anthrax" || has(src, k.c_str()) || inItems(k) || gloss(w)) continue; bool half = !n.genus && g.size() > 3 && (has(src, g.c_str()) || inItems(g) || gloss(g)); if (n.genus && gloss(g)) continue; r.push_back({w, half});
    }
    return r;
}
// 译文的硬伤：条目缺失、数字缺失、漏译的英文词、否定词丢失、长度异常。越小越好，0 为没有
inline double flaws(const string& src, const string& out, const vector<Item>& items, bool zhSrc, const std::unordered_map<string, int>* genera = nullptr, const Glossary* gl = nullptr) {
    if (out.empty()) return 99;
    string lo = zhSrc ? lower(out) : ""; double b = 0; for (auto& x : items) if (!satisfied(x, out, lo, zhSrc)) {
        if (x.name || zhSrc) { b += x.name ? 3 + (double)(x.target.size() / 40) : 2; continue; }
        // 约定俗成的译名（take-all = 全蚀病、northern corn leaf blight = 玉米大斑病）反向模型推不回去，会偏向字面译法，所以病名和多词术语必须服从术语库
        string en = src.substr(x.beg, x.end - x.beg); bool ill = x.target.size() > 3 && !x.target.compare(x.target.size() - 3, 3, "病");
        b += ill || has(en, " ") || has(out, en.c_str()) ? 8 : 2; }      // 术语原样留在译文里：反向模型会偏爱照抄，也多扣些
    if (looping(out)) b += 40; if (src.size() > 60) { auto tail = [](const string& t) { size_t e = t.size(); while (e && strchr(" \"')]}", t[e - 1])) --e; if (!e) return false; if (strchr(".,;:!?", t[e - 1])) return true; for (const char* w : {"。", "，", "；", "：", "！", "？", "、", "…", "”", "）", "】"}) if (e >= 3 && !t.compare(e - 3, 3, w)) return true; return false; }; if (tail(src) && !tail(out)) b += 3; }      // 原文有句末标点而译文没有：多半是没译完
   
    { double q = 0; auto small = [](const Num& n) { return n.v <= 12 && n.v == std::floor(n.v); };
      auto unit = [](const string& t, const Num& n) { size_t e = n.at + n.s.size(); if (e < t.size() && t[e] == ' ') ++e; for (const char* w : {"%", "‰", "°", "℃", "μ", "µ", "mg", "kg", "g/", "g·", "mL", "ml", "mm", "cm", "nm", "mol", "mM", "kb", "bp", "kDa", "dpi", "hpi", "倍", "株", "份", "h "}) if (!t.compare(e, strlen(w), w)) return true; return false; };      // 带单位的小数目和大数目一样要紧
      for (auto& n : lostNumbers(src, out)) q += small(n) && !unit(src, n) ? 0.7 : q < 2 ? 2 : 1.5; b += std::min(8.0, q); q = 0; for (auto& n : lostNumbers(out, src)) q += small(n) ? 1 : 3; b += std::min(6.0, q); }      // 漏得越多扣得越多；凭空多出的、抄错的（23.6 → 23.8）扣得更重
    if (has(src, "H2O2") && !has(out, "H2O2") && !has(out, "过氧化氢") && !has(out, "ydrogen peroxide")) b += 3;
    if (!zhSrc) {
        for (size_t a = 0; a < out.size();) {                             // 译文里残留的普通英文词
            if (!isAl(out[a]) || (a && (isWd(out[a - 1]) && !(out[a - 1] & 0x80)))) { ++a; continue; }
            size_t e = a; bool low = true; while (e < out.size() && isAl(out[e])) { if (e > a && !isLo(out[e])) low = false; ++e; }
            if (low && e - a > 3) { bool in = false; for (auto& x : items) if (x.name) for (auto& w : x.ok) if (has(w, out.substr(a, e - a).c_str())) in = true; if (!in) b += 1; }
            a = e;
        }
        string s = " " + lower(src) + " "; bool neg = has(s, " not ") || has(s, " no ") || has(s, " without ") || has(s, "cannot") || has(s, " never ") || has(s, " neither ");
        if (neg && !has(out, "不") && !has(out, "没") && !has(out, "无") && !has(out, "未") && !has(out, "非") && !has(out, "缺")) b += 3;
        if (has(s, "nactivat") && !has(out, "失活") && !has(out, "灭活") && !has(out, "钝化") && !has(out, "不激活") && !has(out, "未激活") && has(out, "激活")) b += 4;
        static const char* ghost[][2] = {{"拟南芥", "arabidopsis thaliana"}, {"大肠杆菌", "coli"}, {"酿酒酵母", "cerevisiae yeast"}, {"肉毒", "botul"}, {"金黄色葡萄球菌", "aureus mrsa"}, {"梭菌", "clostrid difficile"}, {"结核", "tubercul tb"}, {"疫苗", "vaccin"}, {"华氏", "fahrenheit °f"}, {"摄氏", "celsius °c"}, {"淋病", "gonor"}, {"艾滋", "hiv aids"},
            {"青少年", "adolesc teen youth young"}, {"火箭", "missile rockets"}, {"殖民", "colonial"}, {"电动汽车", "electric"}, {"异氰酸", "isocyan"}, {"胆囊", "bladder chole"}, {"胆汁", "bile"}, {"白化病", "albin"}, {"电脑", "comput"}, {"足球", "football"}, {"大猩猩", "gorilla"}, {"羚羊", "antelope"}, {"贸易", "trade"}, {"汽车", "car auto vehicle"}, {"军事", "milit"}, {"恐龙", "dinosaur"}, {"圣经", "bibl"}, {"教会", "church"}, {"股票", "stock"}, {"游戏", "game"}};      // 译文里凭空多出原文没有的东西
        for (auto& x : ghost) if (has(out, x[0])) { bool in = false; for (auto& w : Glossary::split(x[1], " ")) in |= has(s, w.c_str()); if (!in) b += 3; }
        int z = cjkCount(out), w = 1; for (char c : src) w += c == ' '; if (z > w * 5 + 20 || (w > 8 && z < w * 3 / 5)) b += 3;
    } else { int z = cjkCount(src), w = 1; for (char c : out) w += c == ' ';
        bool neg = has(src, "没有") || has(src, "尚无") || has(src, "无显著") || has(src, "无明显"); for (size_t i = 0; !neg && (i = src.find("不", i)) != string::npos; i += 3) { neg = true; for (const char* k : {"同", "断", "仅", "良", "育", "足", "但", "等", "管", "论", "久", "利", "定", "稳", "均", "饱", "溶", "规", "易", "止", "过", "结", "适", "只", "完", "可", "一", "透", "锈"}) neg &= src.compare(i + 3, 3, k) != 0; } for (size_t i = 0; !neg && (i = src.find("未", i)) != string::npos; i += 3) neg = src.compare(i + 3, 3, "来") && src.compare(i + 3, 3, "知");
        if (string q = " " + lower(out); neg) { bool ok = false; for (const char* k : {" no", "not", "non", "without", " un", "never", "neither", "lack", "fail", "absen", "insignific", "inab", "incap", "less", "rather than", "instead", "exclu", "except", "free", "prevent", "stop", " lost", "loss", "avoid", "negative", "imposs", "difficult", "ineff", "inacc", "incons", "irr", "hardly", "scarce", "few", "yet to"}) ok |= has(q, k); if (!ok) b += 3; }      // 否定丢了意思就反了
        if (cjkCount(out)) b += 3; if (w > z * 2 + 15 || (z > 12 && w * 5 < z)) b += 3;
        static const char* ghost[][2] = {{"staph", "葡萄球菌"}, {"salmonell", "沙门"}, {"tubercul", "结核"}, {"escherichia", "大肠 埃希"}, {"streptococc", "链球菌"}, {"pneumonia", "肺炎"}, {"malaria", "疟"}, {"plague", "鼠疫 瘟"}, {"cancer", "癌 瘤"}, {"psoriasis", "银屑"}, {"infarct", "梗死 梗塞"}, {"influenza", "流感"}, {"smallpox", "天花"}, {"measles", "麻疹"}, {"syphilis", "梅毒"}, {"gonorr", "淋"}, {"hepatitis", "肝炎"}, {"leprosy", "麻风"}, {"cholera", "霍乱"}, {"rabies", "狂犬"}, {"diabet", "糖尿"}, {"chlamydia", "衣原体"}, {"police", "警"}, {"church", "教"}, {"missile", "导弹"}, {"reporter's", "记者"}, {"journalist", "记者"}};      // 原文没有的病名、菌名：灰葡萄孢菌 ≠ staphylococcus
        const string lo = lower(out), ls = lower(src); for (auto& x : ghost) if (has(lo, x[0]) && !has(ls, x[0])) { bool in = false; for (auto& w : Glossary::split(x[1], " ")) in |= has(src, w.c_str()); if (!in) b += 3; }
        double q = 0; for (auto& x : ghostNames(src, out, items, genera, gl)) q += x.half ? 1 : 3; b += std::min(6.0, q); }
    return b;
}
struct Engine { const nmt::Translator *fwd = nullptr, *rev = nullptr; bool big = true; };  // rev：反方向模型，用来核对
struct Weights { double fw = 0.3, rev = 1.0, flaw = 0.45; };
inline Weights& weights() { static Weights w; return w; }
// 翻译一批句子。① 直译，取束内各候选；② 有条目没译对的句子，只把译错的条目占位重译；③ 用反方向模型打分：
// 从哪个译文最能推回原文，哪个最忠实；再扣除硬伤，择优。
inline size_t midCut(const string& s, bool zh, bool list = false) {                 // 离正中最近的分句处（括号内的不算），返回标点之后的位置，0 为没有
    size_t best = 0; double lim = 0.42 * (double)s.size(); int deep = 0; auto see = [&](size_t p, double bias) { double d = std::abs((double)p - (double)s.size() / 2) + bias; if (d < lim) lim = d, best = p; };
    for (size_t i = 0; i < s.size(); ++i) { if (s[i] == '(' || s[i] == '[') ++deep; else if ((s[i] == ')' || s[i] == ']') && deep) --deep; if (deep) continue;
        if (list && !s.compare(i, 3, "、")) see(i + 3, 0); if (s[i] == ';') see(i + 1, -0.05 * (double)s.size()); else if (!s.compare(i, 3, "；")) see(i + 3, -0.05 * (double)s.size());
        else if (zh && ((s[i] == ',' && i + 1 < s.size() && i && !(isDg(s[i - 1]) && isDg(s[i + 1]))) || !s.compare(i, 3, "，"))) see(i + (s[i] == ',' ? 1 : 3), 0);
        else if (!zh && list && s[i] == ',' && i + 1 < s.size() && s[i + 1] == ' ') see(i + 1, 0);
        else if (!zh && s[i] == ',') for (const char* w : {" and ", " while ", " whereas ", " but ", " with ", " which "}) if (!s.compare(i + 1, strlen(w), w)) { see(i + 1, 0); break; } }
    return best;
}
// 反方向模型不认识的专名（Flammeovirga pacifica、citrus red mite）推不回原文，译对了反而吃亏：
// 直译译错、按词库改对的条目，在译文和原文里换成同一个代号，只比较句子其余部分。
template <class F> inline bool hideTerms(const vector<Item>& it, string& out, string& src, F wrong) {
    vector<const Item*> v; for (auto& x : it) if (x.target.size() > 1 && wrong(x)) v.push_back(&x); if (v.empty()) return false;
    vector<string> t; for (auto x : v) if (std::find(t.begin(), t.end(), x->target) == t.end()) t.push_back(x->target); std::sort(t.begin(), t.end(), [](const string& a, const string& b) { return a.size() > b.size(); });
    vector<char> done(t.size(), 0); bool any = false;
    for (size_t k = 0; k < t.size(); ++k) { string id = "X" + std::to_string(k + 1); string cap = t[k]; if (cap[0] >= 'a' && cap[0] <= 'z') cap[0] -= 32; for (auto& w : {t[k], cap}) for (size_t p = 0; (p = out.find(w, p)) != string::npos; p += id.size()) out.replace(p, w.size(), id), done[k] = any = true; }
    std::sort(v.begin(), v.end(), [](const Item* a, const Item* b) { return a->beg > b->beg; }); size_t last = src.size() + 1;
    for (auto x : v) { size_t k = std::find(t.begin(), t.end(), x->target) - t.begin(); if (!done[k] || x->end > last) continue; src.replace(x->beg, x->end - x->beg, "X" + std::to_string(k + 1)); last = x->beg; }
    return any;
}
inline vector<string> translateCore(const Engine& E, const Glossary* g, const vector<string>& ss, bool zhSrc, const Doc& known, std::ostream* dbg = nullptr, int depth = 0) {
    struct Cand { string text; double fw, rev, bad; int pass; int gap = 0; }; struct S { string norm; vector<Item> it; vector<Glossary::Fix> fx; vector<Cand> c; }; bool plant = known.count("#plant") > 0, fungi = known.count(zhSrc ? "#fungi" : "#bug") > 0; size_t n = ss.size(); vector<S> v(n); const auto& T = *E.fwd; const char* fmts[] = {"X%d", "T%d", "NP%d"};
    auto put = [&](S& s, const string& r, float fw, int pass) { if (r.empty()) return; string t = polish(s.norm, r, zhSrc, s.fx, plant, fungi); for (auto& x : s.c) if (x.text == t) return; s.c.push_back({t, fw, 0, flaws(s.norm, t, s.it, zhSrc, &known, g), pass}); };
    vector<string> in; for (size_t i = 0; i < n; ++i) { v[i].norm = trim(T.src.normalize(ss[i])); if (!zhSrc) for (size_t k; (k = v[i].norm.find("nov.-")) != string::npos;) v[i].norm.replace(k, 5, "nov. "); if (!zhSrc && !E.big) v[i].norm = plainEnglish(v[i].norm);
        if (zhSrc) {                                                                                     // 中文无主句补主语；换成模型译得准的等义说法
            string& q = v[i].norm; auto st = [&](std::initializer_list<const char*> l) { for (auto w : l) if (!q.compare(0, strlen(w), w)) return true; return false; };
            if ((st({"从"}) && (has(q, "分离") || has(q, "筛选") || has(q, "鉴定"))) || st({"筛选出", "筛选到", "筛选得到", "分离到", "分离得到", "分离出", "鉴定出", "鉴定到", "克隆到", "克隆得到", "克隆了"})) q = "我们" + q;
            if (size_t k = 0; st({"接种"})) if (k = q.find("后,"); k != string::npos && k > 6 && k < 60 && q.substr(6, k - 6).find(',') == string::npos) q = "用" + q.substr(6, k - 6) + "接种" + q.substr(k);
            for (const char* w : {"次之", "其次"}) for (size_t k = 0; (k = q.find(w, k)) != string::npos; k += 6) { size_t e = k + 6; if (e < q.size() && q.compare(e, 3, "。") && q[e] != '.' && q[e] != ';' && q[e] != ',' && q.compare(e, 3, "；")) continue; size_t a = k; while (a && q[a - 1] != ',' && q[a - 1] != ';' && q[a - 1] != '.' && !(a > 2 && !q.compare(a - 3, 3, "。"))) --a; string m = q.substr(a, k - a); if (m.size() < 6 || m.size() > 60) continue; if (!m.compare(0, 3, "以")) m.erase(0, 3); q.replace(a, e - a, "其次是" + m); k = a + 9 + m.size() - 6; }
            swapAll(q, "分离到", "分离得到"); swapAll(q, "拮抗作用", "拮抗活性"); swapAll(q, "正调控", "正向调控"); swapAll(q, "负调控", "负向调控");
            if (has(q, "株")) for (const char* w : {"细菌", "真菌"}) for (const char* e : {",", "。", ";", "."}) if (size_t k = q.find(string(w) + e); k != string::npos && q.rfind("株", k) != string::npos && q.substr(q.rfind("株", k), k - q.rfind("株", k)).find(',') == string::npos && has(q.substr(0, k), "分离得到")) q.insert(k + 6, "菌株"); }
        if (g) v[i].it = g->items(v[i].norm, zhSrc, known, &v[i].fx); in.push_back(v[i].norm); }
    auto R = T.batch(in, 3); if (R.empty() && n) return {}; for (size_t i = 0; i < n; ++i) for (auto& b : R[i]) put(v[i], b.text, b.score, 0);
    for (auto& x : v) if (!zhSrc && !x.it.empty()) {                                                   // 整句只有学名和“sp. nov.”之类：照抄，不翻译
        auto it = x.it; std::sort(it.begin(), it.end(), [](const Item& a, const Item& b) { return a.beg < b.beg; }); string t; size_t at = 0; bool all = true;
        auto gap = [&](size_t a, size_t b) { for (size_t i = a; i < b; ++i) if ((x.norm[i] & 0x80) || isAl(x.norm[i]) || isDg(x.norm[i])) all = false; t += x.norm.substr(a, b - a); };
        for (auto& q : it) { gap(at, q.beg); all = all && q.name; t += q.target; at = q.end; } gap(at, x.norm.size()); if (all) x.c.assign(1, {t, 0, 0, 0, 0}), x.it.clear();
    }
    for (auto& x : v) if (zhSrc && x.it.size() == 1 && x.it[0].name) {                                 // “分别为 A、B、……和 K。”只剩一串学名：不必翻译
        string h = trim(x.norm.substr(0, x.it[0].beg)), t = trim(x.norm.substr(x.it[0].end)); if (t != "" && t != "。" && t != ";" && t != "；" && t != "." && t != ",") continue;
        for (auto& w : {std::pair<const char*, const char*>{"分别为", "namely "}, {"分别是", "namely "}, {"即", "namely "}, {"它们是", "namely "}, {"包括", "including "}, {"主要包括", "mainly including "}, {"主要为", "mainly "}, {"依次为", "in order: "}, {"如", "such as "}, {"", ""}}) if (h == w.first) { x.c.assign(1, {w.second + x.it[0].target + (t == "" || t == "," ? "" : t == "。" || t == "." ? "." : ";"), 0, 0, 0, 0}); x.it.clear(); break; }
    }
    for (int pass = 1; pass <= 3; ++pass) {
        vector<size_t> id; vector<Mask> ms; in.clear();
        for (size_t i = 0; i < n; ++i) {
            S& s = v[i]; if (s.it.empty()) continue; double best = 99; for (auto& c : s.c) best = std::min(best, c.bad); if (best == 0) continue;
            vector<char> use(s.it.size(), 0); bool any = false; string all, la;                    // 所有候选里都没译对过的条目
            for (size_t k = 0; k < s.it.size(); ++k) { bool ok = pass < 3; for (auto& c : s.c) if (c.pass || pass == 1) ok = ok && satisfied(s.it[k], c.text, zhSrc ? lower(c.text) : la, zhSrc); if (!ok) use[k] = any = true; }
            if (!any) continue;
            if (pass == 2) for (size_t k = 0; k < s.it.size(); ++k) for (auto& c : s.c) if (!satisfied(s.it[k], c.text, zhSrc ? lower(c.text) : la, zhSrc)) use[k] = 1;
            id.push_back(i); ms.push_back(mask(s.norm, s.it, use, zhSrc, fmts[pass - 1])); in.push_back(ms.back().text);
        }
        if (id.empty()) break;
        R = T.batch(in, 3); if (R.empty()) return {};
        for (size_t k = 0; k < id.size(); ++k) for (int strict = 1; strict >= 0; --strict) {          // 代号全在最好；一个都不全时，能还原几个算几个
            size_t got = 0; for (auto& b : R[k]) { string t = unmask(ms[k], b.text, strict); if (!t.empty()) ++got, put(v[id[k]], t, b.score, pass); }
            if (got) break;
        }
    }
    const Weights& w = weights(); auto val = [&](const Cand& c) { return w.rev * c.rev + w.fw * c.fw - w.flaw * c.bad; }; auto pick = [&](const S& s) { const Cand* b = nullptr; for (auto& c : s.c) if (!b || val(c) > val(*b)) b = &c; return b; };
    if (E.rev) {
        vector<string> a, b; vector<Cand*> to; for (auto& s : v) if (s.c.size() > 1) for (auto& c : s.c) {
            a.push_back(c.text); b.push_back(s.norm); to.push_back(&c); c.rev = -99; if (!c.pass || s.it.empty()) continue;
            string x = c.text, y = s.norm; if (hideTerms(s.it, x, y, [&](const Item& t) { for (auto& o : s.c) if (!o.pass && !satisfied(t, o.text, zhSrc ? lower(o.text) : string(), zhSrc)) return true; return false; })) a.push_back(x), b.push_back(y), to.push_back(&c); }
        vector<int> gp; vector<float> r = a.empty() ? vector<float>() : E.rev->score(a, b, &gp); if (r.size() != a.size()) return {}; for (size_t k = 0; k < r.size(); ++k) if (r[k] > to[k]->rev) to[k]->rev = r[k], to[k]->gap = gp[k];
        // 长句最好的译文仍有硬伤（多半是漏译了一截）：从中间的逗号断开，两半分别译，再和整句的译文比
        vector<size_t> id; in.clear(); if (depth < 2) for (size_t i = 0; i < n; ++i) { const Cand* c = pick(v[i]); bool huge = T.src.encode(v[i].norm).size() > 95; bool lost = c && c->gap >= 6; if (!c || (c->bad < 2.5 && !huge && !lost)) continue; size_t len = 0;      // 模型译到约 100 个词元就想收尾，超长句一律断开再译一遍作比较
            for (char q : v[i].norm) len += zhSrc ? (q & 0xC0) != 0x80 : q == ' '; if (len < (lost ? (zhSrc ? 28u : 16u) : zhSrc ? 45u : 24u)) continue; size_t cut = midCut(v[i].norm, zhSrc), all = v[i].norm.size();
            if ((!cut || (huge && std::max(cut, all - cut) * 10 > all * 7)) && (huge || (zhSrc && c->bad >= 12))) if (size_t k = midCut(v[i].norm, zhSrc, true)) cut = k; if (!cut) continue; id.push_back(i); in.push_back(trim(v[i].norm.substr(0, cut))); in.push_back(trim(v[i].norm.substr(cut))); }
        if (!in.empty()) {
            vector<string> h = translateCore(E, g, in, zhSrc, known, nullptr, depth + 1); if (h.size() != in.size()) return {}; a.clear(); b.clear(); vector<size_t> own;
            for (size_t j = 0; j < id.size(); ++j) { S& s = v[id[j]]; string x = h[2 * j], y = h[2 * j + 1]; if (x.empty() || y.empty()) continue; bool semi = in[2 * j].back() == ';' || ends(in[2 * j], {"；"});
                if (zhSrc) { while (!x.empty() && strchr(".,; ", x.back())) x.pop_back(); size_t e = 0; while (e < y.size() && isAl(y[e])) ++e; bool nm = false; for (auto& q : s.it) if (q.name && !y.compare(0, std::min(q.target.size(), y.size()), q.target)) nm = true; static const char* fn[] = {"The", "This", "These", "It", "In", "A", "An", "At", "And", "Among", "Of", "With", "When", "After", "Both", "There", "Their", "Its", "They", "On", "By", "For", "But", "While", "All", "Then", "To", "From", "Under", "Compared", "Using", "Followed", "Respectively"}; if (!nm) for (auto f : fn) if (y.substr(0, e) == f) { y[0] += 32; break; } x += (semi ? "; " : ", ") + y; }
                else { while (ends(x, {"。", "，", "；"})) x.erase(x.size() - 3); x += (semi ? "；" : "，") + y; }
                size_t k0 = s.c.size(); put(s, x, (float)pick(s)->fw, 4); if (s.c.size() > k0) { own.push_back(id[j]), a.push_back(s.c.back().text), b.push_back(s.norm); string p = a.back(), t = s.norm; if (!s.it.empty() && hideTerms(s.it, p, t, [&](const Item& u) { for (auto& o : s.c) if (!o.pass && !satisfied(u, o.text, zhSrc ? lower(o.text) : string(), zhSrc)) return true; return false; })) own.push_back(id[j]), a.push_back(p), b.push_back(t); } }
            if (!a.empty()) { vector<float> q = E.rev->score(a, b, &gp); if (q.size() != a.size()) return {}; for (size_t j = 0; j < own.size(); ++j) if (Cand& c = v[own[j]].c.back(); (j && own[j] == own[j - 1] && q[j] > c.rev) || !j || own[j] != own[j - 1]) c.rev = q[j], c.gap = gp[j]; }
        }
    }
    vector<string> o;
    for (auto& s : v) {
        const Cand* b = pick(s);
        if (dbg) { *dbg << "# " << s.norm << "\n"; for (auto& x : s.it) *dbg << "[" << s.norm.substr(x.beg, x.end - x.beg) << "→" << x.target << "] "; *dbg << "\n"; for (auto& c : s.c) { char t[96]; snprintf(t, sizeof t, "%s %d fw%.2f rev%.2f bad%g gap%d ", &c == b ? "*" : " ", c.pass, c.fw, c.rev, c.bad, c.gap); *dbg << t << c.text << "\n"; } }
        o.push_back(b ? b->text : "");
    }
    return o;
}
// 总入口：形态描述句先走规则直译，规则认不全的分段和其他句子一起交给模型
// 期刊排版用的特殊连字符、撇号、空格 → 普通字符，否则术语匹配不上
inline string tidy(const string& s) {
    static const char* t[][2] = {{"\xE2\x80\x90", "-"}, {"\xE2\x80\x91", "-"}, {"\xC2\xAD", ""}, {"\xE2\x80\x99", "'"}, {"\xC2\xA0", " "}, {"\xE2\x80\x89", " "}, {"\xE2\x80\xAF", " "}, {"\xE2\x80\x8B", ""}, {"\xC2\xB9 H", "\xC2\xB9H"}, {"\xC2\xB9\xC2\xB3 C", "\xC2\xB9\xC2\xB3" "C"}, {"\xEF\xAC\x81", "fi"}, {"\xEF\xAC\x82", "fl"}};
    string r; for (size_t i = 0; i < s.size();) { bool hit = false; if (!s.compare(i, 3, "US$")) { i += 2; continue; } if (s[i] & 0x80) for (auto& x : t) { size_t n = strlen(x[0]); if (!s.compare(i, n, x[0])) { r += x[1]; i += n; hit = true; break; } } if (!hit) r += s[i++]; } return r;
}
// 摘要小标题：【目的】…、目的：…，以及网页上与正文粘在一起的“目的研究…”“ObjectiveTo…”（中文要全文确认是这种格式，记为 #heads）。返回译好的标题，并从句中去掉
inline const vector<std::array<const char*, 2>>& heads(bool zh) {
    static const vector<std::array<const char*, 2>> z = {{"材料与方法", "Materials and Methods"}, {"材料和方法", "Materials and Methods"}, {"创新点", "Novelty"}, {"局限性", "Limitations"}, {"目的", "Objective"}, {"目标", "Objective"}, {"背景", "Background"}, {"方法", "Methods"}, {"结果", "Results"}, {"结论", "Conclusion"}, {"讨论", "Discussion"}, {"意义", "Significance"}};
    static const vector<std::array<const char*, 2>> e = {{"Materials and methods", "材料与方法"}, {"Materials and Methods", "材料与方法"}, {"Objectives", "目的"}, {"Objective", "目的"}, {"Aims", "目的"}, {"Aim", "目的"}, {"Purpose", "目的"}, {"Background", "背景"}, {"Methods", "方法"}, {"Method", "方法"}, {"Results", "结果"}, {"Result", "结果"}, {"Conclusions", "结论"}, {"Conclusion", "结论"}, {"Discussion", "讨论"}, {"Significance", "意义"}};
    return zh ? z : e;
}
inline bool glued(const string& rest) {        // “结果表明”“目的是”不是标题
    static const char* no[] = {"表明", "显示", "发现", "证明", "提示", "说明", "证实", "揭示", "见", "是", "的", "和", "与", "为", "在于", "上", "中", "及", "如", "也", "均", "基因", "学", "论", "，", ",", "、", "）", ")", "。", "."};
    for (const char* w : no) if (!rest.compare(0, strlen(w), w)) return false; return rest.size() > 6;
}
inline string heading(string& s, bool zh, bool all) {
    static const char* br[][2] = {{"【", "】"}, {"[", "]"}, {"［", "］"}, {"〔", "〕"}};
    for (auto& b : br) if (size_t n = strlen(b[0]); !s.compare(0, n, b[0])) { size_t e = s.find(b[1]); if (e == string::npos || e > 30) continue; string k = trim(s.substr(n, e - n)), rest = trim(s.substr(e + strlen(b[1]))); if (rest.empty()) continue; for (auto& x : heads(zh)) if (k == x[0]) { s = rest; return zh ? string("[") + x[1] + "] " : string("【") + x[1] + "】"; } }
    for (auto& x : heads(zh)) if (size_t n = strlen(x[0]); !s.compare(0, n, x[0])) {
        string rest = s.substr(n); bool colon = false; for (const char* c : {":", "：", " :"}) if (!colon && !rest.compare(0, strlen(c), c)) colon = true, rest = rest.substr(strlen(c)); bool sp = !rest.empty() && rest[0] == ' '; rest = trim(rest); if (rest.size() < 7) return "";
        if (colon || (zh ? all && glued(rest) : (!sp || all) && isUp(rest[0]) && (isLo(rest[1]) || rest[1] == ' ' || rest[1] == '.' || isDg(rest[1]) || (isUp(rest[1]) && (all || n > 6))))) { s = rest; return zh ? string(x[1]) + ": " : string(x[1]) + "："; }
        return "";
    }
    return "";
}
// 模型的字符归一会把上标压成普通数字：1×10⁶ → 1×106、10⁻³ → 10−3、m² → m2。译完按原文补回来
inline string supers(const string& s, string r) {
    static const char* sup[] = {"⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹", "⁻", "⁺"}; static const char pl[] = "0123456789-+"; auto at = [&](size_t i) { for (int k = 0; k < 12; ++k) if (!s.compare(i, strlen(sup[k]), sup[k])) return k; return -1; };
    vector<string> done;
    for (size_t i = 0; i < s.size();) {
        if (!(s[i] & 0x80) || at(i) < 0) { ++i; continue; } size_t b = i; string u, p; for (int k; i < s.size() && (k = at(i)) >= 0; i += strlen(sup[k])) u += sup[k], p += pl[k];
        size_t q = b; bool gap = q && s[q - 1] == ' '; if (gap) --q; size_t l = q; while (l && (isDg(s[q - 1]) ? isDg(s[l - 1]) : isAl(s[l - 1]))) --l; string base = s.substr(l, q - l); bool ten = base == "10", iso = false;
        if (gap && !ten) base.clear(); if (base.empty() || (isDg(base[0]) && !ten)) { size_t e = i; while (e < s.size() && isAl(s[e])) ++e; if (e == i || e - i > 2 || !isUp(s[i]) || p.size() > 2) continue; base = s.substr(i, e - i); iso = true; }      // ¹³C
        string key = iso ? u + base : base + u; if (std::find(done.begin(), done.end(), key) != done.end()) continue; done.push_back(key);
        if (ten && s.find("10" + p) != string::npos) continue;                                     // 原文另有普通数字 106，分不清就不动
        for (size_t f = 0; (f = r.find(iso ? p : base, f)) != string::npos;) {
            size_t e = f + (iso ? p : base).size(); if (f && (isAl(r[f - 1]) || isDg(r[f - 1]))) { f = e; continue; } if (iso) { if (r.compare(e, base.size(), base) || (e + base.size() < r.size() && isAl(r[e + base.size()]))) { f = e; continue; } r.replace(f, e - f, u); f += u.size() + base.size(); continue; }
            if (ten && e < r.size() && r[e] == ' ') ++e; bool ok = true; for (char c : p) { if (e < r.size() && r[e] == c) { ++e; continue; } size_t m = 0; if (c == '-') for (const char* w : {"−", "–", "⁻"}) if (!r.compare(e, strlen(w), w)) m = strlen(w); if (!m) { ok = false; break; } e += m; }
            if (!ok || (e < r.size() && isDg(r[e]))) { f += base.size(); continue; } r.replace(f, e - f, base + u); f += base.size() + u.size();
        }
    }
    return r;
}
// PDF 里用 Symbol 字体排的符号，复制出来是 U+F0xx 的“乱码”：还原成 − μ β ± × ≤ 等
inline string symbolFont(const string& s) {
    if (s.find("\xEF\x80") == string::npos && s.find("\xEF\x81") == string::npos && s.find("\xEF\x82") == string::npos && s.find("\xEF\x83") == string::npos) return s;
    static const std::unordered_map<int, const char*> m = {{0x44, "Δ"}, {0x53, "Σ"}, {0x57, "Ω"}, {0x46, "Φ"}, {0x61, "α"}, {0x62, "β"}, {0x63, "χ"}, {0x64, "δ"}, {0x65, "ε"}, {0x66, "φ"}, {0x67, "γ"}, {0x68, "η"}, {0x6B, "κ"}, {0x6C, "λ"}, {0x6D, "μ"}, {0x6E, "ν"}, {0x70, "π"}, {0x71, "θ"}, {0x72, "ρ"}, {0x73, "σ"}, {0x74, "τ"}, {0x77, "ω"}, {0x78, "ξ"}, {0x79, "ψ"}, {0x7A, "ζ"}, {0xA2, "′"}, {0xA3, "≤"}, {0xA5, "∞"}, {0xAE, "→"}, {0xB0, "°"}, {0xB1, "±"}, {0xB2, "″"}, {0xB3, "≥"}, {0xB4, "×"}, {0xB7, "·"}, {0xB8, "÷"}, {0xB9, "≠"}, {0xBB, "≈"}, {0xD7, "·"}};
    string r; for (size_t i = 0; i < s.size();) { if ((uint8_t)s[i] == 0xEF && i + 2 < s.size() && (uint8_t)s[i + 1] >= 0x80 && (uint8_t)s[i + 1] <= 0x83) { int c = (((uint8_t)s[i + 1] & 3) << 6) | ((uint8_t)s[i + 2] & 63); auto it = m.find(c); if (it != m.end()) r += it->second; else if (c >= 0x20 && c < 0x7F && !((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) r += (char)c; i += 3; } else r += s[i++]; }
    return r;
}
// 网页排版把上下标与前后的字母隔开：hm ²、P ₂ O ₅、Ca(NO ₃) ₂、LT ₅₀、kg·hm \-2 → 连上（同位素 ¹³C 除外）
inline string joinSup(const string& s0) {
    string s = s0; for (auto& x : {std::pair<const char*, const char*>{"¹", "1"}, {"²", "2"}, {"³", "3"}}) for (const char* m : {" - ", " -", "- ", "-", " − ", " −", "− ", "−", " – ", " –"}) for (size_t i = 0; (i = s.find(string(m) + x.first, i)) != string::npos; ++i) if (i && isAl(s[i - 1])) s.replace(i, strlen(m) + strlen(x.first), string("-") + x.second);      // kg − ¹ → kg-1
    auto len = [&](size_t i) -> size_t { if (i + 1 < s.size() && (uint8_t)s[i] == 0xC2 && ((uint8_t)s[i + 1] == 0xB2 || (uint8_t)s[i + 1] == 0xB3 || (uint8_t)s[i + 1] == 0xB9)) return 2; if (i + 2 < s.size() && (uint8_t)s[i] == 0xE2 && (((uint8_t)s[i + 1] == 0x82 && (uint8_t)s[i + 2] >= 0x80 && (uint8_t)s[i + 2] <= 0x8B) || ((uint8_t)s[i + 1] == 0x81 && (uint8_t)s[i + 2] >= 0xB0))) return 3; return 0; };
    for (size_t i = 0; (i = s.find("l0", i)) != string::npos; ++i) if ((!i || !(isAl(s[i - 1]) || isDg(s[i - 1]))) && (len(i + 2) || (i + 2 < s.size() && s[i + 2] == ' ' && len(i + 3)))) s[i] = '1';      // 识别错的 l0⁸
    string r; bool sub = false; for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == ' ' && i && (isAl(s[i - 1]) || isDg(s[i - 1]) || s[i - 1] == ')')) {
            if (size_t e = i + 1; len(e)) { bool low = (uint8_t)s[e] == 0xE2 && (uint8_t)s[e + 1] == 0x82; while (size_t k = len(e)) e += k; if ((low || s[i - 1] != ')') && !(e < s.size() && isUp(s[e]) && !low && (uint8_t)s[i + 1] != 0xE2)) { sub = low; continue; } }
            size_t e = i + 1; if (e < s.size() && s[e] == '\\') ++e; size_t m = 0; for (const char* w : {"-", "−", "–"}) if (!s.compare(e, strlen(w), w)) m = strlen(w); size_t u = i; while (u && isAl(s[u - 1])) --u;
            if (m && u < i && i - u < 5 && ((u > 1 && !s.compare(u - 2, 2, "·")) || (u && (s[u - 1] == '/' || s[u - 1] == '.')) || (u > 2 && !s.compare(u - 3, 3, "•")) || (u > 2 && !s.compare(u - 3, 3, "μ"))) && e + m < s.size() && s[e + m] >= '1' && s[e + m] <= '3' && !(e + m + 1 < s.size() && (isDg(s[e + m + 1]) || s[e + m + 1] == '.'))) { i = e - 1; continue; }
        }
        if (s[i] == ' ' && sub && i > 2 && (uint8_t)s[i - 3] == 0xE2 && (uint8_t)s[i - 2] == 0x82 && i + 1 < s.size() && isUp(s[i + 1])) {      // P₂ O₅：下标后面接着另一个元素
            size_t e = i + 1; while (e < s.size() && isAl(s[e])) ++e; string w = s.substr(i + 1, e - i - 1); bool el = false; for (const char* x : {"O", "OH", "Cl", "SO", "PO", "HPO", "CO", "NO", "SeO", "H", "N", "S", "MoO", "SiO", "HCO"}) el |= w == x; bool nx = len(e) || (e < s.size() && s[e] == ' ' && len(e + 1)) || w == "O" || w == "OH"; if (el && nx) continue; }
        r += s[i]; }
    return r;
}
inline vector<string> translatePlain(const Engine& E, const Glossary* g, const vector<string>& ss0, bool zhSrc, const Doc& known0, std::ostream* dbg);
inline vector<string> translate(const Engine& E, const Glossary* g, const vector<string>& ss0, bool zhSrc, const Doc& known0, std::ostream* dbg = nullptr) {
    vector<string> ss, r(ss0.size()); vector<size_t> id; for (size_t i = 0; i < ss0.size(); ++i) { bool w = false; for (size_t k = 0; k < ss0[i].size() && !w;) { int n; uint32_t c = cp(ss0[i], k, &n); w = c < 0x80 ? isAl((char)c) || isDg((char)c) : isCjk(c) || (c >= 0xC0 && c < 0x590); k += n; } if (!w) { r[i] = ss0[i]; continue; } id.push_back(i); ss.push_back(joinSup(symbolFont(ss0[i]))); }      // 只有标点、符号的一行：照抄，不翻译
    if (zhSrc) for (auto& x : ss) for (size_t k = 1; k < x.size(); ++k) if (splitDecimal(x, k)) x.erase(k + 1, 1);
    if (ss.empty()) return r; auto o = translatePlain(E, g, ss, zhSrc, known0, dbg); if (o.size() != ss.size()) return {}; for (size_t i = 0; i < o.size(); ++i) r[id[i]] = supers(ss[i], o[i]); return r;
}
inline vector<string> translatePlain(const Engine& E, const Glossary* g, const vector<string>& ss0, bool zhSrc, const Doc& known0, std::ostream* dbg) {
    auto known = known0; if (g) known.insert(g->genera.begin(), g->genera.end());
    vector<string> ss; for (auto& x : ss0) ss.push_back(zhSrc ? zhNorm(symbolFont(x)) : tidy(symbolFont(x)));
    for (auto& x : ss) for (size_t k = 0; (k = x.find('\\', k)) != string::npos; ++k) if (k + 1 < x.size() && strchr(".-+#*_", x[k + 1])) x.erase(k, 1);      // 网页复制来的 Markdown 转义：0\\.2%
    if (!zhSrc) for (auto& x : ss) for (auto& w : {std::pair<const char*, const char*>{"filed experiment", "field experiment"}, {"filed trial", "field trial"}, {"filed test", "field test"}, {"filed condition", "field condition"}, {"filed stud", "field stud"}, {"filed survey", "field survey"}, {"extudate", "exudate"}, {"Filed experiment", "Field experiment"}, {"Filed trial", "Field trial"}}) swapAll(x, w.first, w.second);      // 论文里常见的笔误：filed experiment
    if (!zhSrc) for (auto& x : ss) for (const char* d : {"·", "•"}) for (size_t k = 0, n = strlen(d); (k = x.find(d, k)) != string::npos; ++k) {      // metalaxyl·hymexazol：复配药名，隔开才认得出
        size_t a = k, e = k + n; while (a && isLo(x[a - 1])) --a; while (e < x.size() && isLo(x[e])) ++e; if ((k - a > 5 || (k > 2 && x[k - 2] == '-' && isUp(x[k - 1]))) && e - k - n > 5) x.replace(k, n, " + "); }
    if (zhSrc) for (auto& x : ss) { for (const char* w : {"科赫式法则", "柯赫式法则", "科赫氏法则", "科赫法则"}) swapAll(x, w, "柯赫氏法则"); for (const char* d : {" • ", "•", " · ", "・"}) for (size_t k = 0, n = strlen(d); (k = x.find(d, k)) != string::npos; ++k) if (k && (x[k - 1] & 0x80) && k + n < x.size() && (x[k + n] & 0x80)) x.replace(k, n, "·"); swapAll(x, "β -", "β-"); swapAll(x, "α -", "α-"); }
    if (zhSrc) for (auto& x : ss) { auto ps = pairs(x); for (size_t i = ps.size(); i--;) {                    // “顶瓶梗霉属 Acrophialophora 降解……”：不带括号、中外文并列的分类名，只留外文，免得中文名又被直译一遍
        auto& p = ps[i]; if (p.latin || p.name < 9 || !isUp(p.to[0]) || p.to.find(' ') != string::npos || p.end < p.to.size() || x.compare(p.end - p.to.size(), p.to.size(), p.to) || trim(x.substr(p.name, p.end - p.name)) != p.to) continue;
        for (auto& g : known.gloss) if (size_t n = g.first.size(); g.second == p.to && p.name >= n && !x.compare(p.name - n, n, g.first)) { x.replace(p.name - n, p.end - p.to.size() - (p.name - n), p.name > n ? " " : ""); known[p.to] = 1; break; } } }
    vector<string> h(ss.size()); for (size_t i = 0; i < ss.size(); ++i) h[i] = heading(ss[i], zhSrc, known.count("#heads") > 0);      // 【目的】【方法】【结果】【结论】：标题单独译，正文不受干扰
    if (zhSrc) for (auto& x : ss) for (const char* w : {"说明", "表明", "证明", "提示", "显示", "证实", "暗示"}) if (x.size() > 30 && !x.compare(0, 6, w) && x.compare(6, 3, "书") && x.compare(6, 3, "了")) { x = "这" + x; break; }      // “说明80℃干热处理……”：省略了主语
    if (zhSrc) { auto r = translateCore(E, g, ss, zhSrc, known, dbg); for (size_t i = 0; i < r.size(); ++i) r[i] = h[i] + r[i]; return r; }
    vector<vector<morph::Part>> P(ss.size()); vector<string> in; vector<char> d(ss.size(), 0);
    for (size_t i = 0; i < ss.size(); ++i) {
        string at; vector<Name> nm; morph::Noun noun = [&](const string& s, size_t b, string& z) -> size_t {          // 学名、培养基等大写代号当名词，照抄
            if (at != s) at = s, nm = latinNames(s, &known); for (auto& n : nm) if (n.beg == b) { z = s.substr(b, n.end - b); return n.end - b; }
            size_t j = b; while (j < s.size() && (isUp(s[j]) || (j > b && isDg(s[j])))) ++j; if (j - b < 2 || j - b > 6 || (j < s.size() && isAl(s[j]))) return 0; z = s.substr(b, j - b); return j - b; };
        string n = trim(E.fwd->src.normalize(ss[i])); if (morph::describe(n, noun, P[i])) { d[i] = 1; for (auto& p : P[i]) if (p.zh.empty()) in.push_back(p.en); } else in.push_back(ss[i]);
    }
    vector<string> r; if (!in.empty()) { r = translateCore(E, g, in, zhSrc, known, dbg); if (r.size() != in.size()) return {}; }
    vector<string> o; size_t k = 0;
    for (size_t i = 0; i < ss.size(); ++i) { if (!d[i]) { o.push_back(h[i] + r[k++]); continue; } string t = h[i]; for (auto& p : P[i]) { if (!p.zh.empty()) { t += p.zh; continue; } string x = r[k++]; while (ends(x, {"。", "，", "；"})) x.erase(x.size() - 3); t += x; } o.push_back(t); }
    return o;
}
// ---------------------------------------------------------------- 译完核对：数字、学名与原文对不上的地方
struct Doubt { char kind; string text; };      // '+' 译文多出来的（text 为译文片段）；'-' 原文有、译文里找不到的（text 为原文片段）；'?' 原文没有依据的学名
inline vector<Doubt> doubts(const Glossary& g, const string& src0, const string& out, bool zhSrc, const Doc& known) {
    vector<Doubt> r; const string src = joinSup(zhSrc ? zhNorm(symbolFont(src0)) : tidy(symbolFont(src0))); auto add = [&](char k, const string& t) { for (auto& x : r) if (x.kind == k && x.text == t) return; r.push_back({k, t}); };
    for (auto& x : lostNumbers(src, out)) if (size_t e = x.at + x.s.size(); !(x.at < 2 && (src[e] == ')' || src[e] == '.' || !src.compare(e, 3, "）")))) add('-', x.s);      // 句首的编号 1) 不算
    for (auto& x : lostNumbers(out, src)) add('+', x.s);
    if (zhSrc) { Doc d = known; d.insert(g.genera.begin(), g.genera.end()); vector<Glossary::Fix> fx; auto it = g.items(src, true, d, &fx); for (auto& x : ghostNames(src, out, it, &d, &g)) add('?', x.name); }
    return r;
}
} // namespace text
