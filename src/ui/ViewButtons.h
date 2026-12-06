#pragma once
// [VW1] The four view buttons at the bottom of the window, always on screen: Top, Front, Side and
// Perspective, each with its key (T, F, G, P) in a small key cap. The active one is lit in candle amber,
// a pressed one flashes and the one under the mouse gets a lighter edge. They're sized from the window,
// so the text stays readable: one row when it fits, two rows in a narrow window.
// Each one is a Project 1 Button (Button.h) for its rectangle, its label and the click test (Picking.h).
// Its look is drawn here, because it has more states than Button::draw.

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "Button.h"
#include "Hud.h"

struct ViewButtons {
    std::array<Button, 4> buttons{{{0, 0, 0, 0, "TOP"}, {0, 0, 0, 0, "FRONT"}, {0, 0, 0, 0, "SIDE"}, {0, 0, 0, 0, "PERSPECTIVE"}}};
    static constexpr char keys[4] = {'T', 'F', 'G', 'P'};
    float dot = 3.0f;      // one font dot, in pixels
    float captionY = 0.0f; // the top of the caption line just above the buttons
    float reserved = 0.0f; // the height at the bottom of the window taken by the buttons and the caption

    // Places the buttons in a framebuffer `width` x `height` pixels. Call it every frame, since the
    // window can be resized.
    void layout(int width, int height)
    {
        // 3 pixels per dot at 1280 x 720, more in bigger windows, never less than 2 (10 x 14-pixel letters)
        dot = std::clamp(std::round(3.0f * std::min(width / 1280.0f, height / 720.0f)), 2.0f, 8.0f);
        // One button: a 4-dot margin, the 9-dot key cap, 5 dots, room for "PERSPECTIVE" (65 dots), 5 dots.
        const float w = 88 * dot, h = 17 * dot, gap = 5 * dot, margin = 6 * dot;
        const int perRow = (4 * w + 3 * gap <= width - 2 * margin) ? 4 : 2;
        const int rows = 4 / perRow;
        const float rowWidth = perRow * w + (perRow - 1) * gap;
        const float left = std::round((width - rowWidth) * 0.5f);
        const float top = height - margin - rows * h - (rows - 1) * gap;
        for (int i = 0; i < 4; ++i)
        {
            Button& b = buttons[i];
            b.x = left + (i % perRow) * (w + gap);
            b.y = top + (i / perRow) * (h + gap);
            b.w = w;
            b.h = h;
        }
        captionY = top - gap - 7 * dot;
        reserved = height - captionY + gap;
    }

    // The button at (x, y) in framebuffer pixels, or -1 if there's none.
    int at(float x, float y) const
    {
        for (int i = 0; i < 4; ++i)
            if (buttons[i].contains(x, y))
                return i;
        return -1;
    }

    // `active` is lit, `hovered` is under the mouse (-1 for none), `flashing[i]` was pressed just now.
    void draw(Hud& hud, int active, int hovered, const bool flashing[4]) const
    {
        const glm::vec4 amber(0.93f, 0.66f, 0.30f, 1.0f);
        for (int i = 0; i < 4; ++i)
        {
            const Button& b = buttons[i];
            const bool on = (i == active);

            // The see-through face, then its edge (thicker when active).
            glm::vec4 face = on ? glm::vec4(0.26f, 0.15f, 0.05f, 0.90f) : glm::vec4(0.06f, 0.06f, 0.07f, 0.80f);
            if (flashing[i])
                face = glm::vec4(0.48f, 0.32f, 0.12f, 0.95f);
            const glm::vec4 edge = on ? amber : (i == hovered ? glm::vec4(0.62f, 0.60f, 0.58f, 1.0f) : glm::vec4(0.32f, 0.31f, 0.33f, 1.0f));
            hud.rect(b.x, b.y, b.w, b.h, face);
            hud.frame(b.x, b.y, b.w, b.h, on ? dot : std::round(dot * 2.0f / 3.0f), edge);

            // The key cap with the key's letter.
            const float kx = b.x + 4 * dot, ky = b.y + 3 * dot;
            hud.rect(kx, ky, 9 * dot, 11 * dot, on ? amber : glm::vec4(0.18f, 0.18f, 0.20f, 1.0f));
            hud.text(std::string(1, keys[i]), kx + 2 * dot, ky + 2 * dot, dot,
                     on ? glm::vec4(0.10f, 0.06f, 0.02f, 1.0f) : glm::vec4(0.85f, 0.85f, 0.87f, 1.0f));

            // The label, centred in the space right of the key cap.
            const float labelX = std::round(b.x + 18 * dot + (65 * dot - Hud::textWidth(b.label, dot)) * 0.5f);
            hud.text(b.label, labelX, b.y + 5 * dot, dot,
                     on ? glm::vec4(1.0f, 0.93f, 0.80f, 1.0f) : glm::vec4(0.80f, 0.79f, 0.78f, 1.0f));
        }
    }

    // One line of text centred just above the buttons, on a dark strip.
    void caption(Hud& hud, int width, const std::string& s) const
    {
        const float textW = Hud::textWidth(s, dot);
        const float x = std::round((width - textW) * 0.5f);
        hud.rect(x - 3 * dot, captionY - 2 * dot, textW + 6 * dot, 11 * dot, glm::vec4(0.0f, 0.0f, 0.0f, 0.6f));
        hud.text(s, x, captionY, dot, glm::vec4(0.93f, 0.66f, 0.30f, 1.0f));
    }
};
