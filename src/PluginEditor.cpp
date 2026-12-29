/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "BinaryData.h"
#include "Art.h"
#include "Metal.h"
#include <cmath>
#include "SwtdPicture.h"

using namespace sr_ui;
using juce::Colour;

#ifndef JucePlugin_VersionString
#define JucePlugin_VersionString "0.0.0"
#endif

namespace {
constexpr float PI = 3.14159265f;
/* the swtdr34mz colours: the logo's cyan on black, the site's text and its muted grey-green */
const Colour CYAN(0xff00f6ff), TEXT(0xffd9fbfc), MUTED(0xff7a9799), RED(0xffff3a2a), FACE(0xff17191a);
constexpr float ART = 2.0f;                  /* the materials' pixels per unit */
/* the pedal's box, its face inside the die-cast edge */
const juce::Rectangle<float> ENC(34, 26, 1732, 988);
constexpr float BEVEL = 16.0f, ENC_R = 42.0f;
/* the chain's boxes and their columns, the three rows, the footswitches */
constexpr float BOX_Y = 280.0f, BOX_B = 740.0f, RA = 392.0f, RB = 556.0f, RC = 678.0f, FLOW_Y = 510.0f;
constexpr float PRE_X0 = 74, PRE_X1 = 260, ROOM_X0 = 282, ROOM_X1 = 778, POST_X0 = 800, POST_X1 = 986;
constexpr float HARM_X0 = 1008, HARM_X1 = 1276, COMP_X0 = 1298, COMP_X1 = 1504, OUT_X0 = 1526, OUT_X1 = 1692;
constexpr float FS_K = 1.9f, FS_Y = 916.0f, FS_LED = 768.0f, FS_ON = 600.0f, FS_HOLD = 1200.0f;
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

/* the logo's cloud, as a print: its light as the ink's cover, in cyan */
juce::Image logoPrint()
{
    auto src = swtd::soft(juce::ImageFileFormat::loadFrom(BinaryData::logo_jpg, (size_t)BinaryData::logo_jpgSize));
    if (!src.isValid()) return {};
    juce::Image out = swtd::picture(juce::Image::ARGB, src.getWidth(), src.getHeight(), true);
    juce::Image::BitmapData s(src, juce::Image::BitmapData::readOnly), d(out, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < src.getHeight(); y++)
        for (int x = 0; x < src.getWidth(); x++) {
            auto c = s.getPixelColour(x, y);
            float l = juce::jmax(c.getFloatRed(), c.getFloatGreen(), c.getFloatBlue());
            float cr = juce::jmax(0.0f, l - c.getFloatRed());              /* (the cyan of the cloud, not the white crosshair) */
            float a = 0.85f * juce::jlimit(0.0f, 1.0f, (l - 0.1f) * 1.1f) * (0.35f + 0.65f * juce::jlimit(0.0f, 1.0f, cr * 3.0f + 0.2f));
            d.setPixelColour(x, y, CYAN.withAlpha(a));
        }
    return out;
}
} // namespace

/* ------------------------------------------------------------------------------------ fonts --- */
static Fonts *fonts = nullptr;
Fonts &Fonts::get()
{
    if (fonts == nullptr) {
        fonts = new Fonts();
        fonts->regular = juce::Typeface::createSystemTypefaceFor(BinaryData::SpaceGroteskMedium_ttf, BinaryData::SpaceGroteskMedium_ttfSize);
        fonts->bold = juce::Typeface::createSystemTypefaceFor(BinaryData::SpaceGroteskBold_ttf, BinaryData::SpaceGroteskBold_ttfSize);
        fonts->mono = juce::Typeface::createSystemTypefaceFor(BinaryData::JetBrainsMonoBold_ttf, BinaryData::JetBrainsMonoBold_ttfSize);
    }
    return *fonts;
}
void Fonts::release() { delete fonts; fonts = nullptr; }
void releaseBackground();
UiResources::~UiResources() { Fonts::release(); sr_art::releaseCaches(); sr_metal::release(); releaseBackground(); }
juce::Font Fonts::label(float h) const { return juce::Font(juce::FontOptions(regular).withHeight(h)); }
juce::Font Fonts::heavy(float h) const { return juce::Font(juce::FontOptions(bold).withHeight(h)); }
juce::Font Fonts::code(float h) const { return juce::Font(juce::FontOptions(mono).withHeight(h)); }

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
void Control::begin() { swtd::gestureBegin(panel.proc.param(param)); panel.touched(param); }
void Control::end() { swtd::gestureEnd(panel.proc.param(param)); }
bool Control::changed()
{
    float v = value();
    if (std::abs(v - drawn) < 1e-6f) return false;
    drawn = v;
    return true;
}

/* ------------------------------------------------------------------------------------- knob --- */
Knob::Knob(Panel &p, int pr, Kind k, juce::uint32 v) : Control(p, pr), kind(k), variant(v) {}
float Knob::diameter() const { return kind == MAIN ? 62.0f : kind == BIG ? 82.0f : 44.0f; }

void Knob::paint(juce::Graphics &g)
{
    /* the machined knob, traced (its picture fills this component); the pointer engraved into its top and painted */
    const float R = diameter() * 0.5f, Hk = 0.62f * R;
    auto img = sr_metal::knob(R, (int)(variant & 0x7fff), wear, FACE, ART);
    g.setOpacity(1.0f);
    g.drawImage(img, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    const float cxx = R + 14.0f, cyy = R + Hk * 0.5f + 6.0f - Hk * 0.5f;      /* (the top's centre: half its height up) */
    float norm = value() / std::max(0.001f, hi());
    float a = -0.75f * PI + 1.5f * PI * norm;
    float s = std::sin(a), co = -std::cos(a);
    float w = juce::jmax(1.6f, R * 0.085f);
    P2 p0(cxx + s * R * 0.2f, cyy + co * R * 0.2f), p1(cxx + s * R * 0.78f, cyy + co * R * 0.78f);
    /* the groove: its far wall in shadow, its near wall catching the lamp */
    g.setColour(Colour(0xe0000000)); g.drawLine(p0.x, p0.y - 0.5f, p1.x, p1.y - 0.5f, w + 1.2f);
    g.setColour(Colour(0x30ffffff)); g.drawLine(p0.x, p0.y + 0.8f, p1.x, p1.y + 0.8f, w * 0.6f);
    /* the paint in it, worn thin along the way on the old ones */
    Colour paintC = TEXT.interpolatedWith(Colour(0xffbcd4d6), wear * 0.5f);
    juce::Random rnd((juce::int64)variant);
    const int segs = 8;
    for (int i = 0; i < segs; i++) {
        float t0 = (float)i / segs, t1 = (float)(i + 1) / segs;
        float worn = wear * rnd.nextFloat();
        g.setColour(paintC.withAlpha(juce::jlimit(0.25f, 1.0f, 0.97f - worn * 0.75f)));
        g.drawLine(p0.x + (p1.x - p0.x) * t0, p0.y + (p1.y - p0.y) * t0, p0.x + (p1.x - p0.x) * t1, p0.y + (p1.y - p0.y) * t1, w * 0.72f);
    }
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
    float step = sr_param_info(param)->kind == PK_CHOICE ? ((float) swtd::wheelSteps(this, w)) : w.deltaY * 0.05f * hi();
    begin(); setValue(value() + step); end();
}

/* ------------------------------------------------------------------------------- footswitch --- */
void FootSwitch::paint(juce::Graphics &g)
{
    /* traced, drawn 1.9 times its units (a real 3PDT footswitch on a pedal this size) */
    auto img = sr_metal::footswitch(down, param == P_HOLD ? 3 : 1, FACE, ART * FS_K);
    g.setOpacity(1.0f);
    g.drawImage(img, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
}
void FootSwitch::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    down = true;
    begin(); setValue(value() > 0.5f ? 0.0f : 1.0f); end();
    if (param == P_HOLD) panel.message(value() > 0.5f ? "HOLD: THE ROOM FROZEN" : "HOLD OFF");
    else panel.message(value() > 0.5f ? "BYPASSED - TAIL RINGS OUT" : "ON");
    repaint();
}
void FootSwitch::mouseUp(const juce::MouseEvent &) { down = false; menuClick = false; repaint(); }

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
    g.setColour(Colour(0xff010202)); g.fillRoundedRectangle(r, 3.0f);
    auto in = r.reduced(4.0f);
    juce::ColourGradient gl(Colour(0xff021214), in.getX(), in.getY(), Colour(0xff000506), in.getRight(), in.getBottom(), false);
    g.setGradientFill(gl); g.fillRoundedRectangle(in, 2.0f);
    const int cols = 22, rows = 2;
    float pitch = std::min((in.getWidth() - 12.0f) / (float)(cols * 6 - 1), (in.getHeight() - 12.0f) / (float)(rows * 8 - 1));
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
                        g.setColour(CYAN.withAlpha(0.15f)); g.fillEllipse(px - dot * 0.5f, py - dot * 0.5f, dot * 2.0f, dot * 2.0f);
                        g.setColour(Colour(0xffaafcff)); g.fillEllipse(px, py, dot, dot);
                    } else {
                        g.setColour(Colour(0xff031a1d)); g.fillEllipse(px, py, dot, dot);
                    }
                }
        }
    }
    /* its glass: the lamp in its top left corner, nothing else */
    juce::Path refl;
    refl.startNewSubPath(in.getX(), in.getY());
    refl.lineTo(in.getX() + in.getWidth() * 0.36f, in.getY());
    refl.lineTo(in.getX() + in.getWidth() * 0.2f, in.getBottom());
    refl.lineTo(in.getX(), in.getBottom());
    refl.closeSubPath();
    g.setColour(Colour(0x0affffff)); g.fillPath(refl);
    g.setColour(Colour(0x1effffff)); g.drawHorizontalLine((int)in.getY() + 1, in.getX() + 4, in.getRight() - 4);
}

/* ------------------------------------------------------------------------------- the ladder --- */
const float GrLadder::STEPS[GrLadder::N] = { 1, 2, 3, 4, 6, 8, 10, 12, 15, 20 };
void GrLadder::paint(juce::Graphics &g)
{
    const float pitch = 17.0f, w = 11.0f, h = 18.0f;
    float x0 = ((float)getWidth() - pitch * (float)(N - 1)) * 0.5f, cy = (float)getHeight() * 0.5f;
    for (int i = 0; i < N; i++) {
        float x = x0 + pitch * (float)i;
        bool on = gr >= STEPS[i] - 0.25f;
        Colour col = i >= N - 2 ? RED : CYAN;
        juce::Rectangle<float> led(x - w * 0.5f, cy - h * 0.5f, w, h);
        if (on)
            for (int k = 4; k >= 1; k--) { g.setColour(col.withAlpha(0.07f)); g.fillRoundedRectangle(led.expanded((float)k * 2.2f), 3.0f + (float)k); }
        Colour off = col.withMultipliedBrightness(0.22f).withMultipliedSaturation(0.8f);
        juce::ColourGradient lg(on ? Colour(0xffeaffff).interpolatedWith(col, 0.35f) : off.brighter(0.2f), led.getCentreX(), led.getY() + 3,
                                on ? col : off.darker(0.5f), led.getCentreX(), led.getBottom(), false);
        g.setGradientFill(lg); g.fillRoundedRectangle(led, 1.6f);
        g.setColour(Colour(0x50ffffff)); g.fillRoundedRectangle(led.withHeight(h * 0.3f).reduced(1.5f, 1.0f), 1.0f);
        g.setColour(Colour(0xc0000000)); g.drawRoundedRectangle(led.expanded(0.8f), 2.0f, 1.0f);
    }
}

/* ------------------------------------------------------------------------------------ light --- */
void Light::paint(juce::Graphics &g)
{
    auto c = getLocalBounds().toFloat().getCentre();
    float v = juce::jmax(0.0f, shown);
    Colour col = v > 1.0f ? RED : colour;
    /* a chrome bezel round the LED (as on a pedal), the LED in it; lit, its light on the black around it */
    float r = radius;
    g.setColour(Colour(0x80000000)); g.fillEllipse(c.x - r * 1.75f + 1.5f, c.y - r * 1.75f + 2.5f, r * 3.5f, r * 3.5f);
    juce::ColourGradient bz(Colour(0xffe9ecee), c.x - r, c.y - r * 1.4f, Colour(0xff2d3033), c.x + r, c.y + r * 1.4f, false);
    bz.addColour(0.5, Colour(0xff8a8e92));
    g.setGradientFill(bz); g.fillEllipse(c.x - r * 1.7f, c.y - r * 1.7f, r * 3.4f, r * 3.4f);
    g.setColour(Colour(0xff080909)); g.fillEllipse(c.x - r * 1.18f, c.y - r * 1.18f, r * 2.36f, r * 2.36f);
    sr_art::led(g, c, r, juce::jmin(1.0f, v), col);
    if (v > 0.02f) {
        juce::ColourGradient glow(col.withAlpha(0.22f * juce::jmin(1.0f, v)), c.x, c.y, col.withAlpha(0.0f), c.x + r * 5.5f, c.y, true);
        g.setGradientFill(glow); g.fillEllipse(c.x - r * 5.5f, c.y - r * 5.5f, r * 11.0f, r * 11.0f);
    }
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
    float d = kn->diameter(), R = d * 0.5f, Hk = 0.62f * R;
    /* worn: each its own, the lower ones (nearer the feet) more */
    kn->wear = juce::jlimit(0.05f, 1.0f, 0.15f + 0.45f * (float)((v >> 9) & 255) / 255.0f + (c.y > 500.0f ? 0.2f : 0.0f) + (c.y > 640.0f ? 0.1f : 0.0f));
    kn->setBounds(juce::Rectangle<float>(c.x - R - 14.0f, c.y - R - Hk * 0.5f - 6.0f, 2.0f * R + 34.0f, 2.0f * R + Hk * 0.5f + 26.0f).toNearestInt());
    const sr_param_t *info = sr_param_info(pr);
    int count = info->kind == PK_CHOICE ? info->count : k == Knob::SMALL ? 9 : k == Knob::BIG ? 21 : 11;
    scales.push_back({ c, d * 0.5f + (k == Knob::SMALL ? 6.0f : 8.0f), count, k != Knob::SMALL && info->kind != PK_CHOICE });
    juce::Rectangle<float> lr = k == Knob::SMALL ? juce::Rectangle<float>(c.x - 60, c.y - d * 0.5f - 36, 120, 22)
                                                 : juce::Rectangle<float>(c.x - 66, c.y - d * 0.5f - 58, 132, 40);
    lr = lr.translated(0.0f, -Hk * 0.5f);                    /* (the knob's top stands higher: seen from the front) */
    if (pr == P_SHIM_PITCH) lr = lr.translated(0.0f, -20.0f);   /* (room for the +12 over it) */
    if (label.isNotEmpty())
        prints.push_back({ label, lr, k == Knob::SMALL ? 16.0f : 17.5f, 1, juce::Justification::centredBottom, TEXT });
    placed.push_back({ "knob " + srParamName(pr), juce::Rectangle<float>(c.x - d * 0.5f - 9, c.y - d * 0.5f - 9 - Hk * 0.5f, d + 18, d + 18 + Hk * 0.5f) });
    if (label.isNotEmpty()) placed.push_back({ "label " + srParamName(pr), lr });
    return kn;
}

FootSwitch *Panel::footSwitch(int pr, P2 c, bool inverted, const juce::String &label, const juce::String &sub)
{
    auto *f = new FootSwitch(*this, pr, inverted);
    owned.emplace_back(f); controls.push_back(f); addAndMakeVisible(f);
    f->setBounds(juce::Rectangle<float>(c.x - 40.0f * FS_K, c.y - 60.0f * FS_K, 88.0f * FS_K, 106.0f * FS_K).toNearestInt());
    placed.push_back({ "footswitch " + label, juce::Rectangle<float>(c.x - 25.0f * FS_K, c.y - 46.0f * FS_K, 50.0f * FS_K, 71.0f * FS_K) });
    auto *l = light({ c.x, FS_LED }, 7.0f, CYAN);
    l->level = [f] { return f->lit() ? 1.0f : 0.0f; };
    juce::Rectangle<float> lr(c.x - 90, FS_LED + 18, 180, 26), sr(c.x - 120, FS_LED + 44, 240, 16);
    prints.push_back({ label, lr, 24.0f, 1, juce::Justification::centred, CYAN });
    prints.push_back({ sub, sr, 13.0f, 2, juce::Justification::centred, MUTED });
    placed.push_back({ "label " + label, lr });
    placed.push_back({ "sub " + label, sr });
    return f;
}

HwButton *Panel::button(P2 c, float d, const juce::String &label)
{
    auto *b = new HwButton(*this, d, (juce::uint32)(c.x * 131.0f + c.y * 17.0f));
    owned.emplace_back(b); addAndMakeVisible(b);
    b->setBounds(juce::Rectangle<float>(c.x - d * 0.5f - 10.0f, c.y - d * 0.5f - 10.0f, d + 20.0f, d + 20.0f).toNearestInt());
    juce::Rectangle<float> lr(c.x - 40, c.y + d * 0.5f + 8, 80, 16);
    prints.push_back({ label, lr, 13.5f, 2, juce::Justification::centredTop, MUTED.brighter(0.4f) });
    placed.push_back({ "button " + label, juce::Rectangle<float>(c.x - d * 0.5f - 2, c.y - d * 0.5f - 2, d + 4, d + 4) });
    placed.push_back({ "label " + label, lr });
    return b;
}

Light *Panel::light(P2 c, float r, Colour col)
{
    auto *l = new Light(col, r);
    owned.emplace_back(l); lights.push_back(l); addAndMakeVisible(l);
    float s = r * 12.0f;
    l->setBounds(juce::Rectangle<float>(c.x - s * 0.5f, c.y - s * 0.5f, s, s).toNearestInt());
    placed.push_back({ "light", juce::Rectangle<float>(c.x - r * 1.7f, c.y - r * 1.7f, r * 3.4f, r * 3.4f) });
    return l;
}

void Panel::box(const juce::String &name, juce::Rectangle<float> a)
{
    auto f = Fonts::get().heavy(19.0f);
    float tw = juce::GlyphArrangement::getStringWidth(f, name) + 18.0f;
    boxes.push_back({ name, a, { a.getX() + 10.0f, a.getY() - 11.0f, tw, 22.0f } });
}

void Panel::build()
{
    using K = Knob::Kind;
    auto print = [&](const juce::String &t, juce::Rectangle<float> r, float h, int font, Colour c, juce::Justification j = juce::Justification::centred) {
        prints.push_back({ t, r, h, font, j, c });
        placed.push_back({ "print " + t, r });
    };
    /* ------------------------------------------------------------------------------ the top --- */
    placed.push_back({ "logo", { 74, 58, 116, 116 } });
    placed.push_back({ "name", { 204, 62, 700, 88 } });
    placed.push_back({ "subtitle", { 208, 150, 700, 22 } });
    addAndMakeVisible(display);
    display.setBounds(juce::Rectangle<float>(1160, 62, 470, 86).toNearestInt());
    placed.push_back({ "display", juce::Rectangle<float>(1151, 53, 488, 104) });
    display.onClick = [this](const juce::MouseEvent &) { showPresetMenu(); };
    button({ 1250, 200 }, 26.0f, "PREV")->onPress = [this](const juce::MouseEvent &) { stepPreset(-1); };
    button({ 1340, 200 }, 26.0f, "NEXT")->onPress = [this](const juce::MouseEvent &) { stepPreset(1); };
    button({ 1430, 200 }, 26.0f, "SAVE")->onPress = [this](const juce::MouseEvent &) { savePreset(); };
    light({ 1548, 198 }, 5.0f, CYAN)->level = [this] {
        float v = proc.inLevel.load();
        return v > 0.99f ? 1.5f : juce::jlimit(0.0f, 1.0f, std::sqrt(v) * 1.6f);
    };
    light({ 1612, 198 }, 5.0f, CYAN)->level = [this] {
        float v = proc.outLevel.load();
        return v > 0.99f ? 1.5f : juce::jlimit(0.0f, 1.0f, std::sqrt(v) * 1.6f);
    };
    print("IN", { 1528, 215, 40, 16 }, 13.5f, 2, MUTED.brighter(0.4f));
    print("OUT", { 1592, 215, 40, 16 }, 13.5f, 2, MUTED.brighter(0.4f));

    /* ---------------------------------------------------------------------------- the chain --- */
    box("PRE FILTER", { PRE_X0, BOX_Y, PRE_X1 - PRE_X0, BOX_B - BOX_Y });
    knob(P_PRE_LOW, K::MAIN, { mid(PRE_X0, PRE_X1), RA }, "LOW CUT");
    knob(P_PRE_HIGH, K::MAIN, { mid(PRE_X0, PRE_X1), RB }, "HIGH CUT");
    knob(P_PREDELAY, K::SMALL, { mid(PRE_X0, PRE_X1), RC }, "PREDELAY");

    box("ROOM", { ROOM_X0, BOX_Y, ROOM_X1 - ROOM_X0, BOX_B - BOX_Y });
    knob(P_ROOM, K::BIG, { 365, RA }, "ROOM");
    knob(P_DECAY, K::BIG, { 530, RA }, "DECAY");
    knob(P_DAMP, K::MAIN, { 695, RA }, "DAMPING");
    knob(P_MOD, K::MAIN, { 365, RB }, "MODULATION");
    knob(P_SHIMMER, K::BIG, { 530, RB }, "SHIMMER");
    knob(P_SHIM_PITCH, K::MAIN, { 695, RB }, "SHIMMER\nPITCH");
    print("HOLD: THE FOOTSWITCH BELOW", { ROOM_X0 + 20, RC - 8, ROOM_X1 - ROOM_X0 - 40, 18 }, 13.0f, 2, MUTED);

    box("POST FILTER", { POST_X0, BOX_Y, POST_X1 - POST_X0, BOX_B - BOX_Y });
    knob(P_POST_LOW, K::MAIN, { mid(POST_X0, POST_X1), RA }, "LOW CUT");
    knob(P_POST_HIGH, K::MAIN, { mid(POST_X0, POST_X1), RB }, "HIGH CUT");
    print("MIDI CC 74", { POST_X0 + 10, RC - 22, POST_X1 - POST_X0 - 20, 18 }, 14.0f, 2, TEXT);
    print("MOVES THE HIGH CUT", { POST_X0 + 10, RC - 2, POST_X1 - POST_X0 - 20, 16 }, 12.0f, 2, MUTED);

    box("HARMONICS", { HARM_X0, BOX_Y, HARM_X1 - HARM_X0, BOX_B - BOX_Y });
    knob(P_HARM, K::BIG, { 1075, RA }, "HARMONICS");
    knob(P_FOCUS, K::MAIN, { 1209, RA }, "FOCUS");
    knob(P_COLOR, K::MAIN, { 1075, RB }, "COLOR");
    knob(P_RING, K::MAIN, { 1209, RB }, "RING");
    light({ mid(HARM_X0, HARM_X1), RC + 6 }, 9.0f, CYAN)->level = [this] {
        return proc.value(P_HARM) > 0.001f ? juce::jlimit(0.0f, 1.0f, 0.1f + proc.harm.load() * 1.4f) : 0.0f;
    };
    print("OVERTONES", { mid(HARM_X0, HARM_X1) - 70, RC - 36, 140, 20 }, 16.0f, 1, TEXT);

    box("COMPRESSOR", { COMP_X0, BOX_Y, COMP_X1 - COMP_X0, BOX_B - BOX_Y });
    print("GAIN REDUCTION", { mid(COMP_X0, COMP_X1) - 90, RA - 54, 180, 20 }, 16.0f, 1, TEXT);
    addAndMakeVisible(ladder);
    ladder.setBounds(juce::Rectangle<float>(mid(COMP_X0, COMP_X1) - 93, RA - 24, 186, 40).toNearestInt());
    placed.push_back({ "ladder", { mid(COMP_X0, COMP_X1) - 88, RA - 16, 176, 24 } });
    knob(P_COMP, K::MAIN, { mid(COMP_X0, COMP_X1), RB }, "COMPRESSION");
    knob(P_SPEED, K::SMALL, { mid(COMP_X0, COMP_X1), RC }, "SPEED");

    box("OUTPUT", { OUT_X0, BOX_Y, OUT_X1 - OUT_X0, BOX_B - BOX_Y });
    knob(P_MIX, K::BIG, { mid(OUT_X0, OUT_X1), RA }, "MIX");
    knob(P_OUTPUT, K::MAIN, { mid(OUT_X0, OUT_X1), RB }, "OUTPUT");
    knob(P_WIDTH, K::SMALL, { mid(OUT_X0, OUT_X1), RC }, "WIDTH");
    for (auto &e : endWords()) placed.push_back({ "end " + e.text, e.r });

    /* ------------------------------------------------------------------------ the footswitches --- */
    footSwitch(P_BYPASS, { FS_ON, FS_Y }, true, "ON", "BYPASS - THE TAIL RINGS OUT");
    footSwitch(P_HOLD, { FS_HOLD, FS_Y }, false, "HOLD", "FREEZE THE ROOM");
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
    juce::Component::SafePointer<juce::Component> open(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([this, w, open](int res) {
        if (open == nullptr) return;   /* (the window was closed while the dialog was open) */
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
    } else if (proc.value(P_BYPASS) > 0.5f) {
        l2 = "BYPASSED";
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
    if (int p = watch.poll(proc); p >= 0 && p < SR_NPARAM) touched(p);
    for (auto *c : controls) if (c->changed()) c->repaint();
    for (auto *l : lights) {
        float v = l->level ? l->level() : 0.0f;
        if (std::abs(v - l->shown) > 0.01f) { l->shown = v; l->repaint(); }
    }
    /* the ladder: up at once, down slowly (so a short reduction can be seen) */
    float gr = proc.value(P_COMP) > 0.0005f ? proc.grDb.load() : 0.0f;
    float shown = gr > ladder.gr ? gr : ladder.gr - juce::jmax(0.15f, ladder.gr * 0.08f);
    shown = juce::jmax(0.0f, shown);
    if (std::abs(shown - ladder.gr) > 0.01f) { ladder.gr = shown; ladder.repaint(); }
    updateDisplay();
}

std::vector<std::pair<juce::String, juce::Rectangle<float>>> Panel::parts() const { return placed; }

std::vector<Panel::Word> Panel::endWords()
{
    std::vector<Word> v;
    {
        P2 c(695, RB);
        const char *nm[SP_COUNT] = { "-12", "+7", "+12", "+19", "+24" };
        for (int i = 0; i < SP_COUNT; i++) {
            float a = -0.75f * PI + 1.5f * PI * (float)i / (float)(SP_COUNT - 1), rr = 31.0f + 8.0f + 21.0f;
            float dy = (i == 0 || i == SP_COUNT - 1) ? 6.0f : 0.0f;
            float dx = (i == 1 ? -6.0f : i == 3 ? 6.0f : 0.0f);      /* (the two at the sides a little further out) */
            v.push_back({ nm[i], juce::Rectangle<float>(c.x + std::sin(a) * rr - 16 + dx, c.y - std::cos(a) * rr - 7 + dy, 32, 14) });
        }
    }
    auto ends = [&](P2 c, const char *lo, const char *hi) {
        float rr = 22.0f + 6.0f + 10.0f, a0 = -0.75f * PI, a1 = 0.75f * PI;
        v.push_back({ lo, juce::Rectangle<float>(c.x + std::sin(a0) * rr - 40, c.y - std::cos(a0) * rr + 6, 46, 14) });
        v.push_back({ hi, juce::Rectangle<float>(c.x + std::sin(a1) * rr - 6, c.y - std::cos(a1) * rr + 6, 52, 14) });
    };
    ends({ mid(COMP_X0, COMP_X1), RC }, "SLOW", "FAST");
    ends({ mid(OUT_X0, OUT_X1), RC }, "MONO", "WIDE");
    ends({ mid(PRE_X0, PRE_X1), RC }, "0", "0.5 S");
    /* the ladder's numbers */
    float x0 = mid(COMP_X0, COMP_X1) - 17.0f * 4.5f;
    for (int i = 0; i < GrLadder::N; i++)
        v.push_back({ juce::String((int)GrLadder::STEPS[i]), juce::Rectangle<float>(x0 + 17.0f * (float)i - 8.5f, RA + 14, 17, 13) });
    return v;
}

/* ------------------------------------------------------------------------ the static picture --- */
void Panel::paintBackground(juce::Graphics &g)
{
    using namespace sr_art;
    auto &F = Fonts::get();
    /* the pedalboard */
    auto board = velcro(W, H, ART, 0xB0A2u);
    g.setOpacity(1.0f); g.drawImage(board, { 0, 0, (float)W, (float)H }, juce::RectanglePlacement::stretchToFit);
    /* the pedal's shadow on it: soft, down and right, away from the lamp */
    for (int i = 0; i < 16; i++) {
        float t = (float)i / 15.0f;
        g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.09f * (1.0f - t)));
        g.fillRoundedRectangle(ENC.translated(4.0f + 10.0f * t, 8.0f + 14.0f * t).expanded(2.0f + 14.0f * t), ENC_R + 14.0f * t);
    }
    /* the face: matte black powder coat over the die-cast box; fingerprints where the feet and hands go */
    {
        std::vector<sr_art::Print> pr = { { { 600 - ENC.getX(), 840 - ENC.getY() }, 11.0f, 0.4f, 31 }, { { 1236 - ENC.getX(), 980 - ENC.getY() }, 10.0f, -0.7f, 32 },
                                          { { 455 - ENC.getX(), 466 - ENC.getY() }, 9.0f, 0.9f, 33 }, { { 1612 - ENC.getX(), 470 - ENC.getY() }, 9.5f, -0.3f, 34 },
                                          { { 1300 - ENC.getX(), 248 - ENC.getY() }, 8.5f, 1.2f, 35 }, { { 905 - ENC.getX(), 626 - ENC.getY() }, 8.0f, 0.2f, 36 } };
        auto face = powderCoat((int)ENC.getWidth(), (int)ENC.getHeight(), ART, FACE, 0xB1ACu, ENC.getX(), ENC.getY(), pr, 0.45f);
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path clip; clip.addRoundedRectangle(ENC, ENC_R);
        g.reduceClipRegion(clip);
        g.setOpacity(1.0f); g.drawImage(face, ENC, juce::RectanglePlacement::stretchToFit);
        /* the die-cast edge: rounded over, lit at the top and the left, in its own shade at the bottom and the right;
           the lamp shows in it only where it faces it */
        for (int i = 0; i < (int)BEVEL; i++) {
            float t = (float)i / BEVEL, k = 1.0f - t;
            auto r = ENC.reduced((float)i + 0.5f);
            juce::ColourGradient eg(Colour::fromFloatRGBA(1, 1, 1, 0.10f * k * k), r.getX(), r.getY(), Colour::fromFloatRGBA(0, 0, 0, 0.34f * k), r.getRight(), r.getBottom(), false);
            eg.addColour(0.45, Colour::fromFloatRGBA(1, 1, 1, 0.015f * k));
            eg.addColour(0.55, Colour::fromFloatRGBA(0, 0, 0, 0.06f * k));
            g.setGradientFill(eg);
            g.drawRoundedRectangle(r, juce::jmax(4.0f, ENC_R - (float)i), 1.1f);
        }
        juce::ColourGradient spot(Colour(0x38ffffff), 260, 40, Colour(0x00ffffff), 520, 40, true);
        g.setGradientFill(spot);
        g.drawRoundedRectangle(ENC.reduced(3.0f), ENC_R - 3.0f, 2.2f);
        g.setColour(Colour(0x22ffffff)); g.drawRoundedRectangle(ENC.reduced(BEVEL + 0.5f), ENC_R - BEVEL, 0.8f);
        scratches(g, ENC.reduced(BEVEL), 0x5C7Du, Colour(0x26ffffff), Colour(0x30000000));
        /* the shoes: round each footswitch, black rubber marks and scratches in the paint where soles slid off it;
           along the front edge, heel marks and a few chips where the bare aluminium shows */
        for (float fx : { FS_ON, FS_HOLD }) {
            juce::Random r((juce::int64)(fx * 13.0f));
            for (int i = 0; i < 12; i++) {
                /* a rubber mark: a short smear, soft at its edges, darkest along its middle */
                float a = juce::MathConstants<float>::pi * (-0.15f + 1.3f * r.nextFloat()), rad = 60.0f + 70.0f * r.nextFloat();
                P2 c0(fx + std::cos(a) * rad, FS_Y + 4.0f + std::sin(a) * rad * 0.8f);
                if (c0.y < FS_LED + 76.0f) continue;                          /* (not over the print) */
                float len = 10.0f + 22.0f * r.nextFloat(), dir = a + juce::MathConstants<float>::halfPi + (r.nextFloat() - 0.5f) * 0.8f;
                float wd = 3.0f + 6.0f * r.nextFloat(), al = 0.05f + 0.07f * r.nextFloat();
                juce::Path m;
                m.startNewSubPath(c0);
                m.quadraticTo(c0 + P2(std::cos(dir) * len * 0.5f, std::sin(dir) * len * 0.5f) + P2(r.nextFloat() - 0.5f, r.nextFloat() - 0.5f) * 5.0f,
                              c0 + P2(std::cos(dir) * len, std::sin(dir) * len));
                for (int k = 3; k >= 1; k--) {
                    g.setColour(Colour(0xff030303).withAlpha(al));
                    g.strokePath(m, juce::PathStrokeType(wd * (float)k / 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }
            }
            for (int i = 0; i < 30; i++) {
                float a = juce::MathConstants<float>::pi * (-0.2f + 1.4f * r.nextFloat()), rad = 50.0f + 90.0f * r.nextFloat();
                P2 c0(fx + std::cos(a) * rad, FS_Y + std::sin(a) * rad * 0.8f);
                if (c0.y < FS_LED + 70.0f) continue;
                float dir = a + juce::MathConstants<float>::halfPi + (r.nextFloat() - 0.5f) * 0.6f, len = 4.0f + 22.0f * r.nextFloat() * r.nextFloat();
                g.setColour(Colour(0xffb8bfc2).withAlpha(0.12f + 0.25f * r.nextFloat()));
                g.drawLine(c0.x, c0.y, c0.x + std::cos(dir) * len, c0.y + std::sin(dir) * len, 0.3f + 0.4f * r.nextFloat());
                g.setColour(Colour(0x50000000));
                g.drawLine(c0.x + 0.3f, c0.y + 0.5f, c0.x + std::cos(dir) * len + 0.3f, c0.y + std::sin(dir) * len + 0.5f, 0.3f);
            }
        }
        {
            juce::Random r(0xC41Bu);
            for (int i = 0; i < 9; i++) {                                     /* chips on the front edge: bare metal */
                float x = ENC.getX() + 80.0f + r.nextFloat() * (ENC.getWidth() - 160.0f), y = ENC.getBottom() - 2.0f - r.nextFloat() * 10.0f;
                float w = 1.5f + 5.0f * r.nextFloat(), h = 1.0f + 2.5f * r.nextFloat();
                g.setColour(Colour(0xffa9adb0).withAlpha(0.55f + 0.35f * r.nextFloat())); g.fillEllipse(x, y, w, h);
                g.setColour(Colour(0x90000000)); g.fillEllipse(x + 0.6f, y + h * 0.5f, w, h * 0.6f);
            }
            for (int i = 0; i < 6; i++) {                                     /* heel marks along it */
                float x = ENC.getX() + 120.0f + r.nextFloat() * (ENC.getWidth() - 240.0f), y = ENC.getBottom() - 6.0f - r.nextFloat() * 18.0f;
                juce::Path m; m.startNewSubPath(x, y); m.quadraticTo(x + 14.0f, y - 4.0f + r.nextFloat() * 6.0f, x + 26.0f + 20.0f * r.nextFloat(), y + r.nextFloat() * 4.0f);
                g.setColour(Colour(0xff030303).withAlpha(0.25f + 0.25f * r.nextFloat()));
                g.strokePath(m, juce::PathStrokeType(1.5f + 3.0f * r.nextFloat(), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }
    }
    g.setColour(Colour(0xff000000)); g.drawRoundedRectangle(ENC.expanded(0.5f), ENC_R, 1.2f);
    auto ink = [](Colour c, float a) { return c.withMultipliedAlpha(juce::jlimit(0.0f, 1.0f, a)); };
    /* the print: the logo's cloud, the name, what it is */
    {
        auto logo = logoPrint();
        if (logo.isValid()) { g.setOpacity(0.95f); g.drawImage(logo, { 74, 58, 116, 116 }, juce::RectanglePlacement::stretchToFit); g.setOpacity(1.0f); }
        g.setFont(F.heavy(88.0f)); g.setColour(ink(TEXT, 0.97f));
        g.drawText("SCHALL", juce::Rectangle<float>(204, 62, 360, 88), juce::Justification::centredLeft);
        float w1 = juce::GlyphArrangement::getStringWidth(F.heavy(88.0f), "SCHALL");
        g.setColour(CYAN); g.drawText("&", juce::Rectangle<float>(204 + w1 + 2, 62, 80, 88), juce::Justification::centredLeft);
        float w2 = juce::GlyphArrangement::getStringWidth(F.heavy(88.0f), "&");
        g.setColour(ink(TEXT, 0.97f)); g.drawText("RAUM", juce::Rectangle<float>(204 + w1 + w2 + 4, 62, 400, 88), juce::Justification::centredLeft);
        g.setFont(F.code(16.0f)); g.setColour(CYAN.withAlpha(0.85f));
        g.drawText("STEREO REVERB // SHIMMER // HARMONICS // V" + juce::String(JucePlugin_VersionString), juce::Rectangle<float>(208, 150, 700, 22), juce::Justification::centredLeft);
    }
    /* the display's window: a black bezel set into the face */
    {
        auto r = juce::Rectangle<float>(1160, 62, 470, 86).expanded(9.0f);
        g.setColour(Colour(0x90000000)); g.fillRoundedRectangle(r.translated(1.5f, 2.5f), 6.0f);
        juce::ColourGradient bz(Colour(0xff2c2f31), r.getX(), r.getY(), Colour(0xff060707), r.getRight(), r.getBottom(), false);
        g.setGradientFill(bz); g.fillRoundedRectangle(r, 6.0f);
        g.setColour(Colour(0x40ffffff)); g.drawRoundedRectangle(r.reduced(0.6f), 6.0f, 0.8f);
        g.setFont(F.code(12.5f)); g.setColour(MUTED);
        g.drawText("PRESET - CLICK FOR THE LIST", juce::Rectangle<float>(1160, 158, 470, 14), juce::Justification::centredRight);
    }
    /* the ladder's slot */
    {
        auto r = juce::Rectangle<float>(mid(COMP_X0, COMP_X1) - 90, RA - 17, 180, 26);
        g.setColour(Colour(0xff050606)); g.fillRoundedRectangle(r, 4.0f);
        g.setColour(Colour(0x30ffffff)); g.drawRoundedRectangle(r.translated(0, 0.8f), 4.0f, 0.7f);
    }
    /* the boxes: a thin cyan frame, broken where its name is */
    for (auto &b : boxes) {
        auto a = b.area;
        g.setColour(ink(CYAN, 0.42f));
        float tx0 = b.tab.getX() - 3, tx1 = b.tab.getRight() + 3, rr = 8.0f;
        juce::Path p;
        p.startNewSubPath(tx1, a.getY());
        p.lineTo(a.getRight() - rr, a.getY()); p.quadraticTo(a.getRight(), a.getY(), a.getRight(), a.getY() + rr);
        p.lineTo(a.getRight(), a.getBottom() - rr); p.quadraticTo(a.getRight(), a.getBottom(), a.getRight() - rr, a.getBottom());
        p.lineTo(a.getX() + rr, a.getBottom()); p.quadraticTo(a.getX(), a.getBottom(), a.getX(), a.getBottom() - rr);
        p.lineTo(a.getX(), a.getY() + rr); p.quadraticTo(a.getX(), a.getY(), a.getX() + rr, a.getY());
        p.lineTo(tx0, a.getY());
        g.strokePath(p, juce::PathStrokeType(1.4f));
        g.setFont(F.heavy(19.0f)); g.setColour(CYAN);
        g.drawText(b.name, b.tab, juce::Justification::centred);
        szoom::record(b.area.expanded(6.0f), b.tab);
    }
    /* the way the sound goes: arrows between the boxes */
    {
        g.setColour(ink(CYAN, 0.8f));
        auto arrow = [&](float x0, float x1) {
            g.drawLine(x0, FLOW_Y, x1 - 7, FLOW_Y, 1.8f);
            juce::Path h; h.addTriangle(x1, FLOW_Y, x1 - 9, FLOW_Y - 5.0f, x1 - 9, FLOW_Y + 5.0f);
            g.fillPath(h);
        };
        arrow(ENC.getX() + BEVEL + 4, PRE_X0 - 3);
        arrow(PRE_X1 + 3, ROOM_X0 - 3); arrow(ROOM_X1 + 3, POST_X0 - 3); arrow(POST_X1 + 3, HARM_X0 - 3);
        arrow(HARM_X1 + 3, COMP_X0 - 3); arrow(COMP_X1 + 3, OUT_X0 - 3); arrow(OUT_X1 + 3, ENC.getRight() - BEVEL - 4);
    }
    /* the scales: ticks round each knob; the big and main knobs' ends numbered */
    for (auto &s : scales) {
        int n = s.count;
        for (int i = 0; i < n; i++) {
            float a = -0.75f * PI + 1.5f * PI * (float)i / (float)(n - 1);
            bool major = i == 0 || i == n - 1 || i == (n - 1) / 2 || (n == 21 && i % 5 == 0) || n <= 6;
            float r0 = s.r - (major ? 5.0f : 3.0f), r1 = s.r;
            g.setColour(TEXT.withAlpha(major ? 0.85f : 0.45f));
            g.drawLine(s.c.x + std::sin(a) * r0, s.c.y - std::cos(a) * r0, s.c.x + std::sin(a) * r1, s.c.y - std::cos(a) * r1, major ? 1.5f : 1.0f);
        }
        if (s.numbers) {
            g.setFont(F.code(13.0f)); g.setColour(MUTED.brighter(0.25f));
            float rr = s.r + 11.0f, a0 = -0.75f * PI, a1 = 0.75f * PI;
            g.drawText("0", juce::Rectangle<float>(s.c.x + std::sin(a0) * rr - 12, s.c.y - std::cos(a0) * rr - 4, 24, 16), juce::Justification::centred);
            g.drawText("10", juce::Rectangle<float>(s.c.x + std::sin(a1) * rr - 12, s.c.y - std::cos(a1) * rr - 4, 24, 16), juce::Justification::centred);
        }
    }
    for (auto &e : endWords()) {
        g.setFont(F.code(12.5f)); g.setColour(MUTED.brighter(0.3f));
        g.drawText(e.text, e.r, juce::Justification::centred);
    }
    for (auto &p : prints) {
        /* (the small print a size up: readable on a 1080p screen, the window at ~85 %; its box grows around its
           middle, so the print stays where it was) */
        const float h = p.h < 11.0f ? p.h * 1.35f : p.h < 14.0f ? p.h * 1.12f : p.h;
        auto r = p.r.withSizeKeepingCentre(p.r.getWidth(), p.r.getHeight() + (h - p.h) * 2.0f);
        g.setFont(p.font == 2 ? F.code(h) : p.font == 1 ? F.heavy(h) : F.label(h));
        g.setColour(p.c);
        g.drawFittedText(p.text, r.toNearestInt(), p.j, 2, 0.8f);
    }
    /* the foot of the face */
    g.setFont(F.code(12.5f)); g.setColour(MUTED);
    g.drawText("IN > PRE FILTER > ROOM > POST FILTER > HARMONICS > COMPRESSOR > OUT", juce::Rectangle<float>(ENC.getX() + 50, 972, 620, 16),
               juce::Justification::centredLeft);
    g.drawText("RIGHT CLICK ANY KNOB: MIDI LEARN", juce::Rectangle<float>(1280, 972, 300, 16), juce::Justification::centredRight);
    g.setFont(F.heavy(15.0f)); g.setColour(CYAN.withAlpha(0.8f));
    g.drawText("swtdr34mz", juce::Rectangle<float>(1590, 970, 120, 20), juce::Justification::centredRight);
}

static juce::Image *backgroundCache = nullptr;
void Panel::paint(juce::Graphics &g)
{
    if (backgroundCache == nullptr) {
        backgroundCache = new juce::Image(swtd::picture(juce::Image::RGB, (int)(W * ART), (int)(H * ART), true));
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
    help.withManual(kManual, juce::String::fromUTF8("SCHALL&RAUM"));
    addAndMakeVisible(help);
    help.place(0.6f, 0.075f, 0.014f);
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on */
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        juce::ignoreUnused(c, pt);
        swtd::Found f;
        if (auto *k = dynamic_cast<sr_ui::Control *>(&c)) { int i = k->param; if (i >= 0 && i < (int)proc.getParameters().size()) f.param = proc.param(i); }
        return f;
    });
}

SrEditor::~SrEditor() { SrProcessor::rememberScale(proc.uiScale.load()); }

void SrEditor::resized()
{
    help.place(0.6f, 0.075f, 0.014f);
    float s = (float)getWidth() / (float)sr_ui::Panel::W;
    zoom.resized();
    if (ready) proc.uiScale.store(s);
}
