/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
#include "PluginEditor.h"
#include "BinaryData.h"
#include "Art.h"
#include "Metal.h"
#include <cmath>

using namespace sr_ui;
using juce::Colour;

#ifndef JucePlugin_VersionString
#define JucePlugin_VersionString "0.0.0"
#endif

namespace {
constexpr float PI = 3.14159265f;
const Colour INK(0xffece7d4), AMBER(0xffffa43a), RED(0xffff3a22), GREEN(0xff7dff6a);
const Colour FACE(0xff4b5a53);               /* grey-green hammertone, as the old studio racks */
constexpr float ART = 2.0f;                  /* the materials' pixels per unit */
constexpr float CHEEK = 70.0f, FX0 = CHEEK, FX1 = (float)Panel::W - CHEEK;
/* the chain's boxes and their columns, the three rows */
constexpr float BOX_Y = 196.0f, BOX_B = 772.0f, RA = 316.0f, RB = 496.0f, RC = 672.0f, FLOW_Y = 484.0f;
constexpr float PRE_X0 = 100, PRE_X1 = 310, ROOM_X0 = 336, ROOM_X1 = 886, POST_X0 = 912, POST_X1 = 1122;
constexpr float HARM_X0 = 1148, HARM_X1 = 1438, COMP_X0 = 1464, COMP_X1 = 1704, OUT_X0 = 1730, OUT_X1 = 1900;
inline float mid(float a, float b) { return (a + b) * 0.5f; }

/* a 5 x 7 dot-matrix character set (the display) */
struct Glyph { char c; juce::uint8 rows[7]; };
const Glyph GLYPHS[] = {
    { '0', { 14, 17, 19, 21, 25, 17, 14 } }, { '1', { 4, 12, 4, 4, 4, 4, 14 } }, { '2', { 14, 17, 1, 2, 4, 8, 31 } },
    { '3', { 31, 2, 4, 2, 1, 17, 14 } }, { '4', { 2, 6, 10, 18, 31, 2, 2 } }, { '5', { 31, 16, 30, 1, 1, 17, 14 } },
    { '6', { 6, 8, 16, 30, 17, 17, 14 } }, { '7', { 31, 1, 2, 4, 8, 8, 8 } }, { '8', { 14, 17, 17, 14, 17, 17, 14 } },
    { '9', { 14, 17, 17, 15, 1, 2, 12 } }, { 'A', { 14, 17, 17, 31, 17, 17, 17 } }, { 'B', { 30, 17, 17, 30, 17, 17, 30 } },
    { 'C', { 14, 17, 16, 16, 16, 17, 14 } }, { 'D', { 28, 18, 17, 17, 17, 18, 28 } }, { 'E', { 31, 16, 16, 30, 16, 16, 31 } },
    { 'F', { 31, 16, 16, 30, 16, 16, 16 } }, { 'G', { 14, 17, 16, 23, 17, 17, 15 } }, { 'H', { 17, 17, 17, 31, 17, 17, 17 } },
    { 'I', { 14, 4, 4, 4, 4, 4, 14 } }, { 'J', { 7, 2, 2, 2, 2, 18, 12 } }, { 'K', { 17, 18, 20, 24, 20, 18, 17 } },
    { 'L', { 16, 16, 16, 16, 16, 16, 31 } }, { 'M', { 17, 27, 21, 21, 17, 17, 17 } }, { 'N', { 17, 17, 25, 21, 19, 17, 17 } },
    { 'O', { 14, 17, 17, 17, 17, 17, 14 } }, { 'P', { 30, 17, 17, 30, 16, 16, 16 } }, { 'Q', { 14, 17, 17, 17, 21, 18, 13 } },
    { 'R', { 30, 17, 17, 30, 20, 18, 17 } }, { 'S', { 15, 16, 16, 14, 1, 1, 30 } }, { 'T', { 31, 4, 4, 4, 4, 4, 4 } },
    { 'U', { 17, 17, 17, 17, 17, 17, 14 } }, { 'V', { 17, 17, 17, 17, 17, 10, 4 } }, { 'W', { 17, 17, 17, 21, 21, 21, 10 } },
    { 'X', { 17, 17, 10, 4, 10, 17, 17 } }, { 'Y', { 17, 17, 17, 10, 4, 4, 4 } }, { 'Z', { 31, 1, 2, 4, 8, 16, 31 } },
    { '-', { 0, 0, 0, 31, 0, 0, 0 } }, { '.', { 0, 0, 0, 0, 0, 12, 12 } }, { ':', { 0, 12, 12, 0, 12, 12, 0 } },
    { '/', { 0, 1, 2, 4, 8, 16, 0 } }, { '%', { 24, 25, 2, 4, 8, 19, 3 } }, { '+', { 0, 4, 4, 31, 4, 4, 0 } },
    { '#', { 10, 10, 31, 10, 31, 10, 10 } }, { '>', { 8, 4, 2, 1, 2, 4, 8 } }, { '<', { 2, 4, 8, 16, 8, 4, 2 } },
    { '!', { 4, 4, 4, 4, 4, 0, 4 } }, { '?', { 14, 17, 1, 2, 4, 0, 4 } }, { '\'', { 12, 4, 8, 0, 0, 0, 0 } },
    { '(', { 2, 4, 8, 8, 8, 4, 2 } }, { ')', { 8, 4, 2, 2, 2, 4, 8 } }, { '*', { 0, 4, 21, 14, 21, 4, 0 } },
    { '=', { 0, 0, 31, 0, 31, 0, 0 } }, { '_', { 0, 0, 0, 0, 0, 0, 31 } }, { '&', { 12, 18, 20, 8, 21, 18, 13 } },
};
const juce::uint8 *glyph(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    for (auto &g : GLYPHS) if (g.c == c) return g.rows;
    return nullptr;
}
float grPos(float gr) { return std::pow(10.0f, -juce::jmax(0.0f, gr) / 20.0f); }
} // namespace

/* ------------------------------------------------------------------------------------ fonts --- */
static Fonts *fonts = nullptr;
Fonts &Fonts::get()
{
    if (fonts == nullptr) {
        fonts = new Fonts();
        fonts->regular = juce::Typeface::createSystemTypefaceFor(BinaryData::DejaVuSansCondensed_ttf, BinaryData::DejaVuSansCondensed_ttfSize);
        fonts->bold = juce::Typeface::createSystemTypefaceFor(BinaryData::DejaVuSansCondensedBold_ttf, BinaryData::DejaVuSansCondensedBold_ttfSize);
    }
    return *fonts;
}
void Fonts::release() { delete fonts; fonts = nullptr; }
void releaseBackground();
UiResources::~UiResources() { Fonts::release(); sr_art::releaseCaches(); sr_metal::release(); releaseBackground(); }
juce::Font Fonts::label(float h) const { return juce::Font(juce::FontOptions(regular).withHeight(h)); }
juce::Font Fonts::heavy(float h) const { return juce::Font(juce::FontOptions(bold).withHeight(h)); }

/* ---------------------------------------------------------------------------------- control --- */
Control::Control(Panel &p, int pr) : param(pr), panel(p) {}
float Control::value() const { return panel.proc.value(param); }
float Control::hi() const { return sr_param_max(param); }
void Control::setValue(float v)
{
    panel.proc.setValue(param, juce::jlimit(0.0f, hi(), v));
    panel.touched(param);
}
bool Control::hostMenu(const juce::MouseEvent &e)
{
    menuClick = e.mods.isPopupMenu();
    if (!menuClick) return false;
    if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
        if (auto *host = ed->getHostContext())
            if (auto menu = host->getContextMenuForParameter(panel.proc.param(param)))
                menu->showNativeMenu(ed->getMouseXYRelative());
    return true;
}
void Control::begin() { panel.proc.param(param)->beginChangeGesture(); panel.touched(param); }
void Control::end() { panel.proc.param(param)->endChangeGesture(); }
bool Control::changed()
{
    float v = value();
    if (v == drawn) return false;
    drawn = v;
    return true;
}

/* ------------------------------------------------------------------------------------- knob --- */
Knob::Knob(Panel &p, int pr, Kind k, juce::uint32 v) : Control(p, pr), kind(k), variant(v) {}
float Knob::diameter() const { return kind == MAIN ? 62.0f : kind == BIG ? 82.0f : 44.0f; }

void Knob::paint(juce::Graphics &g)
{
    float d = diameter();
    auto c = getBounds().toFloat().getCentre();
    auto imgs = sr_art::knob(d, c, variant, ART);
    float size = imgs.size;
    juce::Rectangle<float> r(((float)getWidth() - size) * 0.5f, ((float)getHeight() - size) * 0.5f, size, size);
    float cxx = r.getCentreX(), cyy = r.getCentreY(), R = d * 0.5f;
    g.setOpacity(1.0f); g.drawImage(imgs.body, r, juce::RectanglePlacement::stretchToFit);
    float norm = value() / std::max(0.001f, hi());
    float a = -0.75f * PI + 1.5f * PI * norm;
    float s = std::sin(a), co = -std::cos(a);
    float wear = (float)((variant >> 7) & 255) / 255.0f;
    float w = d * 0.075f;
    g.setColour(Colour(0x60000000));
    g.drawLine(cxx + s * R * 0.16f, cyy + co * R * 0.16f + 0.5f, cxx + s * R * 0.8f, cyy + co * R * 0.8f + 0.5f, w + 0.8f);
    Colour paintC = Colour(0xfff6f5f0).interpolatedWith(Colour(0xffe4ddcc), wear * 0.7f);
    juce::Path ptr;
    ptr.startNewSubPath(cxx + s * R * 0.16f, cyy + co * R * 0.16f);
    ptr.lineTo(cxx + s * R * 0.71f, cyy + co * R * 0.71f);
    g.setColour(paintC.withAlpha(0.94f));
    g.strokePath(ptr, juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(paintC.withMultipliedBrightness(0.62f).withAlpha(0.85f - 0.4f * wear));
    g.drawLine(cxx + s * R * 0.71f, cyy + co * R * 0.71f, cxx + s * R * 0.8f, cyy + co * R * 0.8f, w * 0.9f);
    if (wear > 0.6f) {                     /* (the paint worn off the pointer of an old one, near the middle) */
        g.setColour(Colour(0xff161616));
        float t = 0.4f + 0.25f * wear;
        g.fillEllipse(cxx + s * R * t - w * 0.3f, cyy + co * R * t - w * 0.3f, w * 0.6f, w * 0.6f);
    }
    g.setOpacity(1.0f); g.drawImage(imgs.gloss, r, juce::RectanglePlacement::stretchToFit);
}

void Knob::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; startV = value(); begin(); }
void Knob::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick || e.mods.isPopupMenu()) return;
    float range = hi();
    float sens = e.mods.isShiftDown() ? 900.0f : 220.0f;
    if (sr_param_info(param)->kind == PK_CHOICE) sens = juce::jmax(60.0f, 24.0f * range);
    float v = startV - (float)e.getDistanceFromDragStartY() / sens * range;
    if (sr_param_info(param)->kind == PK_CHOICE) v = std::round(v);
    setValue(v);
}
void Knob::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void Knob::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    begin(); setValue(panel.proc.param(param)->convertFrom0to1(panel.proc.param(param)->getDefaultValue())); end();
}
void Knob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    float step = sr_param_info(param)->kind == PK_CHOICE ? (w.deltaY > 0 ? 1.0f : -1.0f) : w.deltaY * 0.05f * hi();
    begin(); setValue(value() + step); end();
}

/* ----------------------------------------------------------------------------------- toggle --- */
void Toggle::paint(juce::Graphics &g)
{
    int k = value() > 0.5f ? 0 : 1;                       /* (ON: the lever up) */
    const float z = (float)getHeight() / 54.0f;           /* (HOLD's is a big one) */
    auto img = sr_metal::toggle(k, 2, (int)(variant % 3), FACE, ART * z);
    auto c = getLocalBounds().toFloat().getCentre();
    g.setOpacity(1.0f);
    g.drawImage(img, juce::Rectangle<float>(c.x - 20.0f * z, c.y - 27.0f * z, 40.0f * z, 54.0f * z), juce::RectanglePlacement::stretchToFit);
}
void Toggle::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    bool up = e.position.y < (float)getHeight() * 0.5f;
    bool on = value() > 0.5f;
    bool nv = up ? true : false;
    if (nv == on) nv = !on;                               /* (at its end: a click flips it anyway) */
    begin(); setValue(nv ? 1.0f : 0.0f); end();
    panel.message(nv ? "HOLD: THE ROOM IS FROZEN" : "HOLD OFF");
    repaint();
}

/* --------------------------------------------------------------------------------- HwButton --- */
void HwButton::paint(juce::Graphics &g)
{
    auto c = getLocalBounds().toFloat().getCentre();
    float size = capD + 18.0f;
    auto img = sr_art::buttonCap(capD, getPosition().toFloat() + c, variant, ART);
    auto r = juce::Rectangle<float>(c.x - size * 0.5f, c.y - size * 0.5f + (down ? 0.7f : 0.0f), size, size);
    g.setOpacity(1.0f); g.drawImage(img, r, juce::RectanglePlacement::stretchToFit);
    if (down) { g.setColour(Colour(0x30000000)); g.fillEllipse(c.x - capD * 0.5f, c.y - capD * 0.5f + 0.7f, capD, capD); }
}
void HwButton::mouseDown(const juce::MouseEvent &e) { down = true; repaint(); if (onPress) onPress(e); }
void HwButton::mouseUp(const juce::MouseEvent &) { down = false; repaint(); }

/* ---------------------------------------------------------------------------------- display --- */
void Display::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(Colour(0x40ffffff)); g.fillRoundedRectangle(r.translated(0, 1.0f), 4.0f);
    g.setColour(Colour(0xff030202)); g.fillRoundedRectangle(r, 4.0f);
    auto in = r.reduced(5.0f);
    juce::ColourGradient gl(Colour(0xff120a03), in.getX(), in.getY(), Colour(0xff060301), in.getRight(), in.getBottom(), false);
    g.setGradientFill(gl); g.fillRoundedRectangle(in, 2.5f);
    const int cols = 22, rows = 2;
    float pitch = std::min((in.getWidth() - 10.0f) / (float)(cols * 6 - 1), (in.getHeight() - 10.0f) / (float)(rows * 8 - 1));
    float ox = in.getX() + (in.getWidth() - pitch * (float)(cols * 6 - 1)) * 0.5f;
    float oy = in.getY() + (in.getHeight() - pitch * (float)(rows * 8 - 1)) * 0.5f;
    float dot = pitch * 0.8f;
    for (int line = 0; line < rows; line++) {
        auto text = (line == 0 ? line1 : line2).toUpperCase();
        for (int ch = 0; ch < cols; ch++) {
            char c = ch < text.length() ? (char)text[ch] : ' ';
            auto *gl7 = glyph(c);
            for (int y = 0; y < 7; y++)
                for (int x = 0; x < 5; x++) {
                    bool on = gl7 && ((gl7[y] >> (4 - x)) & 1);
                    float px = ox + pitch * (float)(ch * 6 + x), py = oy + pitch * (float)(line * 8 + y);
                    if (on) {
                        g.setColour(AMBER.withAlpha(0.16f)); g.fillEllipse(px - dot * 0.5f, py - dot * 0.5f, dot * 2.0f, dot * 2.0f);
                        g.setColour(Colour(0xffffc070)); g.fillEllipse(px, py, dot, dot);
                    } else {
                        g.setColour(Colour(0xff1e1006)); g.fillEllipse(px, py, dot, dot);
                    }
                }
        }
    }
    /* the window's glass: the lamp in its top left corner, nothing else */
    juce::Path refl;
    refl.startNewSubPath(in.getX(), in.getY());
    refl.lineTo(in.getX() + in.getWidth() * 0.4f, in.getY());
    refl.lineTo(in.getX() + in.getWidth() * 0.22f, in.getBottom());
    refl.lineTo(in.getX(), in.getBottom());
    refl.closeSubPath();
    g.setColour(Colour(0x0cffffff)); g.fillPath(refl);
    g.setColour(Colour(0x22ffffff)); g.drawHorizontalLine((int)in.getY() + 1, in.getX() + 4, in.getRight() - 4);
}

/* ---------------------------------------------------------------------------------- VU, lights --- */
void VuMeter::step(float grDb)
{
    float t = grPos(grDb);
    vel = vel * 0.5f + (t - pos) * 0.34f;          /* (a needle: it swings, overshoots a hair, settles) */
    pos += vel;
}
void VuMeter::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    sr_art::vuNeedle(g, r, pos);
    sr_art::vuGlass(g, r, 0x5EEDu);
}
void Light::paint(juce::Graphics &g)
{
    auto c = getLocalBounds().toFloat().getCentre();
    float v = juce::jmax(0.0f, shown);
    if (kind == JEWEL) sr_art::jewel(g, c, (float)getWidth() * 0.26f, v, colour, seed);
    else if (kind == NEON) sr_art::neon(g, c, (float)getWidth() * 0.3f, v, seed + (juce::uint32)(v * 40.0f));
    else sr_art::led(g, c, (float)getWidth() * 0.22f, juce::jmin(1.0f, v), v > 1.0f ? RED : colour);
}

/* ------------------------------------------------------------------------------------ panel --- */
std::function<juce::uint32()> Panel::clock;

Panel::Panel(SrProcessor &p) : proc(p)
{
    setSize(W, H);
    build();
    startTimerHz(30);
}
Panel::~Panel() { stopTimer(); }

void Panel::touched(int i) { lastTouched = i; touchedAt = Panel::now(); }
void Panel::message(const juce::String &m) { msg = m; messageAt = Panel::now(); }

Knob *Panel::knob(int pr, Knob::Kind k, P2 c, const juce::String &label)
{
    juce::uint32 v = (juce::uint32)((int)(c.x * 7.0f + c.y * 13.0f) * 2654435761u) ^ 0x5A11u;
    auto *kn = new Knob(*this, pr, k, v);
    owned.emplace_back(kn); controls.push_back(kn); addAndMakeVisible(kn);
    float s = kn->diameter() + 34.0f;
    kn->setBounds(juce::Rectangle<float>(c.x - s * 0.5f, c.y - s * 0.5f, s, s).toNearestInt());
    float d = kn->diameter();
    const sr_param_t *info = sr_param_info(pr);
    int count = info->kind == PK_CHOICE ? info->count : k == Knob::SMALL ? 9 : k == Knob::BIG ? 21 : 11;
    scales.push_back({ c, d * 0.5f + (k == Knob::SMALL ? 6.0f : 8.0f), count, k != Knob::SMALL && info->kind != PK_CHOICE });
    juce::Rectangle<float> lr = k == Knob::SMALL ? juce::Rectangle<float>(c.x - 55, c.y - d * 0.5f - 34, 110, 20)
                                                 : juce::Rectangle<float>(c.x - 62, c.y - d * 0.5f - 56, 124, 38);
    if (pr == P_SHIM_PITCH) lr = lr.translated(0.0f, -20.0f);   /* (room for the +12 over it) */
    if (label.isNotEmpty())
        prints.push_back({ label, lr, k == Knob::SMALL ? 15.0f : 16.0f, true, juce::Justification::centredBottom });
    placed.push_back({ "knob " + srParamName(pr), juce::Rectangle<float>(c.x - d * 0.5f - 9, c.y - d * 0.5f - 9, d + 18, d + 18) });
    if (label.isNotEmpty()) placed.push_back({ "label " + srParamName(pr), lr });
    return kn;
}

Toggle *Panel::toggle(int pr, P2 c, const juce::String &label, std::initializer_list<const char *> pos)
{
    auto *t = new Toggle(*this, pr, (juce::uint32)(c.x * 31.0f + c.y));
    owned.emplace_back(t); controls.push_back(t); addAndMakeVisible(t);
    const float z = 1.7f;                                 /* (HOLD is played: a big switch) */
    t->setBounds(juce::Rectangle<float>(c.x - 20 * z, c.y - 27 * z, 40 * z, 54 * z).toNearestInt());
    juce::Rectangle<float> lr(c.x - 56, c.y - 27 * z - 34, 112, 26);
    if (label.isNotEmpty()) prints.push_back({ label, lr, 16.0f, true, juce::Justification::centredBottom });
    int i = 0;
    for (auto *p : pos) {
        float y = c.y - 32.0f + 64.0f * (float)i;
        prints.push_back({ p, { c.x + 30, y - 8, 46, 16 }, 14.0f, true, juce::Justification::centredLeft });
        placed.push_back({ juce::String("pos ") + p, { c.x + 30, y - 8, 30, 16 } });
        i++;
    }
    placed.push_back({ "toggle " + srParamName(pr), juce::Rectangle<float>(c.x - 16 * z, c.y - 27 * z, 32 * z, 54 * z) });
    placed.push_back({ "label " + srParamName(pr), lr });
    return t;
}

HwButton *Panel::button(P2 c, float d, const juce::String &label)
{
    auto *b = new HwButton(*this, d, (juce::uint32)(c.x * 131.0f + c.y * 17.0f));
    owned.emplace_back(b); addAndMakeVisible(b);
    b->setBounds(juce::Rectangle<float>(c.x - d * 0.5f - 10.0f, c.y - d * 0.5f - 10.0f, d + 20.0f, d + 20.0f).toNearestInt());
    juce::Rectangle<float> lr(c.x - 36, c.y + d * 0.5f + 7, 72, 16);
    prints.push_back({ label, lr, 13.5f, true, juce::Justification::centredTop });
    placed.push_back({ "button " + label, juce::Rectangle<float>(c.x - d * 0.5f - 2, c.y - d * 0.5f - 2, d + 4, d + 4) });
    placed.push_back({ "label " + label, lr });
    return b;
}

Light *Panel::light(Light::Kind k, P2 c, float r, Colour col)
{
    auto *l = new Light(k, col, (juce::uint32)(c.x * 17.0f + c.y));
    owned.emplace_back(l); lights.push_back(l); addAndMakeVisible(l);
    float s = r * 4.0f;
    l->setBounds(juce::Rectangle<float>(c.x - s * 0.5f, c.y - s * 0.5f, s, s).toNearestInt());
    placed.push_back({ "light", juce::Rectangle<float>(c.x - r * 1.45f, c.y - r * 1.45f, r * 2.9f, r * 2.9f) });
    return l;
}

void Panel::box(const juce::String &name, juce::Rectangle<float> a)
{
    auto f = Fonts::get().heavy(17.0f);
    float tw = juce::GlyphArrangement::getStringWidth(f, name) + 18.0f;
    boxes.push_back({ name, a, { a.getX() + 10.0f, a.getY() - 10.0f, tw, 20.0f } });
}

void Panel::build()
{
    using K = Knob::Kind;
    auto print = [&](const juce::String &t, juce::Rectangle<float> r, float h, bool bold, juce::Justification j = juce::Justification::centred) {
        prints.push_back({ t, r, h, bold, j });
        placed.push_back({ "print " + t, r });
    };
    /* ------------------------------------------------------------------------------ the top --- */
    light(Light::JEWEL, { 746, 74 }, 11.0f, RED)->level = [] { return 1.0f; };
    print("POWER", { 706, 98, 80, 16 }, 13.5f, true);
    addAndMakeVisible(display);
    display.setBounds(juce::Rectangle<float>(1010, 38, 450, 80).toNearestInt());
    placed.push_back({ "display", juce::Rectangle<float>(1010, 38, 450, 80) });
    display.onClick = [this](const juce::MouseEvent &) { showPresetMenu(); };
    print("PRESET", { 1010, 122, 450, 16 }, 13.5f, true);
    button({ 1522, 70 }, 30.0f, "PREV")->onPress = [this](const juce::MouseEvent &) { stepPreset(-1); };
    button({ 1600, 70 }, 30.0f, "NEXT")->onPress = [this](const juce::MouseEvent &) { stepPreset(1); };
    button({ 1678, 70 }, 30.0f, "SAVE")->onPress = [this](const juce::MouseEvent &) { savePreset(); };
    light(Light::LED, { 1790, 66 }, 6.0f, GREEN)->level = [this] {
        float v = proc.inLevel.load();
        return v > 0.99f ? 1.5f : juce::jlimit(0.0f, 1.0f, std::sqrt(v) * 1.6f);
    };
    light(Light::LED, { 1856, 66 }, 6.0f, GREEN)->level = [this] {
        float v = proc.outLevel.load();
        return v > 0.99f ? 1.5f : juce::jlimit(0.0f, 1.0f, std::sqrt(v) * 1.6f);
    };
    print("IN", { 1760, 86, 60, 16 }, 13.5f, true);
    print("OUT", { 1826, 86, 60, 16 }, 13.5f, true);

    /* ---------------------------------------------------------------------------- the chain --- */
    box("PRE FILTER", { PRE_X0, BOX_Y, PRE_X1 - PRE_X0, BOX_B - BOX_Y });
    knob(P_PRE_LOW, K::MAIN, { mid(PRE_X0, PRE_X1), RA }, "LOW CUT");
    knob(P_PRE_HIGH, K::MAIN, { mid(PRE_X0, PRE_X1), RB }, "HIGH CUT");
    knob(P_PREDELAY, K::SMALL, { mid(PRE_X0, PRE_X1), RC }, "PREDELAY");

    box("ROOM", { ROOM_X0, BOX_Y, ROOM_X1 - ROOM_X0, BOX_B - BOX_Y });
    knob(P_ROOM, K::BIG, { 430, RA }, "ROOM");
    knob(P_DECAY, K::BIG, { 611, RA }, "DECAY");
    knob(P_DAMP, K::MAIN, { 792, RA }, "DAMPING");
    knob(P_MOD, K::MAIN, { 430, RB }, "MODULATION");
    knob(P_SHIMMER, K::BIG, { 611, RB }, "SHIMMER");
    knob(P_SHIM_PITCH, K::MAIN, { 792, RB }, "SHIMMER\nPITCH");
    toggle(P_HOLD, { 556, RC + 6 }, "HOLD", { "ON", "OFF" });
    light(Light::JEWEL, { 684, RC - 2 }, 15.0f, RED)->level = [this] { return proc.hold.load(); };
    print("FREEZE", { 644, RC + 28, 80, 16 }, 13.5f, true);

    box("POST FILTER", { POST_X0, BOX_Y, POST_X1 - POST_X0, BOX_B - BOX_Y });
    knob(P_POST_LOW, K::MAIN, { mid(POST_X0, POST_X1), RA }, "LOW CUT");
    knob(P_POST_HIGH, K::MAIN, { mid(POST_X0, POST_X1), RB }, "HIGH CUT");
    print("MIDI CC 74", { POST_X0 + 10, RC - 22, POST_X1 - POST_X0 - 20, 18 }, 13.5f, true);
    print("MOVES THE HIGH CUT", { POST_X0 + 10, RC - 2, POST_X1 - POST_X0 - 20, 16 }, 12.5f, false);

    box("HARMONICS", { HARM_X0, BOX_Y, HARM_X1 - HARM_X0, BOX_B - BOX_Y });
    knob(P_HARM, K::BIG, { 1226, RA }, "HARMONICS");
    knob(P_FOCUS, K::MAIN, { 1364, RA }, "FOCUS");
    knob(P_COLOR, K::MAIN, { 1226, RB }, "COLOR");
    knob(P_RING, K::MAIN, { 1364, RB }, "RING");
    light(Light::NEON, { mid(HARM_X0, HARM_X1), RC - 16 }, 15.0f, AMBER)->level = [this] {
        return proc.value(P_HARM) > 0.001f ? juce::jlimit(0.0f, 1.0f, 0.12f + proc.harm.load() * 1.4f) : 0.0f;
    };
    print("OVERTONES", { mid(HARM_X0, HARM_X1) - 60, RC + 14, 120, 16 }, 13.5f, true);

    box("COMPRESSOR", { COMP_X0, BOX_Y, COMP_X1 - COMP_X0, BOX_B - BOX_Y });
    vuArea = { mid(COMP_X0, COMP_X1) - 92, 232, 184, 116 };
    addAndMakeVisible(vu);
    vu.setInterceptsMouseClicks(false, false);
    vu.setBounds(vuArea.toNearestInt());
    placed.push_back({ "meter", vuArea.expanded(12.0f) });
    knob(P_COMP, K::MAIN, { mid(COMP_X0, COMP_X1), RB }, "COMPRESSION");
    knob(P_SPEED, K::SMALL, { mid(COMP_X0, COMP_X1), RC }, "SPEED");

    box("OUTPUT", { OUT_X0, BOX_Y, OUT_X1 - OUT_X0, BOX_B - BOX_Y });
    knob(P_MIX, K::BIG, { mid(OUT_X0, OUT_X1), RA }, "MIX");
    knob(P_OUTPUT, K::MAIN, { mid(OUT_X0, OUT_X1), RB }, "OUTPUT");
    knob(P_WIDTH, K::SMALL, { mid(OUT_X0, OUT_X1), RC }, "WIDTH");
    /* the words at the ends of some scales, and SHIMMER PITCH's semitones (placed: checked like the rest) */
    for (auto &e : endWords()) placed.push_back({ "end " + e.text, e.r });
}

/* -------------------------------------------------------------------------------- presets --- */
void Panel::stepPreset(int d)
{
    int n = proc.getNumPrograms();
    int p = (proc.getCurrentProgram() + d + n) % n;
    proc.setCurrentProgram(p);
    message("PRESET " + juce::String(p + 1));
}
void Panel::showPresetMenu()
{
    juce::PopupMenu m;
    juce::StringArray groups;
    for (int i = 0; i < SR_NPRESETS; i++) groups.addIfNotAlreadyThere(SR_PRESETS[i].group);
    for (auto &gname : groups) {
        juce::PopupMenu sub;
        for (int i = 0; i < SR_NPRESETS; i++)
            if (gname == SR_PRESETS[i].group) sub.addItem(1 + i, SR_PRESETS[i].name, true, proc.getCurrentProgram() == i);
        m.addSubMenu(gname.substring(0, 1) + gname.substring(1).toLowerCase(), sub);
    }
    if (!proc.userPresets.empty()) {
        juce::PopupMenu us;
        for (size_t i = 0; i < proc.userPresets.size(); i++)
            us.addItem(1 + SR_NPRESETS + (int)i, proc.userPresets[i].name, true, proc.getCurrentProgram() == SR_NPRESETS + (int)i);
        m.addSubMenu("Yours", us);
    }
    m.addSeparator();
    m.addItem(1000, "Save as ...");
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&display), [this](int r) {
        if (r > 0 && r < 1000) { proc.setCurrentProgram(r - 1); message("PRESET " + juce::String(r)); }
        if (r == 1000) savePreset();
    });
}
void Panel::savePreset()
{
    auto *w = new juce::AlertWindow("Save preset", "A name for it (18 letters):", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor("name", proc.getProgramName(proc.getCurrentProgram()));
    w->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    w->enterModalState(true, juce::ModalCallbackFunction::create([this, w](int res) {
        if (res == 1) {
            int p = proc.savePreset(w->getTextEditorContents("name"));
            message(p >= 0 ? "SAVED " + proc.getProgramName(p) : "COULD NOT SAVE");
        }
    }), true);
}

/* ------------------------------------------------------------------------------- the display --- */
void Panel::updateDisplay()
{
    auto now = Panel::now();
    const int C = 22;
    juce::String ver = juce::String("V") + JucePlugin_VersionString;
    juce::String name = proc.getProgramName(proc.getCurrentProgram()).substring(0, C - 1 - ver.length());
    juce::String l1 = name.paddedRight(' ', C - ver.length()) + ver;
    juce::String l2;
    if (msg.isNotEmpty() && now - messageAt < 1800) l2 = msg;
    else if (lastTouched >= 0 && now - touchedAt < 2200) {
        juce::String n = srParamName(lastTouched), v = srValueText(lastTouched, proc.value(lastTouched));
        l2 = n.substring(0, C - 1 - v.length()).paddedRight(' ', C - v.length()) + v;
    } else if (proc.hold.load() > 0.5f) {
        l2 = "HOLD - FROZEN";
    } else {
        juce::String d = srValueText(P_DECAY, proc.value(P_DECAY)), m = "MIX " + srValueText(P_MIX, proc.value(P_MIX));
        l2 = ("DECAY " + d).paddedRight(' ', C - m.length()) + m;
    }
    l1 = l1.substring(0, C); l2 = l2.substring(0, C);
    if (l1 != display.line1 || l2 != display.line2) { display.line1 = l1; display.line2 = l2; display.repaint(); }
}

void Panel::timerCallback()
{
    for (auto *c : controls) if (c->changed()) c->repaint();
    for (auto *l : lights) {
        float v = l->level ? l->level() : 0.0f;
        if (std::abs(v - l->shown) > 0.01f || l->kind == Light::NEON) {
            if (std::abs(v - l->shown) > 0.004f) { l->shown = v; l->repaint(); }
        }
    }
    float before = vu.pos;
    vu.step(proc.value(P_COMP) > 0.0005f ? proc.grDb.load() : 0.0f);
    if (std::abs(vu.pos - before) > 0.0005f) vu.repaint();
    updateDisplay();
}

std::vector<std::pair<juce::String, juce::Rectangle<float>>> Panel::parts() const { return placed; }

std::vector<Panel::Word> Panel::endWords()
{
    std::vector<Word> v;
    {
        P2 c(792, RB);
        const char *nm[SP_COUNT] = { "-12", "+7", "+12", "+19", "+24" };
        for (int i = 0; i < SP_COUNT; i++) {
            float a = -0.75f * PI + 1.5f * PI * (float)i / (float)(SP_COUNT - 1), rr = 31.0f + 8.0f + 20.0f;
            float dy = (i == 0 || i == SP_COUNT - 1) ? 6.0f : 0.0f;   /* (the two at the bottom a little lower) */
            v.push_back({ nm[i], juce::Rectangle<float>(c.x + std::sin(a) * rr - 15, c.y - std::cos(a) * rr - 7 + dy, 30, 14) });
        }
    }
    auto ends = [&](P2 c, const char *lo, const char *hi) {
        float rr = 22.0f + 6.0f + 10.0f, a0 = -0.75f * PI, a1 = 0.75f * PI;
        v.push_back({ lo, juce::Rectangle<float>(c.x + std::sin(a0) * rr - 34, c.y - std::cos(a0) * rr + 6, 40, 14) });
        v.push_back({ hi, juce::Rectangle<float>(c.x + std::sin(a1) * rr - 6, c.y - std::cos(a1) * rr + 6, 52, 14) });
    };
    ends({ mid(COMP_X0, COMP_X1), RC }, "SLOW", "FAST");
    ends({ mid(OUT_X0, OUT_X1), RC }, "MONO", "WIDE");
    ends({ mid(PRE_X0, PRE_X1), RC }, "0", "0.5 S");
    return v;
}

/* ------------------------------------------------------------------------ the static picture --- */
void Panel::paintBackground(juce::Graphics &g)
{
    using namespace sr_art;
    auto &F = Fonts::get();
    g.fillAll(Colour(0xff09090a));
    /* the face: hammertone enamel; fingerprints where the hands go (ROOM, DECAY, MIX, the preset buttons) */
    {
        std::vector<sr_art::Print> pr = { { { 486 - FX0, 404 }, 10.0f, 0.5f, 21 }, { { 690 - FX0, 404 }, 9.0f, -0.4f, 22 },
                                          { { 1866 - FX0, 404 }, 9.5f, 1.0f, 23 }, { { 1640 - FX0, 146 }, 9.0f, 0.3f, 24 },
                                          { { 1296 - FX0, 590 }, 8.5f, -0.9f, 25 }, { { 470 - FX0, 742 }, 9.0f, 1.3f, 26 } };
        auto face = hammertone((int)(FX1 - FX0), H, ART, FACE, 0x5A1Fu, FX0, 0.0f, pr);
        g.setOpacity(1.0f); g.drawImage(face, { FX0, 0, FX1 - FX0, (float)H }, juce::RectanglePlacement::stretchToFit);
        g.setColour(Colour(0x40ffffff)); g.drawHorizontalLine(1, FX0, FX1);
        scratches(g, { FX0, 0, FX1 - FX0, (float)H }, 0x5C5Du, Colour(0x30ffffff), Colour(0x40000000));
    }
    /* the name plate: ground aluminium, screwed on, the name cut into it and filled black */
    {
        juce::Rectangle<float> np(104, 26, 560, 106);
        g.setColour(Colour(0x90000000)); g.fillRoundedRectangle(np.translated(2.0f, 3.5f), 4.0f);
        std::vector<sr_art::Print> pr = { { { 470, 80 }, 8.0f, 0.7f, 41 } };
        auto plate = groundMetal((int)np.getWidth(), (int)np.getHeight(), ART, Colour(0xffb6babd), 0x9A7Eu, np.getX(), np.getY(), {}, pr);
        {
            juce::Graphics::ScopedSaveState ss(g);
            juce::Path clip; clip.addRoundedRectangle(np, 4.0f);
            g.reduceClipRegion(clip);
            g.setOpacity(1.0f); g.drawImage(plate, np, juce::RectanglePlacement::stretchToFit);
        }
        g.setColour(Colour(0x90ffffff)); g.drawRoundedRectangle(np.reduced(0.6f), 4.0f, 0.8f);
        g.setColour(Colour(0x70000000)); g.drawRoundedRectangle(np.expanded(0.4f), 4.4f, 0.8f);
        engraved(g, "SCHALL&RAUM", { 146, 36, 500, 64 }, F.heavy(58.0f), juce::Justification::centredLeft, Colour(0xff15171a));
        engraved(g, "STEREO REVERB   -   MODELL SR-1   -   V" + juce::String(JucePlugin_VersionString), { 148, 98, 500, 22 },
                 F.heavy(15.0f), juce::Justification::centredLeft, Colour(0xff1d2023));
        for (P2 c : { P2(np.getX() + 14, np.getY() + 14), P2(np.getRight() - 14, np.getY() + 14), P2(np.getX() + 14, np.getBottom() - 14),
                      P2(np.getRight() - 14, np.getBottom() - 14) })
            screw(g, c, 5.0f, (juce::uint32)(c.x * 3 + c.y), false);
    }
    /* the display's and the meter's bezels: black bakelite, its edge catching the lamp */
    auto bezel = [&](juce::Rectangle<float> r, float rr) {
        g.setColour(Colour(0x90000000)); g.fillRoundedRectangle(r.translated(2.0f, 3.0f), rr);
        juce::ColourGradient bz(Colour(0xff3a3b3d), r.getX(), r.getY(), Colour(0xff0a0a0b), r.getRight(), r.getBottom(), false);
        g.setGradientFill(bz); g.fillRoundedRectangle(r, rr);
        g.setColour(Colour(0x50ffffff)); g.drawRoundedRectangle(r.reduced(0.7f), rr, 0.9f);
        g.setColour(Colour(0xff050505)); g.fillRoundedRectangle(r.reduced(6.0f), rr * 0.5f);
    };
    bezel(juce::Rectangle<float>(1010, 38, 450, 80).expanded(9.0f), 7.0f);
    bezel(vuArea.expanded(12.0f), 8.0f);
    {
        auto face = vuFace(vuArea.getWidth(), vuArea.getHeight(), ART * 1.5f, 0xF00Du);
        g.setOpacity(1.0f); g.drawImage(face, vuArea, juce::RectanglePlacement::stretchToFit);
        for (P2 c : { P2(vuArea.getX() - 5, vuArea.getY() - 5), P2(vuArea.getRight() + 5, vuArea.getY() - 5),
                      P2(vuArea.getX() - 5, vuArea.getBottom() + 5), P2(vuArea.getRight() + 5, vuArea.getBottom() + 5) })
            screw(g, c, 3.2f, (juce::uint32)(c.x + c.y * 3), true);
    }
    auto ink = [](float a) { return INK.withAlpha(juce::jlimit(0.0f, 1.0f, a)); };
    /* the boxes: a thin frame, broken where its name is */
    for (auto &b : boxes) {
        auto a = b.area;
        g.setColour(ink(0.6f));
        float tx0 = b.tab.getX() - 3, tx1 = b.tab.getRight() + 3, rr = 6.0f;
        juce::Path p;
        p.startNewSubPath(tx1, a.getY());
        p.lineTo(a.getRight() - rr, a.getY()); p.quadraticTo(a.getRight(), a.getY(), a.getRight(), a.getY() + rr);
        p.lineTo(a.getRight(), a.getBottom() - rr); p.quadraticTo(a.getRight(), a.getBottom(), a.getRight() - rr, a.getBottom());
        p.lineTo(a.getX() + rr, a.getBottom()); p.quadraticTo(a.getX(), a.getBottom(), a.getX(), a.getBottom() - rr);
        p.lineTo(a.getX(), a.getY() + rr); p.quadraticTo(a.getX(), a.getY(), a.getX() + rr, a.getY());
        p.lineTo(tx0, a.getY());
        g.strokePath(p, juce::PathStrokeType(1.4f));
        g.setFont(F.heavy(17.0f)); g.setColour(ink(0.97f));
        g.drawText(b.name, b.tab, juce::Justification::centred);
        szoom::record(b.area.expanded(6.0f), b.tab);
    }
    /* the way the sound goes: arrows between the boxes, IN and OUT at the ends */
    {
        g.setColour(ink(0.85f));
        auto arrow = [&](float x0, float x1) {
            g.drawLine(x0, FLOW_Y, x1 - 7, FLOW_Y, 2.0f);
            juce::Path h; h.addTriangle(x1, FLOW_Y, x1 - 9, FLOW_Y - 5.5f, x1 - 9, FLOW_Y + 5.5f);
            g.fillPath(h);
        };
        arrow(FX0 + 6, PRE_X0 - 3);
        arrow(PRE_X1 + 3, ROOM_X0 - 3); arrow(ROOM_X1 + 3, POST_X0 - 3); arrow(POST_X1 + 3, HARM_X0 - 3);
        arrow(HARM_X1 + 3, COMP_X0 - 3); arrow(COMP_X1 + 3, OUT_X0 - 3); arrow(OUT_X1 + 3, FX1 - 6);
        g.setFont(F.heavy(12.5f));
        g.drawText("IN", juce::Rectangle<float>(FX0 + 2, FLOW_Y - 24, 28, 14), juce::Justification::centred);
        g.drawText("OUT", juce::Rectangle<float>(FX1 - 30, FLOW_Y - 24, 28, 14), juce::Justification::centred);
    }
    /* the scales: ticks round each knob; the main knobs' ends numbered, the choices named */
    for (auto &s : scales) {
        int n = s.count;
        for (int i = 0; i < n; i++) {
            float a = -0.75f * PI + 1.5f * PI * (float)i / (float)(n - 1);
            bool major = i == 0 || i == n - 1 || i == (n - 1) / 2 || (n == 21 && i % 5 == 0) || n <= 6;
            float r0 = s.r - (major ? 5.0f : 3.0f), r1 = s.r;
            g.setColour(INK.withAlpha(major ? 0.92f : 0.58f));
            g.drawLine(s.c.x + std::sin(a) * r0, s.c.y - std::cos(a) * r0, s.c.x + std::sin(a) * r1, s.c.y - std::cos(a) * r1, major ? 1.6f : 1.0f);
        }
        if (s.numbers) {
            g.setFont(F.heavy(13.0f)); g.setColour(INK.withAlpha(0.88f));
            float rr = s.r + 11.0f, a0 = -0.75f * PI, a1 = 0.75f * PI;
            g.drawText("0", juce::Rectangle<float>(s.c.x + std::sin(a0) * rr - 12, s.c.y - std::cos(a0) * rr - 4, 24, 16), juce::Justification::centred);
            g.drawText("10", juce::Rectangle<float>(s.c.x + std::sin(a1) * rr - 12, s.c.y - std::cos(a1) * rr - 4, 24, 16), juce::Justification::centred);
        }
    }
    /* SHIMMER PITCH's semitones, the ends that mean something else than 0 .. 10 */
    g.setColour(INK.withAlpha(0.9f));
    for (auto &e : endWords()) {
        g.setFont(F.heavy(12.5f));
        g.drawText(e.text, e.r, juce::Justification::centred);
    }
    /* the print */
    juce::Random rnd(0x5A4F);
    for (auto &p : prints) {
        g.setFont(p.bold ? F.heavy(p.h) : F.label(p.h));
        g.setColour(ink(0.88f + 0.12f * rnd.nextFloat()));
        g.drawFittedText(p.text, p.r.toNearestInt(), p.j, 2, 0.85f);
    }
    /* the foot of the panel */
    g.setFont(F.heavy(13.0f)); g.setColour(ink(0.6f));
    g.drawText("PRE FILTER  >  ROOM  >  POST FILTER  >  HARMONICS  >  COMPRESSOR  >  OUTPUT     -     EVERY KNOB AUTOMATABLE, RIGHT CLICK FOR MIDI LEARN",
               juce::Rectangle<float>(FX0 + 30, 786, FX1 - FX0 - 200, 20), juce::Justification::centredLeft);
    g.drawText("swtdr34mz", juce::Rectangle<float>(FX1 - 160, 786, 130, 20), juce::Justification::centredRight);
    /* the screws in the corners of the face */
    for (P2 c : { P2(FX0 + 18, 18), P2(FX1 - 18, 18), P2(FX0 + 18, (float)H - 18), P2(FX1 - 18, (float)H - 18) })
        screw(g, c, 5.5f, (juce::uint32)(c.x * 3 + c.y), false);
    /* the cheeks, over the face's edges */
    auto cl = woodCheek((int)CHEEK, H, ART, false, 0.0f);
    auto cr = woodCheek((int)CHEEK, H, ART, true, FX1);
    for (int s = 0; s < 2; s++) {
        float x0 = s ? FX1 : CHEEK;
        juce::ColourGradient sh(Colour(0xa0000000), x0, 0, Colour(0x00000000), x0 + (s ? -16.0f : 16.0f), 0, false);
        g.setGradientFill(sh);
        g.fillRect(s ? juce::Rectangle<float>(x0 - 16, 0, 16, (float)H) : juce::Rectangle<float>(x0, 0, 16, (float)H));
    }
    g.setOpacity(1.0f); g.drawImage(cl, { 0, 0, CHEEK, (float)H }, juce::RectanglePlacement::stretchToFit);
    g.setOpacity(1.0f); g.drawImage(cr, { FX1, 0, CHEEK, (float)H }, juce::RectanglePlacement::stretchToFit);
}

static juce::Image *backgroundCache = nullptr;
void Panel::paint(juce::Graphics &g)
{
    if (backgroundCache == nullptr) {
        backgroundCache = new juce::Image(juce::Image::RGB, (int)(W * ART), (int)(H * ART), true);
        juce::Graphics bg(*backgroundCache);
        bg.addTransform(juce::AffineTransform::scale(ART));
        paintBackground(bg);
    }
    g.setOpacity(1.0f); g.drawImage(*backgroundCache, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
}
void releaseBackground() { delete backgroundCache; backgroundCache = nullptr; }

std::vector<szoom::Section> Panel::zoomSections() const
{
    std::vector<szoom::Section> v;
    for (auto &b : boxes) v.push_back({ b.area.expanded(6.0f), b.tab });
    return v;
}

/* ----------------------------------------------------------------------------------- editor --- */
SrEditor::SrEditor(SrProcessor &p) : AudioProcessorEditor(&p), proc(p), panel(p)
{
    float s = proc.uiScale.load();
    if (s <= 0.0f) {
        auto area = juce::Rectangle<int>(0, 0, 1920, 1080);
        if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            area = d->userArea;
        s = juce::jmin((float)(area.getWidth() - 40) / (float)sr_ui::Panel::W, (float)(area.getHeight() - 90) / (float)sr_ui::Panel::H, 1.0f);
    }
    s = juce::jlimit(0.35f, 1.5f, s);
    addAndMakeVisible(panel);
    zoom.setSections(panel.zoomSections());
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio((double)sr_ui::Panel::W / sr_ui::Panel::H);
    setResizeLimits(sr_ui::Panel::W * 7 / 20, sr_ui::Panel::H * 7 / 20, sr_ui::Panel::W * 3 / 2, sr_ui::Panel::H * 3 / 2);
    ready = true;
    setSize((int)std::lround(sr_ui::Panel::W * s), (int)std::lround(sr_ui::Panel::H * s));
}

SrEditor::~SrEditor() { SrProcessor::rememberScale(proc.uiScale.load()); }

void SrEditor::resized()
{
    float s = (float)getWidth() / (float)sr_ui::Panel::W;
    zoom.resized();
    if (ready) proc.uiScale.store(s);
}
