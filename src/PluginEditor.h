/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
/* SCHALL&RAUM's panel: an old studio reverb in grey-green hammertone enamel between two oak cheeks. Across the top an
 * engraved aluminium name plate, the amber display with the presets, the pilot lamp. Below it the chain, left to right,
 * the way the sound goes: PRE FILTER > ROOM (with SHIMMER and the HOLD switch under its jewel lamp) > POST FILTER >
 * HARMONICS (a neon bulb glowing with what it adds) > COMPRESSOR (a gain-reduction meter) > OUTPUT.
 * Drawn at 2000 x 830 and scaled to the window. */
#pragma once
#include "PluginProcessor.h"
#include "SectionZoom.h"

namespace sr_ui {

struct Fonts {
    juce::Typeface::Ptr regular, bold;
    static Fonts &get();
    static void release();
    juce::Font label(float h) const;
    juce::Font heavy(float h) const;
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
private:
    float startV = 0;
};

/* a chrome toggle switch (photo-real, traced): ON up; a click above / below the nut moves it */
class Toggle : public Control
{
public:
    Toggle(Panel &p, int pr, juce::uint32 v) : Control(p, pr), variant(v) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    juce::uint32 variant;
};

/* a panel button: a black cap; what it does is the panel's */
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

/* the dot-matrix display: two lines of 22 characters, amber */
class Display : public juce::Component
{
public:
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &e) override { if (onClick) onClick(e); }
    juce::String line1, line2;
    std::function<void(const juce::MouseEvent &)> onClick;
};

/* the gain-reduction meter: its needle (with a needle's inertia) and the glass over it; the face is the panel's */
class VuMeter : public juce::Component
{
public:
    void paint(juce::Graphics &) override;
    float pos = 1.0f, vel = 0.0f;           /* (1: at rest, no reduction) */
    void step(float grDb);
};

/* a light that is not a control: a jewel lamp, a neon bulb or an LED; level() says how bright */
class Light : public juce::Component
{
public:
    enum Kind { JEWEL, NEON, LED };
    Light(Kind k, juce::Colour c, juce::uint32 s) : kind(k), colour(c), seed(s) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &) override;
    std::function<float()> level;
    float shown = -1.0f;
    Kind kind;
    juce::Colour colour;
    juce::uint32 seed;
};

struct Box { juce::String name; juce::Rectangle<float> area, tab; };

class Panel : public juce::Component, private juce::Timer
{
public:
    explicit Panel(SrProcessor &p);
    ~Panel() override;
    void paint(juce::Graphics &) override;
    void touched(int index);
    void message(const juce::String &m);
    void refresh() { timerCallback(); }
    static std::function<juce::uint32()> clock;
    static juce::uint32 now() { return clock ? clock() : juce::Time::getMillisecondCounter(); }
    SrProcessor &proc;
    static constexpr int W = 2000, H = 830;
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
    Toggle *toggle(int param, P2 c, const juce::String &label, std::initializer_list<const char *> pos);
    HwButton *button(P2 c, float d, const juce::String &label);
    Light *light(Light::Kind k, P2 c, float r, juce::Colour col);
    void box(const juce::String &name, juce::Rectangle<float> a);
    void stepPreset(int d);
    void savePreset();
    void showPresetMenu();
    void updateDisplay();

    std::vector<std::unique_ptr<juce::Component>> owned;
    std::vector<Control *> controls;
    std::vector<Light *> lights;
    std::vector<Box> boxes;
    struct Print { juce::String text; juce::Rectangle<float> r; float h; bool bold; juce::Justification j; };
    std::vector<Print> prints;
    struct Scale { P2 c; float r; int count; bool numbers; };
    std::vector<Scale> scales;
    std::vector<std::pair<juce::String, juce::Rectangle<float>>> placed;
    Display display;
    VuMeter vu;
    juce::Rectangle<float> vuArea;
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
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0a0a0b)); }
    sr_ui::Panel &getPanel() { return panel; }
private:
    SrProcessor &proc;
    juce::SharedResourcePointer<sr_ui::UiResources> resources;
    sr_ui::Panel panel;
    szoom::Driver zoom{ *this, panel, (float)sr_ui::Panel::W, (float)sr_ui::Panel::H, juce::Colour(0xffffb347), juce::Colour(0xffeee8d6) };
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SrEditor)
};
