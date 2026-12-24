/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
/* SCHALL&RAUM's panel: a big stereo pedal on the pedalboard, seen from above - a die-cast box in matte black powder coat,
 * printed in the swtdr34mz colours (cyan on black, Space Grotesk and JetBrains Mono, the logo's cloud). Across the top
 * the name, the cyan display with the presets. Below it the chain, left to right, the way the sound goes:
 * PRE FILTER > ROOM (with SHIMMER) > POST FILTER > HARMONICS (a big LED glowing with what it adds) > COMPRESSOR (an LED
 * ladder for the gain reduction) > OUTPUT. At the bottom two chrome footswitches with their LEDs: ON (bypass, the tail
 * rings out) and HOLD.
 * Drawn at 1800 x 1040 and scaled to the window. */
#pragma once
#include "TipsText.h"
#include "ManualText.h"
#include "PluginProcessor.h"
#include "SectionZoom.h"
#include "SwtdPicture.h"

namespace sr_ui {

struct Fonts {
    juce::Typeface::Ptr regular, bold, mono;
    static Fonts &get();
    static void release();
    juce::Font label(float h) const;
    juce::Font heavy(float h) const;
    juce::Font code(float h) const;
};

struct UiResources {
    UiResources() = default;
    ~UiResources();
};

class Panel;
using P2 = juce::Point<float>;

/* a control bound to a parameter; a right click opens the host's menu for it (MIDI learn, automation ...) */
class Control : public juce::Component
{
public:
    Control(Panel &p, int pr);
    float value() const;
    float hi() const;
    void setValue(float v);
    void begin();
    void end();
    bool changed();
    const int param;
protected:
    bool hostMenu(const juce::MouseEvent &e);
    bool menuClick = false;
    Panel &panel;
    float drawn = -100.0f;
};

class Knob : public Control
{
public:
    enum Kind { MAIN, BIG, SMALL };
    Knob(Panel &p, int pr, Kind k, juce::uint32 v);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    float diameter() const;
    Kind kind;
    juce::uint32 variant;
    float wear = 0.3f;
private:
    float startV = 0;
};

/* a chrome footswitch: a press flips its parameter (ON: the bypass, the other way round; HOLD) */
class FootSwitch : public Control
{
public:
    FootSwitch(Panel &p, int pr, bool inv) : Control(p, pr), inverted(inv) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    bool lit() const { return (value() > 0.5f) != inverted; }
    const bool inverted;
private:
    bool down = false;
};

/* a panel button: a small black cap; what it does is the panel's */
class HwButton : public juce::Component
{
public:
    HwButton(Panel &p, float d, juce::uint32 v) : panel(p), capD(d), variant(v) {}
    std::function<void(const juce::MouseEvent &)> onPress;
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
private:
    Panel &panel;
    float capD;
    juce::uint32 variant;
    bool down = false;
};

/* the dot-matrix display: two lines of 22 characters, cyan */
class Display : public juce::Component
{
public:
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &e) override { if (onClick) onClick(e); }
    juce::String line1, line2;
    std::function<void(const juce::MouseEvent &)> onClick;
};

/* the gain-reduction ladder: ten LEDs, 1 .. 20 dB */
class GrLadder : public juce::Component
{
public:
    GrLadder() { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &) override;
    float gr = 0.0f;                         /* (dB, shown with a little fall-back) */
    static constexpr int N = 10;
    static const float STEPS[N];
};

/* a light that is not a control: an LED; level() says how bright (above 1: red, a clip) */
class Light : public juce::Component
{
public:
    Light(juce::Colour c, float r) : colour(c), radius(r) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &) override;
    std::function<float()> level;
    float shown = -1.0f;
    juce::Colour colour;
    float radius;
};

struct Box { juce::String name; juce::Rectangle<float> area, tab; };

class Panel : public juce::Component, private juce::Timer
{
public:
    explicit Panel(SrProcessor &p);
    ~Panel() override;
    void paint(juce::Graphics &) override;
    void touched(int index);
    swtd::ParamWatch watch;  /* (controller and automation moves show in the display too) */
    void message(const juce::String &m);
    void refresh() { timerCallback(); }
    static std::function<juce::uint32()> clock;
    static juce::uint32 now() { return clock ? clock() : juce::Time::getMillisecondCounter(); }
    SrProcessor &proc;
    static constexpr int W = 1800, H = 1040;
    std::vector<szoom::Section> zoomSections() const;
    /* the parts' places (for the checks: nothing overlaps) */
    std::vector<std::pair<juce::String, juce::Rectangle<float>>> parts() const;

private:
    struct Word { juce::String text; juce::Rectangle<float> r; };
    static std::vector<Word> endWords();
    void timerCallback() override;
    void build();
    void paintBackground(juce::Graphics &g);
    Knob *knob(int param, Knob::Kind k, P2 c, const juce::String &label);
    FootSwitch *footSwitch(int param, P2 c, bool inverted, const juce::String &label, const juce::String &sub);
    HwButton *button(P2 c, float d, const juce::String &label);
    Light *light(P2 c, float r, juce::Colour col);
    void box(const juce::String &name, juce::Rectangle<float> a);
    void stepPreset(int d);
    void savePreset();
    void showPresetMenu();
    void updateDisplay();

    std::vector<std::unique_ptr<juce::Component>> owned;
    std::vector<Control *> controls;
    std::vector<Light *> lights;
    std::vector<Box> boxes;
    struct Print { juce::String text; juce::Rectangle<float> r; float h; int font; juce::Justification j; juce::Colour c; };
    std::vector<Print> prints;
    struct Scale { P2 c; float r; int count; bool numbers; };
    std::vector<Scale> scales;
    std::vector<std::pair<juce::String, juce::Rectangle<float>>> placed;
    Display display;
    GrLadder ladder;
    int lastTouched = -1;
    juce::uint32 touchedAt = 0, messageAt = 0;
    juce::String msg;
};

} // namespace sr_ui

class SrEditor : public juce::AudioProcessorEditor
{
public:
    explicit SrEditor(SrProcessor &);
    ~SrEditor() override;
    void resized() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff050606)); }
    sr_ui::Panel &getPanel() { return panel; }
private:
    SrProcessor &proc;
    juce::SharedResourcePointer<sr_ui::UiResources> resources;
    sr_ui::Panel panel;
    szoom::Driver zoom{ *this, panel, (float)sr_ui::Panel::W, (float)sr_ui::Panel::H, juce::Colour(0xff00f6ff), juce::Colour(0xffd9fbfc) };
    bool ready = false;
    /* tooltips (the control under the mouse: its name and the manual's line) and the ? button (SwtdHelp.h) */
    swtd::Tips tips { this, "schall-raum", kTips };
    swtd::ValueEntry values { this, tips };     /* Cmd/Ctrl-click a control: type its value */
    swtd::HelpButton help { "schall-raum" };
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SrEditor)
};
