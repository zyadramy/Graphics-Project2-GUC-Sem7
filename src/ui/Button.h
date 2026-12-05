#pragma once
// [MN4] A menu button: a labelled box that lights up under the mouse. The menus (MN1-MN3) ask
// contains() whether a click landed on it. Header-only on purpose: no CMakeLists.txt change is needed.

#include <string>
#include "../engine/Font.h"
#include "../engine/Picking.h"

struct Button {
    float x, y, w, h; //top-left corner wel size, in screen pixels
    std::string label;

    bool contains(float point_x, float point_y) const { return pointInRect(point_x, point_y, x, y, w, h); }

    // drawRect(x, y, w, h, r, g, b) hya function el rectangle men main.cpp
    template <typename DrawRectFn>
    void draw(bool hovered, DrawRectFn&& drawRect) const {
        // Outline (cyan w at5an ta7t el mouse), w ba3den el face, w ba3den el label fel nos
        const float edge = hovered ? 3.0f : 2.0f;
        if (hovered)
            drawRect(x - edge, y - edge, w + 2 * edge, h + 2 * edge, 0.31f, 0.82f, 0.91f);
        else
            drawRect(x - edge, y - edge, w + 2 * edge, h + 2 * edge, 0.30f, 0.33f, 0.42f);
        drawRect(x, y, w, h, hovered ? 0.13f : 0.08f, hovered ? 0.20f : 0.10f, hovered ? 0.30f : 0.18f);

        const float pixel = 3.0f;
        const float textX = x + (w - Font::textWidth(label, pixel)) * 0.5f;
        const float textY = y + (h - Font::GlyphH * pixel) * 0.5f;
        Font::drawText(drawRect, label, textX, textY, pixel, 0.91f, 0.93f, 0.95f);
    }
};
