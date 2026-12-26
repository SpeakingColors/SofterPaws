// Softer Paws engine: finds resonances in the spectrum and turns them down. No JUCE, so the tests run without a host.
// The same maths as the mockup's engine (docs/mockup/index.html); tests/parity.js and engine_test check that both sound the same.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstring>
#include <vector>

namespace sp
{
constexpr double kPi = 3.14159265358979323846; constexpr int kBands = 220, kNodes = 8; using Buf = std::vector<float>;
struct Node { bool used = false, on = true; int type = 0; double f = 1000, g = 0, q = 1; bool operator== (const Node& o) const { return used == o.used && on == o.on && type == o.type && f == o.f && g == o.g && q == o.q; } };
struct Params
{
    int mode = 0, stereo = 0, key = 0, res = 1; bool delta = false, bypass = false, keyListen = false, freeze = false, autoGain = true;
    double depth = 5, detail = 50, attack = 5, release = 80, steady = 75, maxcut = 18, mix = 100, tiltDetail = 0, tiltAttack = 0, tiltRelease = 0, midAmt = 100, sideAmt = 100, keyGain = 0, keyLo = 20, keyHi = 20000, inGain = 0, outTrim = 0, dsAmt = 0, dsFreq = 5500; std::array<Node, kNodes> nodes {};
};
/** Sensitivity in dB and the 0 to 1 mask of all nodes at one frequency. */
inline std::pair<double, double> curve(const std::array<Node, kNodes>& nodes, double f)
{
    double s = 0, m = 1; for (auto& n : nodes) { if (! n.used || ! n.on) continue; const double o = std::log2(f / n.f); auto sq = [](double v) { return v * v; }; switch (n.type) { case 0: s += n.g * std::exp(-.5 * sq(o * n.q / .7)); break; case 1: s += n.g / (1 + std::exp(o * 4 * n.q)); break; case 2: s += n.g / (1 + std::exp(-o * 4 * n.q)); break; case 3: m *= 1 / (1 + std::exp(-o * 6 * n.q)); break; case 4: m *= 1 / (1 + std::exp(o * 6 * n.q)); break; case 5: m *= std::exp(-.5 * sq(o * n.q / 1.2)); break; case 6: m *= 1 - std::exp(-.5 * sq(o * n.q / .35)); break; default: s += n.g * std::clamp(o / 5, -1., 1.); } } return { s, m };
}
struct Picture { std::array<float, kBands> in, out, cut, key; float avg, most, deEss, makeup; bool hasKey; };
/** Pictures for the display: the audio side writes, the window reads. */
struct Ring { static constexpr int n = 8; std::array<Picture, n> pics {}; std::atomic<long long> at { 0 }; };

class Engine
{
public:
    Ring own; Ring* ring = &own;
    static int sizeFor(int res, double sr) { const int base = res == 0 ? 512 : res == 2 ? 4096 : 2048; return sr > 128000 ? base * 4 : sr > 64000 ? base * 2 : base; }
    int latency() const { return N; }
    void prepare(double rate, const Params& q)
    {
        sr = rate; p = q; N = sizeFor(p.res, sr); H = N / 4; K = N / 2 + 1; win.resize((size_t) N); double ws = 0; for (int i = 0; i < N; ++i) { win[(size_t) i] = (float) std::sqrt(.5 - .5 * std::cos(2 * kPi * i / N)); ws += win[(size_t) i]; } sc = 2 / ws; sc2 = sc * sc; const auto n = (size_t) N, k = (size_t) K;
        for (int c = 0; c < 2; ++c) { fifo[c].assign(n, 0); acc[c].assign(n, 0); outQ[c].assign((size_t) H, 0); d[c].assign(k, -140); red[c].assign(k, 0); st[c].assign(k, 0); cn[c].assign(k, 0); pk[c].assign(k, -140); ds[c].assign(k, -140); gf[c].assign(k, 1); } kfifo.assign(n, 0); keyRing.assign(n, 0); ringAt = 0; fill = 0; kd.assign(k, -140); dl.assign(k, -140); kfw.assign(k, 0); wt.assign(k, 1); aA.assign(k, 0); aR.assign(k, 0); oct.assign(k, 0); hw.assign(k, 1); hwE.assign(k, 1); E.assign(k, 0); tm.assign(k, 0); T2.assign(k, 0); pre.assign(k + 1, 0); dsw.assign(k, 0); kwt.assign(k, 0); z.assign(n, 0.); tw.resize(n / 2); for (size_t i = 0; i < n / 2; ++i) tw[i] = std::polar(1., -2 * kPi * (double) i / N); levels = 1; while ((1 << levels) <= K) ++levels; table.assign((size_t) levels * k, 0); lg.assign(k + 2, 0); for (size_t i = 2; i < lg.size(); ++i) lg[i] = lg[i / 2] + 1;
        const double hs = H / sr; su = std::exp(-hs / .03); sd = std::exp(-hs / .12); mkC = std::exp(-hs / .01); dsR = std::exp(-hs / .06); for (int i = 0; i < K; ++i) { const double f = std::max(1., i * sr / N), h = std::pow(f / 40, 4), sh = 1 / (1 + std::exp(-std::log2(f / 1500) * 3)); oct[(size_t) i] = (float) std::clamp(std::log2(f / 1000), -5., 5.); kwt[(size_t) i] = (float) (h / (1 + h) * (1 + 1.512 * sh)); }
        for (int b = 0; b < kBands; ++b) { bLo[b] = 20 * std::pow(1000., (b - .5) / (kBands - 1)) * N / sr; bHi[b] = 20 * std::pow(1000., (b + .5) / (kBands - 1)) * N / sr; } mkDb = dsS = eI = eO = 0; lvPk = -140; since = 0; avg = most = 0; gi = std::pow(10., p.inGain / 20); go = std::pow(10., p.outTrim / 20); lis = p.keyListen && p.key ? 1.f : 0.f; updW(); updT(); updD(); updDS(); updK();
    }
    /** Takes new settings at once. The size (res) only changes in prepare. */
    void set(const Params& q)
    {
        const auto& o = p; nW = nW || ! (o.nodes == q.nodes); nT = nT || o.attack != q.attack || o.release != q.release || o.tiltAttack != q.tiltAttack || o.tiltRelease != q.tiltRelease; nD = nD || o.detail != q.detail || o.tiltDetail != q.tiltDetail || o.mode != q.mode; nS = nS || o.dsFreq != q.dsFreq; relearn = relearn || o.depth != q.depth || o.detail != q.detail || o.maxcut != q.maxcut || o.mode != q.mode || ! (o.nodes == q.nodes); nK = nK || o.keyLo != q.keyLo || o.keyHi != q.keyHi; p = q;      // worked out once per frame, however often the host changes things
    }
    /** key may be null. */
    void process(float* L, float* R, const float* key, int n)
    {
        const bool ms = p.stereo == 2; const double gTo = p.bypass ? 1. : std::pow(10., p.inGain / 20), oTo = p.bypass ? 1. : std::pow(10., p.outTrim / 20), a = 1 - std::exp(-1 / (.01 * sr)); const float lTo = p.keyListen && p.key && ! p.bypass ? 1.f : 0.f;
        for (int i = 0; i < n; ++i)
        {
            gi += (gTo - gi) * a; go += (oTo - go) * a; lis += (lTo - lis) * (float) a; if (std::abs(gTo - gi) < 1e-7) gi = gTo; if (std::abs(oTo - go) < 1e-7) go = oTo; if (std::abs(lTo - lis) < 1e-4f) lis = lTo; const double l = (std::isfinite(L[i]) ? L[i] : 0) * gi, r = (std::isfinite(R[i]) ? R[i] : 0) * gi, k = key && std::isfinite(key[i]) ? key[i] : 0; const size_t j = (size_t) (N - H + fill);
            fifo[0][j] = (float) (ms ? (l + r) * .5 : l); fifo[1][j] = (float) (ms ? (l - r) * .5 : r); kfifo[j] = (float) k; const double kOld = keyRing[(size_t) ringAt] * gi; keyRing[(size_t) ringAt] = (float) k; if (++ringAt == N) ringAt = 0; const double oa = outQ[0][(size_t) fill], ob = outQ[1][(size_t) fill]; if (++fill == H) { frame(); fill = 0; }
            double x = ms ? oa + ob : oa, y = ms ? oa - ob : ob; if (lis > 0) { x += (kOld - x) * lis; y += (kOld - y) * lis; } L[i] = (float) (x * go); R[i] = (float) (y * go);
        }
    }
    float makeup() const { return (float) mkDb; }
private:
    static int rnd(double v) { return (int) std::floor(v + .5); } static double p10(double v) { return std::exp(v * .23025850929940457); } static double db(double v) { return 4.3429448190325175 * std::log(v); }
    void updW() { for (int k = 0; k < K; ++k) { const auto c = curve(p.nodes, std::max(5., k * sr / N)); wt[(size_t) k] = (float) std::min(4., c.second * std::pow(2., c.first / 6)); } }
    void updT() { const double hs = H / sr; for (size_t k = 0; k < (size_t) K; ++k) { const double ta = p.attack * std::pow(2., -(p.tiltAttack / 100) * oct[k] * .5) / 1000, tr = p.release * std::pow(2., -(p.tiltRelease / 100) * oct[k] * .5) / 1000; aA[k] = (float) std::exp(-hs / std::max(1e-4, ta)); aR[k] = (float) std::exp(-hs / std::max(1e-4, tr)); } }
    void updD() { const double bpH = N / sr, dd = p.detail / 100; double fe = .18 * std::pow(.03 / .18, dd), hzz = 500 * std::pow(120. / 500, dd), fr = .6 * std::pow(.25 / .6, dd); if (p.mode == 1) { fe *= 1.3; fr *= 1.2; } for (int k = 0; k < K; ++k) { const double tl = std::pow(2., -(p.tiltDetail / 100) * oct[(size_t) k] * .4); const int h = std::clamp(rnd(std::max(k * fe * tl, hzz * tl * bpH)), 1, std::max(1, K >> 3)); hwE[(size_t) k] = h; hw[(size_t) k] = std::clamp(rnd(std::max(k * fr * tl, 1.5 * h)), 2, K >> 2); } }
    void updDS() { for (int k = 0; k < K; ++k) { const double t = std::clamp(std::log2(std::max(1., k * sr / N) / p.dsFreq) * 2 + 1, 0., 1.); dsw[(size_t) k] = (float) (t * t * (3 - 2 * t)); } kLo = std::max(1, rnd(150. * N / sr)); kS = std::clamp(rnd(p.dsFreq * N / sr), kLo + 1, K - 1); kHi = std::min(K - 1, rnd(16000. * N / sr)); }
    void updK() { for (int k = 0; k < K; ++k) { const double f = std::max(1., k * sr / N); double v = 0; if (p.keyLo > 20.5 && f < p.keyLo) v -= 12 * std::log2(p.keyLo / f); if (p.keyHi < 19500 && f > p.keyHi) v -= 12 * std::log2(f / p.keyHi); kfw[(size_t) k] = (float) std::max(-60., v); } }
    void fft() { const size_t n = z.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(z[i], z[j]); } for (size_t len = 2; len <= n; len <<= 1) { const size_t h = len / 2, s = n / len; for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < h; ++k) { const auto w = tw[k * s], b = z[i + k + h]; const std::complex<double> t(b.real() * w.real() - b.imag() * w.imag(), b.real() * w.imag() + b.imag() * w.real()); z[i + k + h] = z[i + k] - t; z[i + k] += t; } } }
    /** Largest (or smallest) value in a window around every bin, any window size at the same cost. */
    template <class F> void slide(const Buf& x, Buf& o, F pick) { std::copy(x.begin(), x.end(), table.begin()); const size_t k = (size_t) K; for (int l = 1; l < levels; ++l) { const size_t half = (size_t) 1 << (l - 1); const float* a = &table[(size_t) (l - 1) * k]; float* b = &table[(size_t) l * k]; for (size_t i = 0; i + 2 * half <= k; ++i) b[i] = pick(a[i], a[i + half]); } for (int i = 0; i < K; ++i) { const int a = std::max(0, i - hwE[(size_t) i]), b = std::min(K - 1, i + hwE[(size_t) i]), l = lg[(size_t) (b - a + 1)]; const float* t = &table[(size_t) l * k]; o[(size_t) i] = pick(t[a], t[b - (1 << l) + 1]); } }
    void detect(const Buf& raw, int c)
    {
        auto &dsm = ds[c], &r = red[c]; double pa = p10(raw[0]), pb = pa; for (int k = 0; k < K; ++k) { const double pc = k < K - 1 ? p10(raw[(size_t) k + 1]) : pb, v = db((pa + 2 * pb + pc) * .25 + 1e-14); float& q = dsm[(size_t) k]; q = (float) (v + (q - v) * (v > q ? su : sd)); pa = pb; pb = pc; }
        slide(dsm, tm, [](float a, float b) { return std::max(a, b); }); slide(tm, T2, [](float a, float b) { return std::min(a, b); }); for (int k = 0; k < K; ++k) E[(size_t) k] = (float) (.25 * T2[(size_t) std::max(0, k - 1)] + .5 * T2[(size_t) k] + .25 * T2[(size_t) std::min(K - 1, k + 1)]);
        auto sum = [&](const Buf& x) { pre[0] = 0; for (size_t k = 0; k < (size_t) K; ++k) pre[k + 1] = pre[k] + x[k]; }; sum(E); for (int k = 0; k < K; ++k) { const int a = std::max(0, k - hw[(size_t) k]), b = std::min(K - 1, k + hw[(size_t) k]); const double r1 = (pre[(size_t) b + 1] - pre[(size_t) a]) / (b - a + 1); tm[(size_t) k] = (float) std::min((double) E[(size_t) k], r1 + 1); } sum(tm);
        const bool hard = p.mode == 1; const double amt = p.depth / 6 * (hard ? 1.4 : 1), t = hard ? 1 : 2, kn = 4;
        for (int k = 1; k < K; ++k) { const size_t i = (size_t) k; const int a = std::max(1, k - hw[i]), b = std::min(K - 1, k + hw[i]); const double e = E[i] - (pre[(size_t) b + 1] - pre[(size_t) a]) / (b - a + 1); double o; if (e <= t - kn / 2) o = 0; else if (e < t + kn / 2) { const double x = e - t + kn / 2; o = x * x / (2 * kn); } else o = e - t; double v = o * amt * wt[i]; if (hard) v *= std::clamp((E[i] + 66) / 30., 0., 1.5); else if (E[i] < -96) v = 0; v = std::min(v, p.maxcut); const double q = r[i]; r[i] = (float) (v + (q - v) * (v > q ? aA[i] : aR[i])); } r[0] = 0;
    }
    /** Keeps the cut still: small movements are averaged, loud moments count most, and between notes the cut waits instead of letting go. */
    void steady(int c)
    {
        if (p.key == 1 || p.steady <= 0 || p.depth <= 0) { st[c] = red[c]; return; } const double hs = H / sr, fall = 12 * hs, D = 8 * p.steady / 100, nm = std::max(1., (.02 + 1.48 * std::pow(p.steady / 100, 2)) / hs); auto &r = red[c], &s = st[c], &q = cn[c], &pkk = pk[c]; const auto& v0 = ds[c];
        for (size_t k = 1; k < (size_t) K; ++k) { const double v = v0[k]; pkk[k] = (float) std::max(v, pkk[k] - fall); if (v < pkk[k] - 24 || v < -100) continue; double o = s[k]; const double w = std::max(.02, p10(v - pkk[k])); q[k] = (float) std::min(nm, q[k] + w); o += (r[k] - o) * w / std::max(w, (double) q[k]); const double dd = r[k] - o; if (dd > D) o = r[k] - D; else if (dd < -D / 4) o = r[k] + D / 4; s[k] = (float) o; }
    }
    void frame()
    {
        if (nW) updW(); if (nT) updT(); if (nD) updD(); if (nS) updDS(); if (nK) updK(); if (relearn) for (auto& c : cn) for (float& v : c) v = std::min(v, 6.f); nW = nT = nD = nS = nK = relearn = false;      // after a knob move the held cuts follow at once
        const size_t n = (size_t) N, k1 = (size_t) K; for (size_t i = 0; i < n; ++i) z[i] = { fifo[0][i] * (double) win[i], fifo[1][i] * (double) win[i] }; fft(); specL.resize(k1); specR.resize(k1); for (size_t k = 0; k < k1; ++k) { const auto a = z[k], b = std::conj(z[(n - k) % n]); specL[k] = (a + b) * .5; specR[k] = (a - b) * std::complex<double>(0, -.5); d[0][k] = (float) db(std::norm(specL[k]) * sc2 + 1e-14); d[1][k] = (float) db(std::norm(specR[k]) * sc2 + 1e-14); } for (int c = 0; c < 2; ++c) std::memmove(fifo[c].data(), fifo[c].data() + H, sizeof(float) * (n - (size_t) H));
        const bool ext = p.key == 1; if (ext) { for (size_t i = 0; i < n; ++i) z[i] = kfifo[i] * (double) win[i]; fft(); for (size_t k = 0; k < k1; ++k) kd[k] = (float) (db(std::norm(z[k]) * sc2 + 1e-14)) + (float) p.keyGain + kfw[k]; } std::memmove(kfifo.data(), kfifo.data() + H, sizeof(float) * (n - (size_t) H));
        const Buf* A = &kd; bool two = false; if (! ext) { if (p.stereo == 0) { for (size_t k = 0; k < k1; ++k) dl[k] = (float) db(.5 * (std::norm(specL[k]) + std::norm(specR[k])) * sc2 + 1e-14); A = &dl; } else { A = &d[0]; two = true; } } if (! p.freeze) { detect(*A, 0); steady(0); if (two) { detect(d[1], 1); steady(1); } else { red[1] = red[0]; st[1] = st[0]; } }
        if (p.dsAmt > 0 && ! p.freeze) { double Eb = 0, Es = 0; for (int k = kLo; k < kS; ++k) Eb += (std::norm(specL[(size_t) k]) + std::norm(specR[(size_t) k])) * sc2; for (int k = kS; k <= kHi; ++k) Es += (std::norm(specL[(size_t) k]) + std::norm(specR[(size_t) k])) * sc2; double t = db((Es + 1e-14) / (Eb + 1e-14)) + 12; if (Es + Eb < 1e-9) t = 0; t = std::clamp(t, 0., p.dsAmt); dsS = t > dsS ? t : t + (dsS - t) * dsR; } else if (p.dsAmt <= 0) dsS = 0;
        const double mix = p.mix / 100; double ge = 0, pe = 0, gmax = 0, Ein = 0, Eo = 0;
        for (int c = 0; c < 2; ++c)
        {
            const double amt = p.stereo == 2 ? (c ? p.sideAmt : p.midAmt) / 100 : 1; const auto& S = c ? specR : specL; pre[0] = 0; for (size_t k = 0; k < k1; ++k) pre[k + 1] = pre[k] + st[c][k];
            for (int k = 0; k < K; ++k) { const size_t i = (size_t) k; const int h = std::max(1, rnd(k * .03)), a = std::max(0, k - h), b = std::min(K - 1, k + h); const double gr = (pre[(size_t) b + 1] - pre[(size_t) a]) / (b - a + 1) * amt + dsS * dsw[i], g = std::exp(-gr * .1151292546), gm = p.bypass ? 1 : p.delta ? mix * (1 - g) : 1 - mix + mix * g; gf[c][i] = (float) gm; const double pw = std::norm(S[i]), P = pw * kwt[i]; Ein += P; Eo += P * gm * gm; ge += (pw * sc2 + 1e-14) * gr; pe += pw * sc2 + 1e-14; gmax = std::max(gmax, gr); }
        }
        if (p.autoGain && ! p.bypass && ! p.delta && p.key != 1) { const double lv = db(Ein * sc2 + 1e-30), hs = H / sr; lvPk = std::max(lv, lvPk - 12 * hs); if (lv > -75 && lv > lvPk - 20) { const double a = 1 - std::exp(-hs / .05); eI += (Ein - eI) * a; eO += (Eo - eO) * a; const double t = std::clamp(db(eI / (eO + 1e-30)), -3., 6.); mkDb += (t - mkDb) * (1 - std::exp(-hs / .02)); } } else mkDb += (0 - mkDb) * (1 - mkC);
        const double mk = p10(mkDb / 2); for (size_t k = 0; k < k1; ++k) { gf[0][k] = (float) (gf[0][k] * mk); gf[1][k] = (float) (gf[1][k] * mk); } picture((ge / std::max(1e-12, pe)), gmax);
        // both channels back in one transform: conj in, conj out gives the inverse
        for (size_t k = 0; k < k1; ++k) { const auto l = specL[k] * (double) gf[0][k], r = specR[k] * (double) gf[1][k]; const std::complex<double> ir(-r.imag(), r.real()); z[k] = std::conj(l + ir); if (k > 0 && k < k1 - 1) { const auto lc = std::conj(l), rc = std::conj(r); z[n - k] = std::conj(lc + std::complex<double>(-rc.imag(), rc.real())); } } fft();
        const double s = .5 / N; for (size_t i = 0; i < n; ++i) { acc[0][i] += (float) (z[i].real() * s * win[i]); acc[1][i] += (float) (-z[i].imag() * s * win[i]); } for (int c = 0; c < 2; ++c) { std::copy(acc[c].begin(), acc[c].begin() + H, outQ[c].begin()); std::memmove(acc[c].data(), acc[c].data() + H, sizeof(float) * (n - (size_t) H)); std::fill(acc[c].end() - H, acc[c].end(), 0.f); }
    }
    float band(const Buf& x, int b) const { const double lo = bLo[b], hi = bHi[b]; if (hi - lo < 1) { const double q = std::clamp((lo + hi) / 2, 0., K - 1.001); const size_t i = (size_t) q; const float f = (float) (q - (double) i); return x[i] * (1 - f) + x[i + 1] * f; } float m = -1e9f; for (int k = std::max(0, (int) std::ceil(lo)); k <= std::min(K - 1, (int) std::floor(hi)); ++k) m = std::max(m, x[(size_t) k]); return m < -1e8f ? -140.f : m; }
    void picture(double g, double gm)
    {
        avg = std::max(avg, g); most = std::max(most, gm); since += H; if (since < sr / 30) return; since = 0; const bool ms = p.stereo == 2; const double am = ms ? p.midAmt / 100 : 1, as = ms ? p.sideAmt / 100 : 1; auto &I = tm, &O = T2, &C = E; for (size_t k = 0; k < (size_t) K; ++k) { const double oa = d[0][k] + 2 * db(gf[0][k] + 1e-9), ob = d[1][k] + 2 * db(gf[1][k] + 1e-9); I[k] = ms ? d[0][k] : std::max(d[0][k], d[1][k]); O[k] = (float) (ms ? oa : std::max(oa, ob)); C[k] = (float) (std::max(st[0][k] * am, st[1][k] * as) + dsS * dsw[k]); }
        const auto at = ring->at.load(); auto& q = ring->pics[(size_t) (at % Ring::n)]; q.hasKey = p.key == 1; for (int b = 0; b < kBands; ++b) { const size_t i = (size_t) b; q.in[i] = band(I, b); q.out[i] = band(O, b); q.cut[i] = p.bypass ? 0 : band(C, b); q.key[i] = q.hasKey ? band(kd, b) : -120; } q.avg = p.bypass ? 0 : (float) avg; q.most = p.bypass ? 0 : (float) most; q.deEss = (float) dsS; q.makeup = (float) mkDb; avg = most = 0; ring->at = at + 1;
    }
    bool nW = false, nT = false, nD = false, nS = false, nK = false, relearn = false; Params p; double sr = 48000, sc = 1, sc2 = 1, su = 0, sd = 0, mkC = 0, dsR = 0, mkDb = 0, dsS = 0, eI = 0, eO = 0, lvPk = -140, gi = 1, go = 1, avg = 0, most = 0; float lis = 0; int N = 2048, H = 512, K = 1025, fill = 0, ringAt = 0, kLo = 1, kS = 2, kHi = 3, since = 0, levels = 1;
    Buf win, fifo[2], acc[2], outQ[2], d[2], red[2], st[2], cn[2], pk[2], ds[2], gf[2], kfifo, keyRing, kd, dl, kfw, wt, aA, aR, oct, E, tm, T2, dsw, kwt, table; std::vector<int> hw, hwE, lg; std::vector<double> pre; std::vector<std::complex<double>> z, tw, specL, specR; double bLo[kBands] {}, bHi[kBands] {};
};
}
