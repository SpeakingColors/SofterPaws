#include "Processor.h"
#include "Editor.h"
using juce::String;

static juce::NormalisableRange<float> range(const par::Def& d)
{
    if (! d.log) return { d.min, d.max };
    return { d.min, d.max, [](float a, float b, float n) { return a * std::pow(b / a, n); }, [](float a, float b, float v) { return juce::jlimit(0.f, 1.f, std::log(v / a) / std::log(b / a)); }, [](float a, float b, float v) { return juce::jlimit(a, b, v); } };
}
static float typed(const String& t) { const auto s = t.trim().toLowerCase(); return s == "off" ? 0.f : s.getFloatValue() * (s.contains("k") ? 1000.f : 1.f); }
static const char* const kSwitches[] { "mode", "stereo", "key", "res", "delta", "autoGain", "bypass", "keyListen", "freeze" };
juce::AudioProcessorValueTreeState::ParameterLayout PawProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l; using C = juce::AudioParameterChoice; using B = juce::AudioParameterBool; auto id = [](const String& s) { return juce::ParameterID { s, 1 }; };
    auto add = [&](const String& i, const String& name, const par::Def& d, float def) { const auto show = d.show; const bool neg = i == "maxcut" || i == "dsAmt"; l.add(std::make_unique<juce::AudioParameterFloat>(id(i), name, range(d), def, juce::AudioParameterFloatAttributes().withStringFromValueFunction([show](float v, int) { return show(v); }).withValueFromStringFunction([neg](const String& t) { return neg ? std::abs(typed(t)) : typed(t); }))); };
    for (auto& d : par::all()) add(d.id, d.name, d, d.def);
    l.add(std::make_unique<C>(id("mode"), "Mode", juce::StringArray { "Soft", "Hard" }, 0)); l.add(std::make_unique<C>(id("stereo"), "Stereo", juce::StringArray { "Linked", "Unlinked", "Mid/Side" }, 0)); l.add(std::make_unique<C>(id("key"), "Key input", juce::StringArray { "Internal", "External" }, 0));
    l.add(std::make_unique<C>(id("res"), "Resolution", juce::StringArray { "Low lat", "Normal", "Hi res" }, 1, juce::AudioParameterChoiceAttributes().withAutomatable(false)));      // changes the delay, so not for automation
    l.add(std::make_unique<B>(id("delta"), "Delta", false)); l.add(std::make_unique<B>(id("autoGain"), "Auto gain", true)); l.add(std::make_unique<B>(id("bypass"), "Bypass", false)); l.add(std::make_unique<B>(id("keyListen"), "Listen to key", false)); l.add(std::make_unique<B>(id("freeze"), "Freeze", false));
    for (int i = 0; i < sp::kNodes; ++i)
    {
        const auto& s = par::startNodes(); const auto n = i < (int) s.size() ? s[(size_t) i] : sp::Node {}; const String t = "Node " + String(i + 1) + " ";
        l.add(std::make_unique<B>(id(par::nid(i, "used")), t + "in use", n.used)); l.add(std::make_unique<B>(id(par::nid(i, "on")), t + "on", true)); l.add(std::make_unique<C>(id(par::nid(i, "type")), t + "shape", par::types(), n.type)); add(par::nid(i, "f"), t + "freq", par::nodeF(), (float) n.f); add(par::nid(i, "g"), t + "sens", par::nodeG(), 0); add(par::nid(i, "q"), t + "Q", par::nodeQ(), 1);
    }
    return l;
}
const juce::StringArray& PawProcessor::keys()
{
    static const juce::StringArray k = [] { juce::StringArray s; for (auto& d : par::all()) s.add(d.id); s.addArray({ "mode", "stereo", "key", "res", "delta", "autoGain" }); for (int i = 0; i < sp::kNodes; ++i) for (auto* w : { "used", "on", "type", "f", "g", "q" }) s.add(par::nid(i, w)); return s; }(); return k;
}
static std::vector<kit::Presets::P> factory()
{
    using V = std::map<String, float>; struct N { int t; float f, g = 0, q = 1; };
    auto p = [](const char* name, V v, std::vector<N> nodes = {})
    {
        kit::Presets::P x; x.name = name; for (auto& d : par::all()) x.v[d.id] = d.def; x.v["mode"] = x.v["stereo"] = x.v["key"] = x.v["delta"] = 0; x.v["res"] = x.v["autoGain"] = 1; for (auto& [k, f] : v) x.v[k] = f;
        if (nodes.empty()) for (auto& s : par::startNodes()) nodes.push_back({ s.type, (float) s.f });
        for (int i = 0; i < sp::kNodes; ++i) { const bool u = i < (int) nodes.size(); const N n = u ? nodes[(size_t) i] : N { 0, 1000 }; x.v[par::nid(i, "used")] = u ? 1.f : 0.f; x.v[par::nid(i, "on")] = 1; x.v[par::nid(i, "type")] = (float) n.t; x.v[par::nid(i, "f")] = n.f; x.v[par::nid(i, "g")] = n.g; x.v[par::nid(i, "q")] = n.q; } return x;
    };
    return { p("Default", {}),
             p("Vocal Silk", { { "steady", 40 }, { "depth", 6 }, { "detail", 60 }, { "attack", 3 }, { "release", 60 }, { "tiltAttack", 30 }, { "dsAmt", 5 }, { "dsFreq", 5800 } }, { { 3, 140 }, { 0, 400, -2 }, { 0, 1200 }, { 0, 3000, 4, 1.2f }, { 0, 7500, 5, 1.5f }, { 2, 12000 } }),
             p("Harsh Lead Tamer", { { "steady", 100 }, { "depth", 8 }, { "detail", 70 }, { "attack", 2 }, { "release", 50 } }, { { 3, 300 }, { 0, 800, -3 }, { 0, 1500 }, { 0, 2800, 4, 1.3f }, { 0, 5500, 3 }, { 2, 9000, 3 } }),
             p("Supersaw Smooth", { { "steady", 100 }, { "depth", 6 }, { "detail", 45 }, { "attack", 8 }, { "release", 120 }, { "tiltDetail", 30 } }, { { 1, 150, -4 }, { 0, 500 }, { 0, 1600 }, { 0, 3500, 3 }, { 0, 7000, 2 }, { 2, 12000, 2 } }),
             p("Hat Shine Fix", { { "steady", 50 }, { "mode", 1 }, { "depth", 9 }, { "detail", 80 }, { "attack", 1 }, { "release", 40 } }, { { 3, 3500, 0, 1.5f }, { 0, 6300, 3, 1.5f }, { 0, 9500, 4, 1.5f }, { 0, 13000 }, { 0, 5000 }, { 2, 16000 } }),
             p("Mud Clean", { { "maxcut", 6 }, { "steady", 80 }, { "depth", 7 }, { "detail", 40 }, { "attack", 15 }, { "release", 200 } }, { { 1, 80, -6 }, { 0, 250, 5, 1.2f }, { 0, 450, 3 }, { 4, 1200 }, { 0, 5000 }, { 2, 12000 } }),
             p("Kick Ring Control", { { "maxcut", 8 }, { "steady", 60 }, { "mode", 1 }, { "depth", 8 }, { "detail", 75 }, { "attack", 12 }, { "release", 150 }, { "tiltAttack", -40 } }, { { 5, 140, 0, .8f }, { 0, 60, -3 }, { 0, 180, 3 }, { 0, 400 }, { 0, 4000 }, { 2, 12000 } }),
             p("Master Gentle", { { "steady", 90 }, { "depth", 3 }, { "detail", 35 }, { "attack", 20 }, { "release", 250 }, { "maxcut", 6 }, { "mix", 80 }, { "stereo", 2 }, { "sideAmt", 60 } }, { { 1, 100, -6 }, { 0, 400 }, { 0, 1500 }, { 0, 3500, 2 }, { 0, 8000 }, { 2, 14000 } }),
             p("Sidechain Space", { { "mode", 1 }, { "depth", 12 }, { "detail", 30 }, { "attack", 5 }, { "release", 120 }, { "key", 1 } }), p("Kick Ducks Bass", { { "mode", 1 }, { "depth", 14 }, { "detail", 20 }, { "attack", 2 }, { "release", 110 }, { "key", 1 }, { "keyLo", 40 }, { "keyHi", 220 }, { "maxcut", 20 } }),
             p("Vocal Makes Room", { { "depth", 8 }, { "detail", 40 }, { "attack", 6 }, { "release", 120 }, { "key", 1 }, { "keyLo", 200 }, { "keyHi", 6000 }, { "maxcut", 10 } }), p("De-ess Vocal", { { "steady", 40 }, { "depth", 3 }, { "detail", 60 }, { "dsAmt", 8 }, { "dsFreq", 5500 } }), p("Resonance Isolate", { { "depth", 10 }, { "detail", 85 }, { "delta", 1 } }) };
}
PawProcessor::PawProcessor() : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true).withInput("Key", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "SofterPaws", layout()), presets(apvts, "Softer Paws", keys(), factory())
{
    for (auto& d : par::all()) raw.push_back(apvts.getRawParameterValue(d.id)); for (auto* s : kSwitches) raw.push_back(apvts.getRawParameterValue(s)); for (int i = 0; i < sp::kNodes; ++i) for (auto* w : { "used", "on", "type", "f", "g", "q" }) raw.push_back(apvts.getRawParameterValue(par::nid(i, w)));
    apvts.addParameterListener("res", this); setLatencySamples(sp::Engine::sizeFor(1, 48000));
}
PawProcessor::~PawProcessor() { cancelPendingUpdate(); apvts.removeParameterListener("res", this); }
bool PawProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet(), m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo(); if ((o != s && o != m) || l.getMainInputChannelSet() != o) return false; if (l.inputBuses.size() < 2) return true; const auto k = l.getChannelSet(true, 1); return k.isDisabled() || k == m || k == s;
}
sp::Params PawProcessor::params() const
{
    size_t i = 0; auto v = [&] { return (double) raw[i++]->load(); }; auto n = [&] { return juce::roundToInt(v()); }; auto b = [&] { return v() > .5; }; sp::Params p;
    for (double* q : { &p.depth, &p.detail, &p.attack, &p.release, &p.steady, &p.maxcut, &p.mix, &p.inGain, &p.outTrim, &p.tiltDetail, &p.tiltAttack, &p.tiltRelease, &p.midAmt, &p.sideAmt, &p.dsAmt, &p.dsFreq, &p.keyGain, &p.keyLo, &p.keyHi }) *q = v();
    p.mode = n(); p.stereo = n(); p.key = n(); p.res = n(); p.delta = b(); p.autoGain = b(); p.bypass = b(); p.keyListen = b(); p.freeze = b(); for (auto& q : p.nodes) { q.used = b(); q.on = b(); q.type = n(); q.f = v(); q.g = v(); q.q = v(); } return p;
}
void PawProcessor::build(const sp::Params& p)
{
    auto e = std::make_unique<sp::Engine>(); e->ring = &ring; e->prepare(rate.load(), p); const int lat = e->latency(); { const juce::SpinLock::ScopedLockType l(lock); std::swap(engine, e); } resNow = p.res; setLatencySamples(lat);
}
void PawProcessor::handleAsyncUpdate() { const auto p = params(); if (engine && p.res != resNow) build(p); }
void PawProcessor::prepareToPlay(double sr, int block) { rate = sr > 0 ? sr : 48000; keyBuf.assign((size_t) juce::jmax(512, block), 0); spare = keyBuf; build(params()); }
void PawProcessor::run(juce::AudioBuffer<float>& b, bool byp)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); if (! n || ! getMainBusNumOutputChannels()) return; const juce::SpinLock::ScopedTryLockType l(lock); auto main = getBusBuffer(b, false, 0); if (! l.isLocked() || ! engine) { main.clear(); return; }
    auto p = params(); if (byp) p.bypass = true; engine->set(p); const auto* kb = getBusCount(true) > 1 ? getBus(true, 1) : nullptr; const int kc = kb && kb->isEnabled() ? kb->getNumberOfChannels() : 0; keyThere = kc > 0; const float gin = p.bypass ? 1.f : juce::Decibels::decibelsToGain((float) p.inGain); float pi[2] {}, po[2] {}, pk = 0;
    float* L = main.getWritePointer(0); float* R0 = main.getNumChannels() > 1 ? main.getWritePointer(1) : nullptr; const float* k0 = nullptr; const float* k1 = nullptr; if (kc) { auto kbuf = getBusBuffer(b, true, 1); k0 = kbuf.getReadPointer(0); k1 = kbuf.getReadPointer(kc > 1 ? 1 : 0); } const int step = (int) keyBuf.size();
    for (int i = 0; i < n; i += step)
    {
        const int m = juce::jmin(step, n - i); float* x = L + i; float* y = R0 ? R0 + i : spare.data(); if (! R0) std::copy(x, x + m, y); if (kc) for (int q = 0; q < m; ++q) { keyBuf[(size_t) q] = (k0[i + q] + k1[i + q]) * .5f; pk = juce::jmax(pk, std::abs(keyBuf[(size_t) q])); }
        for (int q = 0; q < m; ++q) { pi[0] = juce::jmax(pi[0], std::abs(x[q])); pi[1] = juce::jmax(pi[1], std::abs(y[q])); } engine->process(x, y, kc ? keyBuf.data() : nullptr, m); for (int q = 0; q < m; ++q) { po[0] = juce::jmax(po[0], std::abs(x[q])); po[1] = juce::jmax(po[1], std::abs(y[q])); }
    }
    for (int c = 0; c < 2; ++c) { if (pi[c] * gin > peakIn[c].load()) peakIn[c] = pi[c] * gin; if (po[c] > peakOut[c].load()) peakOut[c] = po[c]; } if (pk > keyPeak.load()) keyPeak = pk;
}
void PawProcessor::getStateInformation(juce::MemoryBlock& m) { if (auto x = apvts.copyState().createXml()) copyXmlToBinary(*x, m); }
void PawProcessor::setStateInformation(const void* d, int n) { if (auto x = getXmlFromBinary(d, n)) if (x->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*x)); }
juce::AudioProcessorEditor* PawProcessor::createEditor() { return new PawEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PawProcessor(); }
