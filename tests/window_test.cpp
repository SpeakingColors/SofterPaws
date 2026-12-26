// Opens the real window, plays a harsh lead through the plugin, saves pictures and checks buttons, nodes, presets, saving, delay, key input and bypass.
// window_test OUTDIR [scale]
#include "Processor.h"
#include "Editor.h"
#include "kit_tour.h"
#include <iostream>
static int fails = 0; static void check(bool ok, const String& s) { std::cout << (ok ? "ok:   " : "FAIL: ") << s << std::endl; if (! ok) ++fails; }
struct Run : juce::Timer
{
    PawProcessor p; std::unique_ptr<PawEditor> ed; juce::File out; float scale; int step = 0; size_t t = 0; std::vector<float> L, R, in, res; bool keyOn = false;
    Run(const juce::File& o, float s) : out(o), scale(s)
    {
        const double sr = 48000; const int seq[] { 57, 64, 69, 72, 76, 72, 69, 64 }; L.assign((size_t) (sr * 3.2), 0); R = L; for (int i = 0; i < 8; ++i) for (int v = 0; v < 7; ++v) { const double f = 440 * std::pow(2., (seq[i] - 69) / 12.) * std::pow(2., (v - 3) * 7 / 1200.); double ph = v * .37; for (int k = 0; k < (int) (sr * .36); ++k) { const float e = (float) juce::jmin(1., k / 200., (sr * .36 - k) / 800.) * .09f, x = (float) (2 * (ph - std::floor(ph)) - 1) * e; ph += f / sr; const auto a = (size_t) (i * .4 * sr) + (size_t) k; L[a] += x * (1 - v * .1f); R[a] += x * (.4f + v * .1f); } }
        for (auto* x : { &L, &R }) for (double fr : { 1200., 2800., 5200. }) { auto c = juce::IIRCoefficients::makePeakFilter(sr, fr, 8, 3.f); juce::IIRFilter q; q.setCoefficients(c); q.processSamples(x->data(), (int) x->size()); }
        p.setRateAndBufferSizeDetails(sr, 256); p.prepareToPlay(sr, 256); check(p.getLatencySamples() == 2048, "delay reported to the host: " + String(p.getLatencySamples()) + " samples"); ed.reset(dynamic_cast<PawEditor*>(p.createEditor())); startTimer(40);
    }
    void play(double secs)
    {
        juce::AudioBuffer<float> b(p.getTotalNumInputChannels(), 256); juce::MidiBuffer m; for (int k = 0; k < (int) std::ceil(secs * 48000 / 256); ++k) { b.clear(); for (int i = 0; i < 256; ++i, ++t) { b.setSample(0, i, L[t % L.size()]); b.setSample(1, i, R[t % R.size()]); if (keyOn && b.getNumChannels() > 2) for (int c = 2; c < b.getNumChannels(); ++c) b.setSample(c, i, .5f * (float) std::sin(2 * juce::MathConstants<double>::pi * 1000 * (double) t / 48000)); in.push_back(b.getSample(0, i)); } p.processBlock(b, m); for (int i = 0; i < 256; ++i) res.push_back(b.getSample(0, i)); }
    }
    float get(const String& id) { return p.apvts.getRawParameterValue(id)->load(); } void set(const String& id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
    void shot(const String& n) { auto im = ed->createComponentSnapshot(ed->getLocalBounds(), true, scale); juce::PNGImageFormat f; auto file = out.getChildFile(n + ".png"); file.deleteFile(); juce::FileOutputStream s(file); f.writeImageToStream(im, s); }
    juce::Component* find(juce::Component* c, const String& n) { if (c->getTitle() == n && c->isVisible()) return c; for (auto* k : c->getChildren()) if (auto* r = find(k, n)) return r; return nullptr; } void click(const char* n) { auto* b = dynamic_cast<juce::Button*>(find(ed.get(), n)); check(b && b->onClick, String("button ") + n); if (b && b->onClick) { auto f = b->onClick; f(); } }
    double rms(const std::vector<float>& x) { const size_t n = L.size(), lat = &x == &in ? (size_t) p.getLatencySamples() : 0; double s = 0; for (size_t i = x.size() - n - lat; i < x.size() - lat; ++i) s += (double) x[i] * x[i]; return 10 * std::log10(s / (double) n + 1e-20); } float wrong() { const size_t lat = (size_t) p.getLatencySamples(); float e = 0; for (size_t i = res.size() - 20000; i < res.size(); ++i) e = juce::jmax(e, std::abs(res[i] - in[i - lat])); return e; }
    juce::MouseEvent ev(juce::Component& c, juce::Point<float> at, juce::Point<float> from, int clicks = 1) { return { juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, &c, &c, juce::Time(), from, juce::Time(), clicks, at != from }; }
    void timerCallback() override
    {
        auto& body = ed->window(); const int s = step++; if (s == 1) shot("empty"); if (s == 2) { p.presets.load(2); check(p.presets.current() == "Harsh Lead Tamer", "preset loads"); } if (s >= 2 && s < 24) play(.13); body.refresh();
        if (s == 23) { shot("spectrum"); kit::writeTour(*ed, body, out.getChildFile("tour")); click("Waterfall"); } if (s == 24) { play(.05); shot("waterfall"); click("Heat"); } if (s == 25) { shot("heat"); click("Spectrum"); }
        if (s == 26) { set("stereo", 2); set("dsAmt", 6); } if (s == 28) { play(.3); body.refresh(); shot("midside"); set("key", 1); } if (s == 30) shot("midside-key"); if (s == 31) { set("stereo", 0); keyOn = true; } if (s == 33) { play(.5); body.refresh(); shot("key"); click("Advanced"); } if (s == 34) { body.refresh(); shot("closed"); click("Advanced"); p.presets.load(0); keyOn = false; }
        if (s == 36)
        {
            auto& d = *body.display(); check(body.nodes() == 6, "six nodes to start with"); click("Add node"); check(body.nodes() == 7, "a node is added"); const auto from = d.nodeAt(6); const juce::Point<float> to = from.translated(120, -40); d.mouseDown(ev(d, from, from)); d.mouseDrag(ev(d, to, from)); d.mouseUp(ev(d, to, from)); check(get("n7f") > 1500 && get("n7g") > 1, "dragged to " + String(get("n7f"), 0) + " Hz, " + String(get("n7g"), 1) + " dB");
            const float f2 = get("n2f"); d.mouseDoubleClick(ev(d, d.nodeAt(0), d.nodeAt(0), 2)); check(body.nodes() == 6 && get("n1f") == f2, "double click removes the first node, the others move up");
        }
        if (s == 38) { shot("nodes"); body.ui.look = 0; body.onSettings(); } if (s == 40) { shot("look-navy"); body.ui.look = 2; body.onSettings(); } if (s == 42) { shot("look-charcoal"); body.ui.look = 1; body.onSettings(); click("Guide"); } if (s == 44) { shot("guide"); click("Close"); } if (s == 45) click("About & Support"); if (s == 47) { shot("about"); click("Close"); } if (s == 48) click("Settings"); if (s == 50) { shot("settings"); click("Close"); } if (s == 51) click("Preset list"); if (s == 53) { shot("list"); if (auto* m = dynamic_cast<kit::Menu*>(body.getChildComponent(body.getNumChildComponents() - 2))) m->close(); }
        if (s == 55)
        {
            p.presets.load(0); play(5); const double same = rms(res) - rms(in); check(std::abs(same) < 1, "Auto gain keeps the level: " + String(same, 2) + " dB"); click("Bypass"); set("inGain", 6); play(1.5); check(wrong() < 1e-6f, "Bypass is the untouched sound, only later"); click("Bypass"); set("inGain", 0); set("autoGain", 0); set("mix", 0); play(1.5); check(wrong() < 1e-6f, "Mix 0 is the untouched sound"); set("mix", 100); set("depth", 0); play(4); check(wrong() < 1e-4f, "Depth 0 leaves the sound alone"); p.presets.load(0);
            for (int k : { 0, 2, 1 }) { set("res", (float) k); p.applyResolution(); check(p.getLatencySamples() == (k == 0 ? 512 : k == 2 ? 4096 : 2048), "Resolution " + String(k) + " reports " + String(p.getLatencySamples()) + " samples"); play(.5); }
            p.presets.load(9); play(4); const double quiet = rms(res) - rms(in); set("keyLo", 20); set("keyHi", 20000); keyOn = true; play(4); const double duck = rms(res) - rms(in); check(std::abs(quiet) < .1 && duck < quiet - .5, "External key: silent key changes " + String(quiet, 2) + " dB, a loud one " + String(duck, 2) + " dB"); set("keyListen", 1); play(4); check(std::abs(rms(res) + 9) < .5, "Listen to key plays the key"); set("keyListen", 0); keyOn = false;
            auto lay = p.getBusesLayout(); lay.inputBuses.getReference(1) = juce::AudioChannelSet::disabled(); check(p.setBusesLayout(lay), "runs without a key input"); p.prepareToPlay(48000, 256); play(.5); for (auto& b : lay.inputBuses) b = juce::AudioChannelSet::mono(); lay.outputBuses.getReference(0) = juce::AudioChannelSet::mono(); check(p.setBusesLayout(lay), "runs in mono"); p.prepareToPlay(44100, 64); { juce::AudioBuffer<float> b(p.getTotalNumInputChannels(), 64); juce::MidiBuffer m; bool ok = true; for (int k = 0; k < 400; ++k) { for (int i = 0; i < 64; ++i) b.setSample(0, i, L[(size_t) (k * 64 + i)]); p.processBlock(b, m); ok = ok && std::isfinite(b.getMagnitude(0, 0, 64)); } check(ok && b.getMagnitude(0, 0, 64) > 0, "mono sound comes out"); }
            for (auto& b : lay.inputBuses) b = juce::AudioChannelSet::stereo(); lay.outputBuses.getReference(0) = juce::AudioChannelSet::stereo(); p.setBusesLayout(lay); p.prepareToPlay(48000, 256);
        }
        if (s == 57)
        {
            for (int i = 0; i < (int) p.presets.all().size(); ++i) { p.presets.load(i); play(.2); check(p.presets.index() == i && ! p.presets.modified(), "preset " + p.presets.current()); } p.presets.load(0); set("depth", 7.3f); set("n3f", 2222); check(p.presets.modified(), "a change shows as changed"); check(p.presets.save("Test one") && ! p.presets.modified(), "own preset saved"); juce::MemoryBlock m; p.getStateInformation(m); PawProcessor two; two.setStateInformation(m.getData(), (int) m.getSize()); bool same = true; for (auto& k : PawProcessor::keys()) same = same && std::abs(two.apvts.getParameter(k)->getValue() - p.apvts.getParameter(k)->getValue()) < 1e-6f; check(same && two.presets.current() == "Test one", "a saved project comes back the same"); two.setStateInformation("rubbish", 7);
            check(! p.presets.importText("nonsense") && p.presets.importText(p.presets.text("x")), "import takes good text and refuses bad"); for (auto& f : p.presets.dir().findChildFiles(juce::File::findFiles, false, "*.json")) f.deleteFile(); p.presets.rescan(); p.presets.load(0); const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) ed->createComponentSnapshot(ed->getLocalBounds(), true, 1); std::cout << "info: one full picture takes " << (juce::Time::getMillisecondCounterHiRes() - t0) / 20 << " ms" << std::endl;
            stopTimer(); ed.reset(); std::cout << (fails ? "FAILED" : "all passed") << std::endl; juce::MessageManager::getInstance()->stopDispatchLoop();
        }
    }
};
int main(int argc, char** argv) { juce::ScopedJuceInitialiser_GUI g; const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "shots"); out.createDirectory(); { Run r(out, argc > 2 ? (float) std::atof(argv[2]) : 1.f); juce::MessageManager::getInstance()->runDispatchLoop(); } return fails != 0; }
