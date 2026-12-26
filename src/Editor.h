#pragma once
#include "Views.h"
class PawBody : public kit::Shell, private juce::Timer
{
public:
    explicit PawBody(PawProcessor&); ~PawBody() override { stopTimer(); } void paint(Graphics&) override; bool keyPressed(const juce::KeyPress&) override; void refresh() { timerCallback(); } void select(int); void addNode(float f, float g); void removeNode(int); int nodes() const; void setView(int); void setSide(bool open); Display* display() { return disp; } Feed feed;
private:
    void timerCallback() override; void layoutAll(); void flip(const char* id); void put(const String& id, float v); float get(const String& id) const { return p.apvts.getRawParameterValue(id)->load(); } juce::RangedAudioParameter& q(const String& id) { return *p.apvts.getParameter(id); } template <class T> T* own(T* c) { parts.add(c); addAndMakeVisible(c); return c; } kit::Btn* btn(const String& t, const String& title, const String& tip, std::function<void()>, juce::uint32 col = 0); kit::Btn* tab(const String& t, const String& tip, std::function<void()>);
    PawProcessor& p; juce::OwnedArray<juce::Component> parts, nodeParts; std::map<String, PawKnob*> kn; Display* disp; Meters* meters; CutList* cuts; Choice *mode, *stereo, *key, *res; kit::Btn *views[3], *tIn, *tOut, *tPk, *tFrz, *autoB, *deltaB, *bypB, *listenB, *sideB, *addB, *delB; NodeChip* chips[sp::kNodes]; PawBox *nf = nullptr, *ng = nullptr, *nq = nullptr; kit::Drop* shape = nullptr; kit::Toggle* nodeOn = nullptr;
    int sel = 3, lastKey = -1, lastStereo = -1, tick = 0; String sig, sKey, sDs, sLat; bool open = true; double last = 0; RI dispR, nodeR, knobR; std::vector<RI> cards; struct Head { RI r; String t; int note; }; std::vector<Head> heads; std::vector<RI> bars; int stereoTop = 0;
};
struct PawBodyHolder { explicit PawBodyHolder(PawProcessor& p) : body(p) {} PawBody body; };
class PawEditor : private PawBodyHolder, public kit::ShellEditor { public: explicit PawEditor(PawProcessor& p) : PawBodyHolder(p), kit::ShellEditor(p, body) {} PawBody& window() { return body; } };
