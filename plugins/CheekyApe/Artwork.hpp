/*
 * Cheeky Ape - pedal artwork, drawn with cairo.
 *
 * Shared by the scalable plugin UI (UICheekyApe.cpp) and by the modgui
 * renderer (tools/render_modgui.cpp), so the desktop GUI and the modgui
 * look the same. Everything is drawn in a fixed design space of W x H
 * units; callers scale the cairo context.
 *
 * Our own trade dress: a deep jungle-green folded-steel box, cream
 * silkscreen, banana-yellow accents, a cheeky ape badge and four black
 * knobs. The original's graphics are not reproduced.
 *
 * Copyright (C) 2026 Dataforte
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <cairo.h>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "BrandPath.hpp"
#include "MakerPath.hpp"

namespace ck_art {

constexpr double W = 320.0;
constexpr double H = 540.0;

// ---- palette ---------------------------------------------------------
struct RGB { double r, g, b; };
constexpr RGB kBodyTop     { 0.145, 0.365, 0.225 };   // jungle green, lit
constexpr RGB kBodyBottom  { 0.065, 0.190, 0.115 };
constexpr RGB kInk         { 0.965, 0.910, 0.765 };   // cream print
constexpr RGB kSoft        { 0.700, 0.760, 0.650 };
constexpr RGB kBanana      { 0.965, 0.780, 0.250 };
constexpr RGB kBrown       { 0.220, 0.130, 0.075 };
constexpr RGB kTan         { 0.760, 0.610, 0.420 };
constexpr RGB kDarkGreen   { 0.040, 0.120, 0.070 };

// ---- control layout --------------------------------------------------
enum Kind { kKnob, kToggle, kFootswitch };

struct Control {
    int    param;      // DPF parameter index
    Kind   kind;
    double x, y;       // centre
    double r;          // hit radius (knobs)
    double w, h;       // hit box (toggles, footswitch), centred on x, y
    double min, max;
};

// parameter indices (mirrors DistrhoPluginInfo.h)
enum { P_LEVEL, P_LOW, P_HIGH, P_GAIN, P_OUTPUT, P_BYPASS, P_COUNT };

// Positions are snapped so that every modgui element (centre minus half
// its film box) lands on a whole CSS pixel (1.25 design units).
constexpr double KNOB_Y = 195.0, KNOB_R = 25.0;
constexpr double KX[4] = { 46.25, 121.25, 196.25, 271.25 };
constexpr double SW_X = 160.0, SW_Y = 292.5;
constexpr double LED_X = 282.5, LED_Y = 55.0;
constexpr double FOOT_X = 160.0, FOOT_Y = 455.0, FOOT_W = 150.0, FOOT_H = 100.0;

constexpr Control kControls[] = {
    { P_LEVEL,  kKnob,       KX[0], KNOB_Y, KNOB_R, 0, 0, 0, 10 },
    { P_LOW,    kKnob,       KX[1], KNOB_Y, KNOB_R, 0, 0, 0, 10 },
    { P_HIGH,   kKnob,       KX[2], KNOB_Y, KNOB_R, 0, 0, 0, 10 },
    { P_GAIN,   kKnob,       KX[3], KNOB_Y, KNOB_R, 0, 0, 0, 10 },
    { P_OUTPUT, kToggle,     SW_X,  SW_Y,   0,      56, 20, 0, 1 },
    { P_BYPASS, kFootswitch, FOOT_X, FOOT_Y, 0, FOOT_W, FOOT_H, 0, 1 },
};
constexpr int kNumControls = sizeof(kControls) / sizeof(kControls[0]);

struct State {
    float value[P_COUNT] = { 5.0f, 5.0f, 5.0f, 5.0f, 0.0f, 0.0f };
};

enum { kLayerBody = 1, kLayerControls = 2 };
constexpr unsigned kLayerAll = kLayerBody | kLayerControls;

// ---- helpers ---------------------------------------------------------
inline void set(cairo_t* cr, const RGB& c, double a = 1.0)
{
    cairo_set_source_rgba(cr, c.r, c.g, c.b, a);
}

inline void rounded_rect(cairo_t* cr, double x, double y, double w, double h,
                         double rtl, double rtr, double rbr, double rbl)
{
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - rtr, y + rtr, rtr, -M_PI / 2, 0);
    cairo_arc(cr, x + w - rbr, y + h - rbr, rbr, 0, M_PI / 2);
    cairo_arc(cr, x + rbl, y + h - rbl, rbl, M_PI / 2, M_PI);
    cairo_arc(cr, x + rtl, y + rtl, rtl, M_PI, 3 * M_PI / 2);
    cairo_close_path(cr);
}

inline void ellipse(cairo_t* cr, double cx, double cy, double rx, double ry)
{
    cairo_save(cr);
    cairo_translate(cr, cx, cy);
    cairo_scale(cr, rx, ry);
    cairo_arc(cr, 0, 0, 1, 0, 2 * M_PI);
    cairo_restore(cr);
}

enum Align { kLeft, kCenter, kRight };

inline void text(cairo_t* cr, const char* s, double x, double y, double size,
                 const RGB& c, Align align = kCenter, bool bold = true,
                 const char* family = "DejaVu Sans Condensed", double maxw = 0.0)
{
    cairo_save(cr);
    cairo_select_font_face(cr, family, CAIRO_FONT_SLANT_NORMAL,
                           bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, size);
    cairo_text_extents_t e;
    cairo_text_extents(cr, s, &e);
    double sx = 1.0;
    if (maxw > 0.0 && e.x_advance > maxw)
        sx = maxw / e.x_advance;
    const double w = e.x_advance * sx;
    double x0 = x;
    if (align == kCenter) x0 = x - w / 2;
    else if (align == kRight) x0 = x - w;
    cairo_translate(cr, x0, y);
    cairo_scale(cr, sx, 1.0);
    cairo_move_to(cr, 0, 0);
    set(cr, c);
    cairo_show_text(cr, s);
    cairo_restore(cr);
    cairo_new_path(cr);
}

inline void spaced(cairo_t* cr, const char* s, double x, double y, double size,
                   double tracking, const RGB& c)
{
    cairo_save(cr);
    cairo_select_font_face(cr, "DejaVu Sans Condensed", CAIRO_FONT_SLANT_NORMAL,
                           CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, size);
    cairo_text_extents_t e;
    cairo_text_extents(cr, s, &e);
    const double total = e.x_advance + tracking * (std::strlen(s) - 1);
    double cx = x - total / 2;
    set(cr, c);
    for (const char* p = s; *p; ++p) {
        char b[2] = { *p, 0 };
        cairo_text_extents(cr, b, &e);
        cairo_move_to(cr, cx, y);
        cairo_show_text(cr, b);
        cx += e.x_advance + tracking;
    }
    cairo_restore(cr);
    cairo_new_path(cr);
}

inline double knob_angle(double norm)
{
    const double deg = -150.0 + 300.0 * norm;
    return (deg - 90.0) * M_PI / 180.0;
}

// ---- parts -----------------------------------------------------------
inline void screw(cairo_t* cr, double x, double y, double r)
{
    cairo_new_path(cr);
    cairo_pattern_t* g = cairo_pattern_create_radial(x - r * 0.4, y - r * 0.4, r * 0.1, x, y, r);
    cairo_pattern_add_color_stop_rgb(g, 0, 0.82, 0.84, 0.78);
    cairo_pattern_add_color_stop_rgb(g, 1, 0.28, 0.30, 0.26);
    cairo_arc(cr, x, y, r, 0, 2 * M_PI);
    cairo_set_source(cr, g);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(g);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
    cairo_set_line_width(cr, 0.6);
    cairo_stroke(cr);
    cairo_set_source_rgba(cr, 0.05, 0.08, 0.05, 0.8);
    cairo_set_line_width(cr, r * 0.30);
    cairo_move_to(cr, x - r * 0.6, y - r * 0.15);
    cairo_line_to(cr, x + r * 0.6, y + r * 0.15);
    cairo_move_to(cr, x - r * 0.15, y + r * 0.6);
    cairo_line_to(cr, x + r * 0.15, y - r * 0.6);
    cairo_stroke(cr);
}

// Our own cheeky ape badge: a brown face with a tan muzzle, cream eyes
// and a lopsided smirk. The ring and the banana are the maker's marks.
inline void ape_face(cairo_t* cr, double cx, double cy, double r)
{
    // banana-yellow ring
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r + 2.6, 0, 2 * M_PI);
    cairo_set_line_width(cr, 2.2);
    set(cr, kBanana, 0.95);
    cairo_stroke(cr);

    // ears
    for (int s = -1; s <= 1; s += 2) {
        cairo_new_path(cr);
        cairo_arc(cr, cx + s * r * 0.80, cy - r * 0.02, r * 0.34, 0, 2 * M_PI);
        cairo_pattern_t* eg = cairo_pattern_create_radial(
            cx + s * r * 0.80 - r * 0.08, cy - r * 0.10, r * 0.05,
            cx + s * r * 0.80, cy, r * 0.36);
        cairo_pattern_add_color_stop_rgb(eg, 0, 0.42, 0.27, 0.16);
        cairo_pattern_add_color_stop_rgb(eg, 1, 0.16, 0.09, 0.05);
        cairo_set_source(cr, eg);
        cairo_fill(cr);
        cairo_pattern_destroy(eg);
    }

    // head
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * M_PI);
    cairo_pattern_t* hg = cairo_pattern_create_radial(
        cx - r * 0.25, cy - r * 0.28, r * 0.10, cx, cy, r * 1.15);
    cairo_pattern_add_color_stop_rgb(hg, 0, 0.46, 0.30, 0.18);
    cairo_pattern_add_color_stop_rgb(hg, 1, 0.17, 0.10, 0.055);
    cairo_set_source(cr, hg);
    cairo_fill(cr);
    cairo_pattern_destroy(hg);

    // muzzle
    cairo_new_path(cr);
    ellipse(cr, cx, cy + r * 0.30, r * 0.62, r * 0.40);
    cairo_pattern_t* mg = cairo_pattern_create_radial(
        cx, cy + r * 0.18, r * 0.05, cx, cy + r * 0.30, r * 0.62);
    cairo_pattern_add_color_stop_rgb(mg, 0, 0.86, 0.72, 0.52);
    cairo_pattern_add_color_stop_rgb(mg, 1, 0.64, 0.48, 0.30);
    cairo_set_source(cr, mg);
    cairo_fill(cr);
    cairo_pattern_destroy(mg);

    // eye whites and pupils (looking slightly to the side)
    for (int s = -1; s <= 1; s += 2) {
        cairo_new_path(cr);
        ellipse(cr, cx + s * r * 0.32, cy - r * 0.16, r * 0.20, r * 0.23);
        set(cr, kInk);
        cairo_fill(cr);
        cairo_new_path(cr);
        ellipse(cr, cx + s * r * 0.27, cy - r * 0.13, r * 0.090, r * 0.115);
        set(cr, kBrown);
        cairo_fill(cr);
        cairo_new_path(cr);
        cairo_arc(cr, cx + s * r * 0.24, cy - r * 0.17, r * 0.032, 0, 2 * M_PI);
        set(cr, kInk);
        cairo_fill(cr);
    }

    // brows
    cairo_set_line_width(cr, r * 0.10);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    set(cr, kBrown, 0.95);
    cairo_new_path(cr);
    cairo_arc(cr, cx - r * 0.32, cy - r * 0.40, r * 0.24, 3.35, 5.95);
    cairo_stroke(cr);
    cairo_new_path(cr);
    cairo_arc(cr, cx + r * 0.32, cy - r * 0.40, r * 0.24, 3.48, 6.08);
    cairo_stroke(cr);

    // nostrils
    for (int s = -1; s <= 1; s += 2) {
        cairo_new_path(cr);
        ellipse(cr, cx + s * r * 0.15, cy + r * 0.25, r * 0.055, r * 0.038);
        set(cr, kBrown);
        cairo_fill(cr);
    }

    // lopsided smirk
    cairo_set_line_width(cr, r * 0.075);
    cairo_new_path(cr);
    cairo_arc(cr, cx + r * 0.02, cy + r * 0.40, r * 0.34, 0.28, 2.62);
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);

    // hair tufts
    cairo_set_line_width(cr, r * 0.075);
    set(cr, kBrown);
    for (int i = -1; i <= 1; ++i) {
        cairo_new_path(cr);
        cairo_arc(cr, cx + i * r * 0.20, cy - r * 0.92, r * 0.16, 3.55, 5.85);
        cairo_stroke(cr);
    }
}

// A small banana beside the badge, our visual pun on the pedal's name.
inline void banana(cairo_t* cr, double x, double y, double s)
{
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, -0.42);
    cairo_scale(cr, s, s);

    // crescent body: outer curve bulges down, inner curve back
    cairo_new_path(cr);
    cairo_move_to(cr, -0.58, -0.10);
    cairo_curve_to(cr, -0.18, 0.34, 0.28, 0.34, 0.62, -0.08);
    cairo_curve_to(cr, 0.24, 0.10, -0.18, 0.10, -0.58, -0.10);
    cairo_close_path(cr);
    cairo_pattern_t* bg = cairo_pattern_create_linear(-0.5, 0.0, 0.6, 0.2);
    cairo_pattern_add_color_stop_rgb(bg, 0, 0.99, 0.86, 0.35);
    cairo_pattern_add_color_stop_rgb(bg, 1, 0.84, 0.60, 0.10);
    cairo_set_source(cr, bg);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(bg);
    cairo_set_source_rgba(cr, 0.42, 0.28, 0.04, 0.75);
    cairo_set_line_width(cr, 0.035);
    cairo_stroke(cr);

    // stem and tip
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, 0.07);
    cairo_set_source_rgb(cr, 0.28, 0.20, 0.06);
    cairo_new_path(cr);
    cairo_move_to(cr, -0.58, -0.10);
    cairo_line_to(cr, -0.68, -0.20);
    cairo_stroke(cr);
    cairo_set_line_width(cr, 0.05);
    cairo_set_source_rgba(cr, 0.35, 0.22, 0.04, 0.9);
    cairo_new_path(cr);
    cairo_move_to(cr, 0.62, -0.08);
    cairo_line_to(cr, 0.68, -0.14);
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
    cairo_restore(cr);
    cairo_new_path(cr);
}

// Static knob shadow, drawn in the body layer so the modgui and the
// cairo render downsample exactly the same soft gradient.
inline void knob_shadow(cairo_t* cr, double cx, double cy, double r)
{
    cairo_new_path(cr);
    cairo_pattern_t* sh = cairo_pattern_create_radial(
        cx + r * 0.12, cy + r * 0.18, r * 0.80, cx + r * 0.12, cy + r * 0.18, r * 1.35);
    cairo_pattern_add_color_stop_rgba(sh, 0, 0, 0, 0, 0.42);
    cairo_pattern_add_color_stop_rgba(sh, 1, 0, 0, 0, 0.0);
    cairo_arc(cr, cx + r * 0.12, cy + r * 0.18, r * 1.35, 0, 2 * M_PI);
    cairo_set_source(cr, sh);
    cairo_fill(cr);
    cairo_pattern_destroy(sh);
}

// Black knob with a cream pointer and a banana dot.
inline void knob(cairo_t* cr, double cx, double cy, double r, double norm)
{
    const double a = knob_angle(norm);


    // dark base ring
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * M_PI);
    cairo_pattern_t* bg = cairo_pattern_create_radial(
        cx - r * 0.35, cy - r * 0.40, r * 0.10, cx, cy, r);
    cairo_pattern_add_color_stop_rgb(bg, 0, 0.30, 0.32, 0.29);
    cairo_pattern_add_color_stop_rgb(bg, 1, 0.055, 0.060, 0.050);
    cairo_set_source(cr, bg);
    cairo_fill(cr);
    cairo_pattern_destroy(bg);

    // body
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r * 0.90, 0, 2 * M_PI);
    cairo_pattern_t* kg = cairo_pattern_create_radial(
        cx - r * 0.30, cy - r * 0.36, r * 0.10, cx, cy, r * 0.95);
    cairo_pattern_add_color_stop_rgb(kg, 0, 0.22, 0.23, 0.21);
    cairo_pattern_add_color_stop_rgb(kg, 1, 0.035, 0.038, 0.032);
    cairo_set_source(cr, kg);
    cairo_fill(cr);
    cairo_pattern_destroy(kg);

    // top face
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r * 0.74, 0, 2 * M_PI);
    set(cr, { 0.075, 0.080, 0.068 });
    cairo_fill(cr);

    // cream pointer
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, r * 0.12);
    set(cr, kInk);
    cairo_new_path(cr);
    cairo_move_to(cr, cx + std::cos(a) * r * 0.18, cy + std::sin(a) * r * 0.18);
    cairo_line_to(cr, cx + std::cos(a) * r * 0.60, cy + std::sin(a) * r * 0.60);
    cairo_stroke(cr);

    // banana dot at the tip
    cairo_new_path(cr);
    cairo_arc(cr, cx + std::cos(a) * r * 0.62, cy + std::sin(a) * r * 0.62, r * 0.085, 0, 2 * M_PI);
    set(cr, kBanana);
    cairo_fill(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
    cairo_new_path(cr);
}

// 2-position horizontal slide switch: 0 = AMP (left), 1 = MIXER (right).
inline void slide_switch(cairo_t* cr, double cx, double cy, int pos)
{
    // slot
    cairo_new_path(cr);
    rounded_rect(cr, cx - 27, cy - 8, 54, 16, 8, 8, 8, 8);
    cairo_pattern_t* sg = cairo_pattern_create_linear(0, cy - 8, 0, cy + 8);
    cairo_pattern_add_color_stop_rgb(sg, 0, 0.035, 0.045, 0.035);
    cairo_pattern_add_color_stop_rgb(sg, 1, 0.11, 0.13, 0.10);
    cairo_set_source(cr, sg);
    cairo_fill(cr);
    cairo_pattern_destroy(sg);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.7);
    cairo_set_line_width(cr, 0.8);
    cairo_stroke(cr);

    // slider
    const double sx = cx + (pos ? 14.0 : -14.0);
    cairo_new_path(cr);
    rounded_rect(cr, sx - 11, cy - 6, 22, 12, 4, 4, 4, 4);
    cairo_pattern_t* kg = cairo_pattern_create_linear(0, cy - 6, 0, cy + 6);
    cairo_pattern_add_color_stop_rgb(kg, 0, 0.88, 0.84, 0.72);
    cairo_pattern_add_color_stop_rgb(kg, 1, 0.52, 0.49, 0.40);
    cairo_set_source(cr, kg);
    cairo_fill(cr);
    cairo_pattern_destroy(kg);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
    cairo_set_line_width(cr, 0.6);
    cairo_stroke(cr);
    cairo_new_path(cr);
}

inline void led(cairo_t* cr, double cx, double cy, bool on)
{
    // bezel
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, 8.5, 0, 2 * M_PI);
    cairo_pattern_t* bg = cairo_pattern_create_radial(cx - 2, cy - 2, 1, cx, cy, 8.5);
    cairo_pattern_add_color_stop_rgb(bg, 0, 0.85, 0.86, 0.80);
    cairo_pattern_add_color_stop_rgb(bg, 1, 0.28, 0.30, 0.26);
    cairo_set_source(cr, bg);
    cairo_fill(cr);
    cairo_pattern_destroy(bg);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.6);
    cairo_set_line_width(cr, 0.7);
    cairo_stroke(cr);

    // dome
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, 6.2, 0, 2 * M_PI);
    cairo_pattern_t* lg = cairo_pattern_create_radial(cx - 2, cy - 2.5, 0.8, cx, cy, 6.2);
    if (on) {
        cairo_pattern_add_color_stop_rgb(lg, 0, 0.90, 1.0, 1.0);
        cairo_pattern_add_color_stop_rgb(lg, 0.45, 0.30, 0.92, 1.0);
        cairo_pattern_add_color_stop_rgb(lg, 1, 0.02, 0.35, 0.55);
    } else {
        cairo_pattern_add_color_stop_rgb(lg, 0, 0.18, 0.30, 0.30);
        cairo_pattern_add_color_stop_rgb(lg, 1, 0.03, 0.10, 0.12);
    }
    cairo_set_source(cr, lg);
    cairo_fill(cr);
    cairo_pattern_destroy(lg);
    cairo_new_path(cr);
}

inline void footswitch(cairo_t* cr, double cx, double cy, double w, double h)
{
    // cream washer ring
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, 48.0, 0, 2 * M_PI);
    cairo_pattern_t* wg = cairo_pattern_create_radial(cx - 12, cy - 14, 3, cx, cy, 48);
    cairo_pattern_add_color_stop_rgb(wg, 0, 0.93, 0.88, 0.75);
    cairo_pattern_add_color_stop_rgb(wg, 1, 0.55, 0.50, 0.38);
    cairo_set_source(cr, wg);
    cairo_fill(cr);
    cairo_pattern_destroy(wg);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    // chrome dome
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, 43, 0, 2 * M_PI);
    cairo_pattern_t* cg = cairo_pattern_create_radial(cx - 14, cy - 17, 3, cx, cy, 43);
    cairo_pattern_add_color_stop_rgb(cg, 0, 0.90, 0.92, 0.88);
    cairo_pattern_add_color_stop_rgb(cg, 0.45, 0.55, 0.57, 0.52);
    cairo_pattern_add_color_stop_rgb(cg, 1, 0.16, 0.18, 0.15);
    cairo_set_source(cr, cg);
    cairo_fill(cr);
    cairo_pattern_destroy(cg);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.65);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    // engraved cross
    cairo_set_line_width(cr, 1.4);
    cairo_set_source_rgba(cr, 0.12, 0.14, 0.11, 0.55);
    cairo_new_path(cr);
    cairo_move_to(cr, cx - 15, cy);
    cairo_line_to(cr, cx + 15, cy);
    cairo_move_to(cr, cx, cy - 15);
    cairo_line_to(cr, cx, cy + 15);
    cairo_stroke(cr);
    cairo_new_path(cr);
}

// knob tick ring: 11 marks from 7 o'clock to 5 o'clock
inline void ticks(cairo_t* cr, double cx, double cy, double r)
{
    for (int i = 0; i <= 10; ++i) {
        const double a = knob_angle(i / 10.0);
        const double r0 = r + 6.0, r1 = r + 9.0;
        cairo_set_line_width(cr, 1.1);
        set(cr, kInk, i == 5 ? 0.80 : 0.45);
        cairo_new_path(cr);
        cairo_move_to(cr, cx + std::cos(a) * r0, cy + std::sin(a) * r0);
        cairo_line_to(cr, cx + std::cos(a) * r1, cy + std::sin(a) * r1);
        cairo_stroke(cr);
    }
    cairo_new_path(cr);
}

inline cairo_pattern_t* body_gradient()
{
    cairo_pattern_t* g = cairo_pattern_create_linear(0, 0, 0, H);
    cairo_pattern_add_color_stop_rgb(g, 0, kBodyTop.r, kBodyTop.g, kBodyTop.b);
    cairo_pattern_add_color_stop_rgb(g, 1, kBodyBottom.r, kBodyBottom.g, kBodyBottom.b);
    return g;
}

inline void body(cairo_t* cr)
{
    // enclosure
    cairo_new_path(cr);
    rounded_rect(cr, 0, 0, W, H, 18, 18, 18, 18);
    cairo_pattern_t* g = body_gradient();
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);

    // subtle vertical sheen
    cairo_new_path(cr);
    rounded_rect(cr, 3, 3, W - 6, H - 6, 16, 16, 16, 16);
    cairo_pattern_t* sg = cairo_pattern_create_linear(0, 0, W, H);
    cairo_pattern_add_color_stop_rgba(sg, 0, 1, 1, 1, 0.06);
    cairo_pattern_add_color_stop_rgba(sg, 0.55, 1, 1, 1, 0.0);
    cairo_pattern_add_color_stop_rgba(sg, 1, 0, 0, 0, 0.10);
    cairo_set_source(cr, sg);
    cairo_fill(cr);
    cairo_pattern_destroy(sg);

    // cream border
    cairo_new_path(cr);
    rounded_rect(cr, 5.5, 5.5, W - 11, H - 11, 14, 14, 14, 14);
    cairo_set_line_width(cr, 1.1);
    set(cr, kInk, 0.40);
    cairo_stroke(cr);
    cairo_new_path(cr);

    // screws
    screw(cr, 14, 14, 4.2);
    screw(cr, W - 14, 14, 4.2);
    screw(cr, 14, H - 14, 4.2);
    screw(cr, W - 14, H - 14, 4.2);

    // badge, banana, LED bezel is part of the led() strip
    ape_face(cr, 50, 55, 25);
    banana(cr, 96, 58, 24);

    // name
    set(cr, kDarkGreen, 0.75);
    ck_brand::draw(cr, 161, 105, 24);
    set(cr, kInk);
    ck_brand::draw(cr, 160, 104, 24);

    // subtitle
    spaced(cr, "TUBE OVERDRIVE", 160, 120, 8.0, 2.0, kSoft);

    // knob labels and ticks
    const char* names[4] = { "LEVEL", "LOW", "HIGH", "GAIN" };
    for (int i = 0; i < 4; ++i) {
        knob_shadow(cr, KX[i], KNOB_Y, KNOB_R);
        ticks(cr, KX[i], KNOB_Y, KNOB_R);
        text(cr, names[i], KX[i], 160.0, 10.5, kInk, kCenter, true,
             "DejaVu Sans Condensed", 64.0);
    }

    // output switch legend
    text(cr, "OUTPUT", SW_X, SW_Y - 19.0, 8.5, kSoft, kCenter, true,
         "DejaVu Sans Condensed");
    text(cr, "AMP", SW_X - 42.0, SW_Y + 3.0, 8.0, kInk, kRight, true,
         "DejaVu Sans Condensed");
    text(cr, "MIXER", SW_X + 42.0, SW_Y + 3.0, 8.0, kInk, kLeft, true,
         "DejaVu Sans Condensed");

    // maker line
    set(cr, kSoft);
    ck_maker::draw(cr, 160, 350, 16);

    // footswitch
    footswitch(cr, FOOT_X, FOOT_Y, FOOT_W, FOOT_H);
}

inline void draw(cairo_t* cr, const State& s, unsigned layers = kLayerAll)
{
    if (layers & kLayerBody)
        body(cr);

    if (layers & kLayerControls) {
        for (int i = 0; i < 4; ++i)
            knob(cr, KX[i], KNOB_Y, KNOB_R, s.value[P_LEVEL + i] / 10.0f);
        slide_switch(cr, SW_X, SW_Y, s.value[P_OUTPUT] > 0.5f ? 1 : 0);
        led(cr, LED_X, LED_Y, s.value[P_BYPASS] < 0.5f);
    }
}

} // namespace ck_art
