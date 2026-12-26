// The controls and displays of the window, drawn like the mockup.
#pragma once
#include "Processor.h"
#include "kit/Shell.h"
using juce::Colour; using juce::Graphics; using juce::String; using RF = juce::Rectangle<float>; using RI = juce::Rectangle<int>; using Just = juce::Justification;
namespace hue { constexpr juce::uint32 hot = 0xffFF1383, good = 0xff02EBBA, sky = 0xff6CC9F5, lav = 0xffCD92FE, pur = 0xffA43DFF, yel = 0xffFFD100, muted = 0xffa8a4c8; }
inline void well(Graphics& g, RF r, const kit::Look& L, float rad) { r = r.reduced(.5f); g.setColour(juce::Colours::black.withAlpha(.28f)); g.fillRoundedRectangle(r, rad); g.setColour(L.ln); g.drawRoundedRectangle(r, rad, 1); }
inline void card(Graphics& g, RF r, const kit::Look& L) { g.setColour(juce::Colours::black.withAlpha(.22f)); g.fillRoundedRectangle(r.translated(0, 2), 12); r = r.reduced(.5f); g.setColour(L.pn); g.fillRoundedRectangle(r, 12); g.setGradientFill({ juce::Colours::white.withAlpha(.04f), 0, r.getY(), juce::Colours::transparentWhite, 0, r.getCentreY(), false }); g.fillRoundedRectangle(r, 12); g.setColour(L.ln); g.drawRoundedRectangle(r, 12, 1); }
/** Text on a base line, like a canvas draws it. */
inline void say(Graphics& g, const String& t, float x, float y, const juce::Font& f, Colour c, int j = -1) { g.setFont(f); g.setColour(c); juce::GlyphArrangement a; a.addLineOfText(f, t, 0, 0); const float w = juce::GlyphArrangement::getStringWidth(f, t); a.draw(g, juce::AffineTransform::translation(x - (j == 0 ? w * .5f : j > 0 ? w : 0), y)); }
inline String noteName(double f) { const int m = juce::roundToInt(12 * std::log2(f / 440) + 69); static const char* const n[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return String(n[((m % 12) + 12) % 12]) + String((int) std::floor(m / 12.) - 1); }

/** Knob with its name above and its value in a pill below. */
class PawKnob : public kit::ValueCtl
{
public:
    PawKnob(kit::Ui& u, juce::RangedAudioParameter& p, const par::Def& d, bool smallOne) : kit::ValueCtl(u, p, d.label, d.tip, { d.show, {} }), sm(smallOne), bip(d.bipolar) { setTitle(d.name); }
    void paint(Graphics& g) override
    {
        const auto& L = ui.L(); const float s = sm ? 34.f : 54.f, lw = sm ? 3.f : 4.f, cx = getWidth() * .5f, cy = (sm ? 17.f : 20.f) + s * .5f, r = s * .5f - lw * .5f - 1, a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f, av = a0 + (a1 - a0) * norm(), am = bip ? (a0 + a1) * .5f : a0;
        g.setColour(L.ttl); g.setFont(kit::fBold(sm ? 13.f : 14.f, 0)); g.drawText(name, 0, 0, getWidth(), sm ? 15 : 18, Just::centred, false); const juce::PathStrokeType st(lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); auto arc = [&](float f, float t, Colour c) { juce::Path q; q.addCentredArc(cx, cy, r, r, 0, f, t, true); g.setColour(c); g.strokePath(q, st); };
        arc(a0, a1, juce::Colours::white.withAlpha(.09f)); if (std::abs(av - am) > .002f) arc(juce::jmin(av, am), juce::jmax(av, am), L.acc); const float br = r - lw - 2.5f; const Colour top(ui.look == 2 ? 0xff3d3d3d : ui.look == 1 ? 0xff32333c : 0xff3b3d78), bot(ui.look == 2 ? 0xff151515 : ui.look == 1 ? 0xff121317 : 0xff17183a);
        g.setGradientFill({ top, 0, cy - br, bot, 0, cy + br, false }); g.fillEllipse(cx - br, cy - br, 2 * br, 2 * br); { juce::Path q; q.addCentredArc(cx, cy, br - .5f, br - .5f, 0, -1.2f, 1.2f, true); g.setColour(juce::Colours::white.withAlpha(.16f)); g.strokePath(q, juce::PathStrokeType(1)); }
        const juce::Point<float> c { cx, cy }; g.setColour(juce::Colours::white); g.drawLine({ c.getPointOnCircumference(br * .3f, av), c.getPointOnCircumference(br * .8f, av) }, sm ? 2.f : 2.4f);
        const auto f = kit::fMono(sm ? 10.5f : 12.f); const auto t = shown(); const float w = juce::jmax(sm ? 46.f : 56.f, juce::GlyphArrangement::getStringWidth(f, t) + (sm ? 8 : 14)); const RF pill(cx - w * .5f, sm ? 53.f : 78.f, w, sm ? 18.f : 22.f); well(g, pill, L, 6); if (hasKeyboardFocus(true)) { g.setColour(L.selbd); g.drawRoundedRectangle(pill.reduced(.5f), 6, 1); } g.setColour(L.val); g.setFont(f); g.drawText(t, pill, Just::centred, false);
    }
private:
    bool sm, bip;
};
/** Name and value side by side, for the selected node. */
class PawBox : public kit::ValueCtl
{
public:
    PawBox(kit::Ui& u, juce::RangedAudioParameter& p, const par::Def& d) : kit::ValueCtl(u, p, d.label, d.tip, { d.show, {} }) { setTitle(String("Node ") + d.name); }
    void paint(Graphics& g) override { const auto& L = ui.L(); const float al = isEnabled() ? 1.f : .35f; g.setColour(Colour(hue::sky).withAlpha(al)); g.setFont(kit::fSemi(14, 0)); g.drawText(name, 0, 0, getWidth() - 68, getHeight(), Just::centredLeft, false); const RF pill((float) getWidth() - 66, .5f, 66, 27); well(g, pill, L, 6); if (hasKeyboardFocus(true)) { g.setColour(L.selbd); g.drawRoundedRectangle(pill.reduced(.5f), 6, 1); } g.setColour(L.val.withMultipliedAlpha(al)); g.setFont(kit::fMono(13)); g.drawText(shown(), pill, Just::centred, false); }
};
/** A few words in a dark frame, one of them chosen. */
class Choice : public kit::Tipped
{
public:
    Choice(kit::Ui& u, juce::RangedAudioParameter& p, const String& title, const juce::StringArray& names, const String& tip, bool up) : ui(u), tall(up), at(p, [this](float v) { for (int i = 0; i < b.size(); ++i) b[i]->setToggleState(i == juce::roundToInt(v), juce::dontSendNotification); })
    {
        setTooltip(tip); setTitle(title); for (int i = 0; i < names.size(); ++i) { auto* k = b.add(new kit::Btn(u, names[i])); k->setTitle(title + " " + names[i]); k->setTooltip(tip); k->flat = true; k->h = up ? 15.f : 13.f; addAndMakeVisible(k); k->onClick = [this, i] { at.setValueAsCompleteGesture((float) i); }; } at.sendInitialUpdate();
    }
    void resized() override { auto r = getLocalBounds().reduced(tall ? 4 : 3); const int n = b.size(), s = ((tall ? r.getHeight() : r.getWidth()) - 2 * (n - 1)) / n; for (auto* k : b) { k->setBounds(tall ? r.removeFromTop(s) : r.removeFromLeft(s)); if (tall) r.removeFromTop(2); else r.removeFromLeft(2); } }
    void paint(Graphics& g) override { well(g, getLocalBounds().toFloat(), ui.L(), 10); }
private:
    kit::Ui& ui; bool tall; juce::OwnedArray<kit::Btn> b; juce::ParameterAttachment at;
};
/** The round node numbers. */
class NodeChip : public juce::Button
{
public:
    NodeChip(kit::Ui& u, int i) : juce::Button("Node " + String(i + 1)), ui(u), n(i) { setTitle("Node " + String(i + 1)); setMouseCursor(juce::MouseCursor::PointingHandCursor); } bool chosen = false, live = true;
    void paintButton(Graphics& g, bool hi, bool) override { const auto& L = ui.L(); const auto r = getLocalBounds().toFloat().reduced(1); const float al = live ? 1.f : .4f; g.setColour((chosen ? L.acc : juce::Colours::black.withAlpha(.28f)).withMultipliedAlpha(al)); g.fillEllipse(r); g.setColour((chosen || hi ? L.acc : Colour(0x59FFA600)).withMultipliedAlpha(al)); g.drawEllipse(r, 1.5f); g.setColour((chosen ? Colour(0xff1a1030) : L.tx).withMultipliedAlpha(al)); g.setFont(kit::fMono(12).boldened()); g.drawText(String(n + 1), getLocalBounds(), Just::centred, false); }
private:
    kit::Ui& ui; int n;
};

/** What the displays show: the engine's pictures, smoothed for the eye. */
struct Feed
{
    static constexpr int B = sp::kBands, HM = 46, HW = 440, HR = 240; using Row = std::array<float, B>; struct Peak { int b; float r; double f, q; }; struct Spark { float b, r, y, vy, vx, life, h; };
    explicit Feed(PawProcessor& q) : p(q) { in.fill(-120); out.fill(-120); key.fill(-120); cut.fill(0); heat.clear(heat.getBounds(), Colour(0xff030409)); }
    PawProcessor& p; Row in, out, key, cut; std::vector<Row> hist; std::vector<Spark> sparks; juce::Image heat { juce::Image::RGB, HW, HR, true, juce::SoftwareImageType() }; bool hasKey = false; float deEss = 0, makeup = 0, avg = 0, most = 0, lv[4] { -120, -120, -120, -120 }, pk[2] { -120, -120 }; bool clip[2] {}; long long at = 0; double lastNew = 0; int vis = 1, view = 0; juce::Random rnd { 87 };
    double rowSec() const { const double sr = p.rate.load(); const int h = p.getLatencySamples() / 4; return h > 0 ? std::ceil(sr / 30 / h) * h / sr : .04; }
    static double fOf(int b) { return 20 * std::pow(1000., b / (B - 1.)); }
    static Colour heatCol(float r, float l) { const Colour base((juce::uint8) (8 + l * 20), (juce::uint8) (10 + l * 40), (juce::uint8) (30 + l * 70)); if (r < .3f) return base; static const float at[] { 0, .15f, .45f, .75f, 1 }; const Colour c[] { base, Colour(0xff5a14aa), Colour(hue::hot), Colour(0xffFFA600), Colour(0xffFFF0C8) }; const float t = juce::jmin(1.f, r / 14); int i = 1; while (i < 4 && at[i] < t) ++i; return c[i - 1].interpolatedWith(c[i], juce::jlimit(0.f, 1.f, (t - at[i - 1]) / (at[i] - at[i - 1]))); }
    void take(const sp::Picture& d)
    {
        for (size_t b = 0; b < (size_t) B; ++b) { in[b] = juce::jmax(d.in[b], in[b] - 2.2f); out[b] = juce::jmax(d.out[b], out[b] - 2.2f); const float r = .25f * d.cut[b ? b - 1 : 0] + .5f * d.cut[b] + .25f * d.cut[juce::jmin((size_t) B - 1, b + 1)]; cut[b] = r > cut[b] ? r : cut[b] * .82f + r * .18f; if (d.hasKey) key[b] = juce::jmax(d.key[b], key[b] - 2.2f); }
        hasKey = d.hasKey; deEss = d.deEss; makeup = d.makeup; avg = juce::jmax(d.avg, avg * .85f); most = juce::jmax(d.most, most * .9f); hist.push_back(cut); if (hist.size() > (size_t) HM) hist.erase(hist.begin());
        heat.moveImageSection(0, 1, 0, 0, HW, HR - 1); { juce::Image::BitmapData w(heat, 0, 0, HW, 1, juce::Image::BitmapData::writeOnly); for (int x = 0; x < HW; ++x) { const auto b = (size_t) (x * B / HW); w.setPixelColour(x, 0, heatCol(d.cut[b], juce::jlimit(0.f, 1.f, (d.in[b] + 90) / 90))); } }
        if (vis && view == 0) { const size_t lim = vis == 2 ? 260 : 120; const float rate = vis == 2 ? .5f : .22f; for (int b = 2; b < B; b += 2) { const float r = cut[(size_t) b]; if (r > 2.5f && sparks.size() < lim && rnd.nextFloat() < rate * juce::jmin(1.f, r / 12)) sparks.push_back({ (float) b + rnd.nextFloat() * 2 - 1, r, 0, -(.4f + rnd.nextFloat() * 1.2f), (rnd.nextFloat() - .5f) * .6f, 1, rnd.nextFloat() }); } }
    }
    void tick(double dt)
    {
        const double now = juce::Time::getMillisecondCounterHiRes(); const auto to = p.ring.at.load(); if (to - at > sp::Ring::n - 2) at = to - (sp::Ring::n - 2); if (to < at) at = to; for (; at < to; ++at) { take(p.ring.pics[(size_t) (at % sp::Ring::n)]); lastNew = now; }
        const float k = (float) (dt * 60); if (now - lastNew > 400) { for (size_t b = 0; b < (size_t) B; ++b) { in[b] = juce::jmax(-120.f, in[b] - 1.2f * k); out[b] = juce::jmax(-120.f, out[b] - 1.2f * k); cut[b] *= std::pow(.92f, k); } avg *= std::pow(.92f, k); most *= std::pow(.92f, k); }
        for (auto it = sparks.begin(); it != sparks.end();) { it->y += it->vy * k; it->b += it->vx * .2f * k; it->life -= .018f * k; if (it->life <= 0) it = sparks.erase(it); else ++it; }
        for (int i = 0; i < 4; ++i) { const float v = juce::Decibels::gainToDecibels((i < 2 ? p.peakIn[i] : p.peakOut[i - 2]).exchange(0), -120.f); lv[i] = juce::jmax(v, lv[i] - (float) dt * 40); auto& m = pk[i / 2]; m = juce::jmax(m, v); if (v > 0) clip[i / 2] = true; }
    }
    std::vector<Peak> peaks(int most_) const
    {
        std::vector<std::pair<float, int>> l; auto c = [&](int b) { return cut[(size_t) b]; }; for (int b = 3; b < B - 3; ++b) if (c(b) > 1.2f && c(b) >= c(b - 1) && c(b) >= c(b + 1) && c(b) >= c(b - 2) && c(b) >= c(b + 2)) l.push_back({ c(b), b }); std::sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.first > b.first; }); std::vector<Peak> o;
        for (auto& [r, b] : l) { if ((int) o.size() >= most_) break; bool near = false; for (auto& u : o) near = near || std::abs(u.b - b) < 14; if (near) continue; int a = b, z = b; while (a > 0 && c(a) > r / 2) --a; while (z < B - 1 && c(z) > r / 2) ++z; o.push_back({ b, r, fOf(b), fOf(b) / juce::jmax(1., fOf(z) - fOf(a)) }); } return o;
    }
};

/** The big display with the nodes. */
class Display : public kit::Tipped
{
public:
    Display(kit::Ui& u, Feed& f) : ui(u), feed(f) { setTitle("Display"); setTooltip("Drag a node to move it, wheel changes its width, double click adds or removes a node, Alt click turns it off. The lilac S handle sets where de-essing starts."); }
    bool showIn = true, showOut = true, showPeaks = true; int sel = 3; std::function<void(int)> onSelect; std::function<void(int)> onRemove; std::function<void(float, float)> onAdd;
    void paint(Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override; void mouseMove(const juce::MouseEvent&) override; void mouseDoubleClick(const juce::MouseEvent&) override; void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    juce::Point<float> nodeAt(int i) const { const auto n = node(i); return { X(n.f), par::hasGain(n.type) ? YN((float) n.g) : yc() }; }
private:
    static constexpr float PL = 40, PR = 44, PT = 50; float hs() const { return feed.view == 0 ? 52.f : 0.f; } float PB() const { return (float) getHeight() - 28 - hs(); } float span() const { return (float) getWidth() - PL - PR; } float X(double f) const { return PL + (float) std::log10(f / 20) / 3 * span(); } float Xb(float b) const { return PL + b / (Feed::B - 1) * span(); } double Fx(float x) const { return juce::jlimit(20., 20000., 20 * std::pow(1000., (double) (x - PL) / span())); }
    float Ys(float d) const { return PT + (-juce::jlimit(-96.f, 0.f, d) / 96) * (PB() - PT); } float Yr(float r) const { return PT + juce::jmin(24.f, r) / 24 * (PB() - PT) * .55f; } float yc() const { return (PT + PB()) * .5f; } float YN(float g) const { return yc() - g / 12 * (PB() - PT) * .36f; } float GN(float y) const { return juce::jlimit(-12.f, 12.f, -(y - yc()) / ((PB() - PT) * .36f) * 12); }
    sp::Node node(int i) const { return feed.p.params().nodes[(size_t) i]; } juce::RangedAudioParameter& q(const String& id) const { return *feed.p.apvts.getParameter(id); } void put(const String& id, float v) { auto& a = q(id); a.setValueNotifyingHost(a.convertTo0to1(v)); } int hit(juce::Point<float>) const; bool dsHit(juce::Point<float>) const;
    template <class F> juce::Path line(const Feed::Row& r, F y) const { juce::Path s; for (int b = 0; b < Feed::B; ++b) { const float yy = y(r[(size_t) b]); if (b) s.lineTo(Xb((float) b), yy); else s.startNewSubPath(Xb(0), yy); } return s; }
    void glow(Graphics& g, const juce::Path& s, Colour c, float w, float size) const { if (feed.vis) for (const auto& [m, a] : { std::pair<float, float> { 1.f, .07f }, { .6f, .1f }, { .3f, .16f } }) { g.setColour(c.withMultipliedAlpha(a)); g.strokePath(s, juce::PathStrokeType(w + size * m, juce::PathStrokeType::curved)); } g.setColour(c); g.strokePath(s, juce::PathStrokeType(w, juce::PathStrokeType::curved)); }
    void spectrum(Graphics&, const sp::Params&); void waterfall(Graphics&); void heatView(Graphics&); kit::Ui& ui; Feed& feed; int drag = -1; bool dragDs = false; juce::Image aurora { juce::Image::ARGB, Feed::B, 64, true, juce::SoftwareImageType() };
};
/** In, cut and out meters with their dB scales. */
class Meters : public kit::Tipped
{
public:
    Meters(kit::Ui& u, Feed& f) : ui(u), feed(f) { setTitle("Meters"); setTooltip("In and out peak meters with dB scale (blue safe, purple near 0 dB, pink clip), and the GR meter in the middle: average cut (pink bar) and largest cut (yellow line). Under it: how much Auto gain adds back. Click to reset peaks."); }
    void mouseDown(const juce::MouseEvent&) override { feed.pk[0] = feed.pk[1] = -120; feed.clip[0] = feed.clip[1] = false; repaint(); } void paint(Graphics&) override;
private:
    kit::Ui& ui; Feed& feed;
};
/** The strongest cuts as a list. */
class CutList : public kit::Tipped
{
public:
    CutList(kit::Ui& u, Feed& f) : ui(u), feed(f) { setTitle("Top cuts"); setTooltip("Top cuts right now: note, frequency, how much is cut in dB, and the width of each cut (Q)."); } void paint(Graphics&) override;
private:
    kit::Ui& ui; Feed& feed;
};
