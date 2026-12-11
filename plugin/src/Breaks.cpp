/* SPDX-License-Identifier: MPL-2.0 */
#include "Breaks.hpp"
#include "DistrhoPluginUtils.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <set>
#include <sstream>

namespace chp {

static std::mutex libLock;
static std::atomic<uint32_t> nextId{1};

Library &Library::get()
{
    static Library lib;
    return lib;
}

static std::vector<std::string> split(const std::string &s, char c)
{
    std::vector<std::string> out;
    std::string cur;
    for (char ch : s) {
        if (ch == c) {
            out.push_back(cur);
            cur.clear();
        } else
            cur += ch;
    }
    out.push_back(cur);
    return out;
}

bool Library::load(const std::string &dir)
{
    std::lock_guard<std::mutex> g(libLock);
    if (loaded_)
        return !entries_.empty();
    std::ifstream f(dir + "/index.txt");
    if (!f)
        return false;
    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty() || line[0] == '#')
            continue;
        auto p = split(line, '|');
        if (p.size() < 7)
            continue;
        LibraryEntry e;
        e.file = p[0];
        e.name = p[1];
        e.category = p[2];
        e.bpm = std::strtof(p[3].c_str(), nullptr);
        e.bars = std::atoi(p[4].c_str());
        for (auto &s : split(p[6], ','))
            if (!s.empty())
                e.slices.push_back((uint32_t)std::strtoul(s.c_str(), nullptr, 10));
        int n = std::atoi(p[5].c_str());
        if (n < 1 || n > (int)BRK_MAX_SLICES || (int)e.slices.size() != n + 1 || e.bars < 1)
            continue;
        entries_.push_back(std::move(e));
        if ((int)entries_.size() >= 127)     /* (pBreak's last value is the user's WAV) */
            break;
    }
    dir_ = dir;
    loaded_ = true;
    return !entries_.empty();
}

static bool exists(const std::string &p)
{
    std::ifstream f(p);
    return (bool)f;
}

std::string findLibraryDir(const char *bundlePath)
{
    std::vector<std::string> tries;
    if (bundlePath && *bundlePath) {
        if (const char *res = DISTRHO_NAMESPACE::getResourcePath(bundlePath))
            tries.push_back(std::string(res) + "/breaks");
        tries.push_back(std::string(bundlePath) + "/Contents/Resources/breaks");
    }
    if (const char *bin = DISTRHO_NAMESPACE::getBinaryFilename()) {    /* .../Contents/<arch>/x.so -> Contents */
        std::string b(bin);
        for (int up = 0; up < 3; up++) {
            size_t s = b.find_last_of("/\\");
            if (s == std::string::npos)
                break;
            b = b.substr(0, s);
            tries.push_back(b + "/Resources/breaks");
            tries.push_back(b + "/breaks");
        }
    }
    if (const char *env = std::getenv("CHOPPAH_BREAKS"))
        tries.insert(tries.begin(), env);
    for (auto &t : tries)
        if (exists(t + "/index.txt"))
            return t;
    return std::string();
}

/* ------------------------------------------------------------------------------------------------ WAV reading --- */
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

/* integer PCM (8, 16, 24, 32 bits), IEEE float (32, 64) and WAVE_FORMAT_EXTENSIBLE holding either; mono mixed */
bool readWav(const std::string &path, std::vector<float> &mono, uint32_t &rate, std::string *err)
{
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        if (err) *err = "can't open " + path;
        return false;
    }
    std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (d.size() < 12 || std::memcmp(d.data(), "RIFF", 4) || std::memcmp(d.data() + 8, "WAVE", 4)) {
        if (err) *err = "not a WAV file";
        return false;
    }
    uint16_t fmt = 0, ch = 0, bits = 0;
    const uint8_t *data = nullptr;
    size_t dlen = 0;
    size_t i = 12;
    while (i + 8 <= d.size()) {
        uint32_t len = rd32(&d[i + 4]);
        const uint8_t *c = &d[i + 8];
        size_t avail = d.size() - (i + 8);
        if (!std::memcmp(&d[i], "fmt ", 4) && len >= 16 && avail >= 16) {
            fmt = rd16(c);
            ch = rd16(c + 2);
            rate = rd32(c + 4);
            bits = rd16(c + 14);
            if (fmt == 0xFFFE && len >= 26 && avail >= 26)
                fmt = rd16(c + 24);
        } else if (!std::memcmp(&d[i], "data", 4)) {
            data = c;
            dlen = std::min<size_t>(len, avail);
        }
        i += 8 + len + (len & 1u);
    }
    if (!data || !ch || !rate || (fmt != 1 && fmt != 3) || (fmt == 1 && bits != 8 && bits != 16 && bits != 24 && bits != 32) ||
        (fmt == 3 && bits != 32 && bits != 64)) {
        if (err) *err = "unsupported WAV format (PCM 8/16/24/32-bit or float 32/64-bit)";
        return false;
    }
    size_t bps = bits / 8, frame = bps * ch, n = dlen / frame;
    mono.assign(n, 0.0f);
    for (size_t k = 0; k < n; k++) {
        double acc = 0.0;
        for (uint16_t c = 0; c < ch; c++) {
            const uint8_t *s = data + k * frame + c * bps;
            double v;
            if (fmt == 3)
                v = bits == 32 ? (double)[&] { float x; std::memcpy(&x, s, 4); return x; }()
                               : [&] { double x; std::memcpy(&x, s, 8); return x; }();
            else if (bits == 8) v = ((int)s[0] - 128) / 128.0;
            else if (bits == 16) v = (int16_t)rd16(s) / 32768.0;
            else if (bits == 24) v = (int32_t)((uint32_t)s[0] << 8 | (uint32_t)s[1] << 16 | (uint32_t)s[2] << 24) / 2147483648.0;
            else v = (int32_t)rd32(s) / 2147483648.0;
            acc += v;
        }
        mono[k] = (float)(acc / ch);
    }
    return n > 0;
}

/* --------------------------------------------------------------------- preparation (tools/prep_breaks.py's) --- */
static double loudnessDb(const std::vector<float> &x, uint32_t rate)
{
    size_t w = std::max<size_t>(1, (size_t)(rate * 0.05));
    std::vector<double> win;
    size_t end = x.size() >= w ? x.size() - w + 1 : 1;
    for (size_t i = 0; i < end; i += w) {
        double e = 0.0;
        for (size_t k = i; k < i + w && k < x.size(); k++)
            e += (double)x[k] * x[k];
        win.push_back(e / w);
    }
    double mean = 0.0;
    for (double e : win) mean += e;
    mean /= win.size();
    double s = 0.0;
    size_t c = 0;
    for (double e : win)
        if (e > mean * 0.01) { s += e; c++; }
    if (!c) { for (double e : win) s += e; c = win.size(); }
    return 10.0 * std::log10(std::max(1e-12, s / c));
}

/* a look-ahead limiter (2 ms ahead, 40 ms release): the samples, its most gain off */
static std::vector<float> limitPeaks(const std::vector<float> &y, uint32_t rate, double ceiling, double *most)
{
    size_t n = y.size(), la = std::max<size_t>(1, (size_t)(rate * 0.002));
    std::vector<double> req(n), ahead(n), held(n);
    for (size_t i = 0; i < n; i++)
        req[i] = y[i] != 0.0f ? std::min(1.0, ceiling / std::fabs((double)y[i])) : 1.0;
    std::vector<size_t> q;
    size_t h = 0;
    for (size_t ii = n; ii-- > 0;) {
        while (q.size() > h && req[q.back()] >= req[ii]) q.pop_back();
        q.push_back(ii);
        while (q[h] > ii + la - 1) h++;
        ahead[ii] = req[q[h]];
    }
    double rel = 1.0 - std::exp(-1.0 / (rate * 0.04)), env = 1.0;
    for (size_t i = 0; i < n; i++) {
        env = ahead[i] < env ? ahead[i] : env + (1.0 - env) * rel;
        held[i] = env;
    }
    std::vector<float> out(n);
    double acc = (double)la;
    *most = 1.0;
    for (size_t i = 0; i < n; i++) {
        acc += held[i] - (i >= la ? held[i - la] : 1.0);
        double gi = std::min(acc / la, req[i]);
        *most = std::min(*most, gi);
        out[i] = (float)(y[i] * gi);
    }
    return out;
}

static std::vector<float> level(const std::vector<float> &x, uint32_t rate, double targetDb)
{
    double g = std::pow(10.0, (targetDb - loudnessDb(x, rate)) / 20.0), most;
    std::vector<float> out;
    for (int it = 0; it < 5; it++) {
        std::vector<float> y(x.size());
        for (size_t i = 0; i < x.size(); i++) y[i] = (float)(x[i] * g);
        out = limitPeaks(y, rate, 0.98, &most);
        double e = targetDb - loudnessDb(out, rate);
        if (std::fabs(e) < 0.2) break;
        g *= std::pow(10.0, e / 20.0);
    }
    return out;
}

/* an equal grid, each marker moved to the strongest rise of energy within a third of a 16th */
static std::vector<uint32_t> slicePoints(const std::vector<float> &x, int nslices, int steps)
{
    size_t n = x.size();
    std::vector<uint32_t> pts(nslices + 1);
    for (int i = 0; i <= nslices; i++) pts[i] = (uint32_t)(n * (uint64_t)i / nslices);
    const size_t hop = 256;
    std::vector<double> env;
    double prev = 0.0;
    for (size_t i = 0; i + hop < n; i += hop) {
        double e = 0.0;
        for (size_t k = i; k < i + hop; k++) e += (double)x[k] * x[k];
        env.push_back(std::max(0.0, e - prev));
        prev = e;
    }
    if (env.empty()) return pts;
    size_t reach = n / steps / 3;
    std::vector<uint32_t> moved = pts;
    for (int i = 1; i < nslices; i++) {
        long lo = std::max<long>(0, ((long)pts[i] - (long)reach) / (long)hop);
        long hi = std::min<long>((long)env.size() - 1, (long)(pts[i] + reach) / (long)hop);
        if (hi > lo) {
            long best = lo;
            for (long j = lo; j <= hi; j++)
                if (env[j] > env[best]) best = j;
            moved[i] = (uint32_t)(best * hop);
        }
    }
    /* each moved marker back onto its attack, to the sample: the first sample at 20 % of the peak around it, 1 ms
     * before it (as prep_breaks.py's played_slices: the 256-sample frames would otherwise cut into the hit) */
    for (int i = 1; i < nslices; i++) {
        if (moved[i] == pts[i])
            continue;
        const size_t a = moved[i] >= hop ? moved[i] - hop : 0, b = std::min(n, (size_t)moved[i] + 2 * hop);
        float pk = 0.0f;
        for (size_t k = a; k < b; k++) pk = std::max(pk, std::fabs(x[k]));
        size_t k = a;
        while (k < b && std::fabs(x[k]) < 0.2f * pk) k++;
        const size_t pre = (size_t)(n / (size_t)steps / 100) + 1;   /* (~1 ms at the tempos breaks are played) */
        moved[i] = (uint32_t)(k > pre ? k - pre : 0);
    }
    std::set<uint32_t> uniq(moved.begin(), moved.end());
    if ((int)uniq.size() != nslices + 1) return pts;
    return std::vector<uint32_t>(uniq.begin(), uniq.end());
}

static void finish(BreakData &d, uint32_t rate, const std::vector<uint32_t> &slices)
{
    brk_break_t &b = d.b;
    std::memset(&b, 0, sizeof b);
    b.pcm = d.pcm.data();
    b.len = (uint32_t)d.pcm.size();
    b.rate = rate;
    b.bpm_x100 = (uint32_t)std::lround(d.bpm * 100.0f);
    b.bars = (uint32_t)d.bars;
    b.nslices = (uint32_t)slices.size() - 1;
    for (size_t i = 0; i < slices.size() && i <= BRK_MAX_SLICES; i++)
        b.slice[i] = std::min(slices[i], b.len);
    b.slice[b.nslices] = b.len;
    b.split = 0;
    std::snprintf(b.name, sizeof b.name, "%.12s", d.name.c_str());
    d.id = nextId++;
    size_t n = d.pcm.size();
    for (int c = 0; c < kOverview; c++) {
        size_t a = n * c / kOverview, e = std::max(a + 1, n * (c + 1) / kOverview);
        int16_t mn = 0, mx = 0;
        for (size_t k = a; k < e && k < n; k++) {
            mn = std::min(mn, d.pcm[k]);
            mx = std::max(mx, d.pcm[k]);
        }
        d.peaks[c][0] = mn / 32768.0f;
        d.peaks[c][1] = mx / 32768.0f;
    }
}

std::unique_ptr<BreakData> loadFactory(int index, std::string *err)
{
    Library &lib = Library::get();
    if (index < 0 || index >= lib.count()) {
        if (err) *err = "no such break";
        return nullptr;
    }
    const LibraryEntry &e = lib.entries()[index];
    std::vector<float> x;
    uint32_t rate = 0;
    if (!readWav(lib.dir() + "/" + e.file, x, rate, err))
        return nullptr;
    auto d = std::make_unique<BreakData>();
    d->pcm.resize(x.size());
    for (size_t i = 0; i < x.size(); i++)
        d->pcm[i] = (int16_t)std::lround(std::max(-1.0f, std::min(1.0f, x[i])) * 32767.0f);
    d->name = e.name;
    d->category = e.category;
    d->bpm = e.bpm;
    d->bars = e.bars;
    d->factoryIndex = index;
    d->source = e.file;
    finish(*d, rate, e.slices);
    return d;
}

std::unique_ptr<BreakData> loadUserWav(const std::string &path, int barsChoice, std::string *err)
{
    std::vector<float> x;
    uint32_t rate = 0;
    if (!readWav(path, x, rate, err))
        return nullptr;
    /* (the file is the loop: its length, trailing quiet included, is whole bars) */
    double secs = (double)x.size() / rate;
    if (secs < 0.2 || secs > 30.0) {
        if (err) *err = "a loop of 0.2 to 30 seconds, please";
        return nullptr;
    }
    int bars = barsChoice == 1 ? 1 : barsChoice == 2 ? 2 : barsChoice == 3 ? 4 : 0;
    if (!bars) {                                           /* the bars that put it nearest 125 BPM */
        double best = 1e9;
        for (int b : {1, 2, 4}) {
            double bpm = 240.0 * b / secs, dist = std::fabs(std::log(bpm / 125.0));
            if (dist < best) { best = dist; bars = b; }
        }
    }
    double bpm = 240.0 * bars / secs;
    if (bpm < 40.0 || bpm > 300.0) {
        if (err) *err = "that loop's tempo comes out outside 40..300 BPM: try another bar count";
        return nullptr;
    }
    x = level(x, rate, -16.0);                             /* as loud as the factory breaks (prep_breaks --loudness) */
    auto d = std::make_unique<BreakData>();
    d->pcm.resize(x.size());
    for (size_t i = 0; i < x.size(); i++)
        d->pcm[i] = (int16_t)std::lround(std::max(-1.0f, std::min(1.0f, x[i])) * 32767.0f);
    size_t s = path.find_last_of("/\\");
    std::string stem = path.substr(s == std::string::npos ? 0 : s + 1);
    size_t dot = stem.find_last_of('.');
    if (dot != std::string::npos) stem = stem.substr(0, dot);
    for (auto &c : stem) c = (char)std::toupper((unsigned char)c);
    d->name = stem.substr(0, 11);
    d->category = "USER WAV";
    d->bpm = (float)bpm;
    d->bars = bars;
    d->source = path;
    finish(*d, rate, slicePoints(x, 16, 16 * bars));       /* 16 slices, as the firmware's --break-slices 16 */
    return d;
}

}  // namespace chp
