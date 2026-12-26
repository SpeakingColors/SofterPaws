// Every knob: id, range, how it reads, info bubble. Texts are the mockup's.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PawEngine.h"
namespace par
{
using juce::String;
inline String hz(float v) { if (v < 1000) return String(juce::roundToInt(v)) + " Hz"; auto s = String(v / 1000, v < 10000 ? 2 : 1); if (s.containsChar('.')) s = s.trimCharactersAtEnd("0").trimCharactersAtEnd("."); return s + " kHz"; }
inline String db(float v) { const auto s = String(v, 1); return (v >= .05f ? "+" : "") + (s == "-0.0" ? String("0.0") : s) + " dB"; }
inline String ms(float v) { return String(v, v < 10 ? 1 : 0).upToFirstOccurrenceOf(v < 10 ? "~" : ".", false, false) + " ms"; }
inline String pct(float v) { return String(juce::roundToInt(v)) + "%"; } inline String spct(float v) { return (v >= .5f ? "+" : "") + pct(v); }
struct Def { const char *id, *name, *label; float min, max, def; bool log, bipolar; String (*show)(float); const char* tip; };
inline const std::vector<Def>& all()
{
    static const std::vector<Def> d {
        { "depth", "Depth", "Depth", 0, 20, 5, false, false, [](float v) { return String(v, 1); }, "How hard resonances are pushed down. 3 to 8 sounds natural, above 10 is strong. Shift drag for fine steps, double click for default." },
        { "detail", "Detail", "Detail", 0, 100, 50, false, false, pct, "Sharpness and selectivity in one knob. Low: broad, smooth reduction of wide build-ups. High: narrow, precise cuts that only catch sharp peaks." },
        { "attack", "Attack", "Attack", .5f, 200, 5, true, false, ms, "How fast reduction starts. Slower attack lets transients through and only calms the ringing after them." },
        { "release", "Release", "Release", 5, 1000, 80, true, false, ms, "How fast reduction lets go. Slow release turns Softer Paws into a smooth tonal balancer." },
        { "steady", "Steady", "Steady", 0, 100, 75, false, false, pct, "How still the cuts hold. High: they settle on the ringing of the sound and stay there, so nothing wobbles with the notes. Best for synths, basses and mixes. Low: they follow every moment with Attack and Release. Better for vocals and one-off rings." },
        { "maxcut", "Max cut", "Max cut", 1, 30, 18, false, false, [](float v) { return "-" + String(v, 1) + " dB"; }, "Largest cut allowed on any frequency. Lets you push Depth harder without digging holes in the sound." },
        { "mix", "Mix", "Mix", 0, 100, 100, false, false, pct, "Blend of processed and untouched sound. Both paths stay time aligned, so there is no comb filtering." },
        { "inGain", "In", "In", -24, 24, 0, false, true, db, "Input gain before detection. In Hard mode more input means more reduction." },
        { "outTrim", "Out", "Out", -24, 24, 0, false, true, db, "Output trim after processing, to level match for fair A/B." },
        { "tiltDetail", "Detail tilt", "Detail", -100, 100, 0, false, true, spct, "Detail tilt. Plus: sharper detection in the highs and broader in the lows. Minus: the other way round." },
        { "tiltAttack", "Attack tilt", "Attack", -100, 100, 0, false, true, spct, "Attack tilt. Plus: faster attack in the highs, slower in the lows. Keeps low transients while catching fast high peaks." },
        { "tiltRelease", "Release tilt", "Release", -100, 100, 0, false, true, spct, "Release tilt. Plus: faster release in the highs, slower in the lows." },
        { "midAmt", "Mid amount", "Mid", 0, 100, 100, false, false, pct, "In Mid/Side mode: how much of the reduction is applied to the middle of the stereo image." },
        { "sideAmt", "Side amount", "Side", 0, 100, 100, false, false, pct, "In Mid/Side mode: how much of the reduction is applied to the sides." },
        { "dsAmt", "De-ess", "Amount", 0, 12, 0, false, false, [](float v) { return v < .05f ? String("Off") : "-" + String(v, 1) + " dB"; }, "De-ess amount: the most the esses (S, T, SH sounds) are turned down. It only acts when the band above Freq gets as loud as the body of the sound below it, so vowels stay untouched. 0 = off." },
        { "dsFreq", "De-ess freq", "Freq", 3000, 12000, 5500, true, false, hz, "De-ess frequency: where the ess band starts. Around 5 to 7 kHz for most voices, lower for deep voices. You can also drag the S handle on the display." },
        { "keyGain", "Key gain", "Gain", -24, 24, 0, false, true, db, "Key gain: makes the key louder or quieter for detection only. A louder key makes Softer Paws duck more. It never changes the key sound you hear." },
        { "keyLo", "Key low cut", "Low cut", 20, 2000, 20, true, false, [](float v) { return v <= 20.5f ? String("Off") : hz(v); }, "Key low cut: the key is ignored below this frequency (12 dB per octave). Use it so a kick key does not duck frequencies you want to keep." },
        { "keyHi", "Key high cut", "High cut", 100, 20000, 20000, true, false, [](float v) { return v >= 19500 ? String("Off") : hz(v); }, "Key high cut: the key is ignored above this frequency (12 dB per octave). Use it to let only the low part of a kick duck the bass." } };
    return d;
}
inline const Def& of(const String& id) { for (auto& d : all()) if (id == d.id) return d; jassertfalse; return all()[0]; }
inline const Def &nodeF() { static const Def d { "f", "Freq", "Freq", 20, 20000, 1000, true, false, hz, "Frequency of the selected node. Drag up or down, shift for fine." }; return d; }
inline const Def &nodeG() { static const Def d { "g", "Sens", "Sens", -12, 12, 0, false, true, db, "Sensitivity of the selected node. Up: work harder here. Down: leave this range alone." }; return d; }
inline const Def &nodeQ() { static const Def d { "q", "Q", "Q", .2f, 8, 1, true, false, [](float v) { return String(v, 2); }, "Width of the selected node. Higher is narrower. Mouse wheel on a node does the same." }; return d; }
inline juce::StringArray types() { return { "Bell", "Low shelf", "High shelf", "Low cut", "High cut", "Band pass", "Notch", "Tilt" }; }
inline bool hasGain(int type) { return type <= 2 || type == 7; }
inline const std::vector<sp::Node>& startNodes() { auto n = [](int t, double f) { return sp::Node { true, true, t, f, 0, 1 }; }; static const std::vector<sp::Node> v { n(3, 120), n(0, 400), n(0, 1500), n(0, 4000), n(0, 8000), n(2, 12000) }; return v; }
inline String nid(int node, const char* what) { return "n" + String(node + 1) + what; }
}
