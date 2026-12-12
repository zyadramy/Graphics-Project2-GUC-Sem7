#pragma once
// The 4 view buttons at the bottom (VW1). Active = amber, pressed = flash, hover = lighter border.
// el size bey-kbar w yes8ar m3 el window; law el 4 mesh rakbeen yeb2o 2 rows.
// Uses Project 1's Button for the rect/label/click test, but draws it here since it has more states.

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "Button.h"
#include "Hud.h"

struct ViewButtons {
    std::array<Button, 4> buttons{{{0, 0, 0, 0, "TOP"}, {0, 0, 0, 0, "FRONT"}, {0, 0, 0, 0, "SIDE"}, {0, 0, 0, 0, "PERSPECTIVE"}}};
    static constexpr char keys[4] = {'T', 'F', 'G', 'P'};
    float dot = 3.0f;
    float captionY = 0.0f;
    float reserved = 0.0f; // pixels used at the bottom by buttons + caption

    // every frame (window can be resized)
    void layout(int width, int height)
    {
        // 3px per dot at 720p, min 2
        dot = std::clamp(std::round(3.0f * std::min(width / 1280.0f, height / 720.0f)), 2.0f, 8.0f);
        // margin 4 + key cap 9 + 5 + "PERSPECTIVE" 65 + 5 = 88 dots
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

    int at(float x, float y) const
    {
        for (int i = 0; i < 4; ++i)
            if (buttons[i].contains(x, y))
                return i;
        return -1;
    }

    void draw(Hud& hud, int active, int hovered, const bool flashing[4]) const
    {
        const glm::vec4 amber(0.93f, 0.66f, 0.30f, 1.0f);
        for (int i = 0; i < 4; ++i)
        {
            const Button& b = buttons[i];
            const bool on = (i == active);

            glm::vec4 face = on ? glm::vec4(0.26f, 0.15f, 0.05f, 0.90f) : glm::vec4(0.06f, 0.06f, 0.07f, 0.80f);
            if (flashing[i])
                face = glm::vec4(0.48f, 0.32f, 0.12f, 0.95f);
            const glm::vec4 edge = on ? amber : (i == hovered ? glm::vec4(0.62f, 0.60f, 0.58f, 1.0f) : glm::vec4(0.32f, 0.31f, 0.33f, 1.0f));
            hud.rect(b.x, b.y, b.w, b.h, face);
            hud.frame(b.x, b.y, b.w, b.h, on ? dot : std::round(dot * 2.0f / 3.0f), edge);

            // key cap
            const float kx = b.x + 4 * dot, ky = b.y + 3 * dot;
            hud.rect(kx, ky, 9 * dot, 11 * dot, on ? amber : glm::vec4(0.18f, 0.18f, 0.20f, 1.0f));
            hud.text(std::string(1, keys[i]), kx + 2 * dot, ky + 2 * dot, dot,
                     on ? glm::vec4(0.10f, 0.06f, 0.02f, 1.0f) : glm::vec4(0.85f, 0.85f, 0.87f, 1.0f));

            // label centred in the rest of the button
            const float labelX = std::round(b.x + 18 * dot + (65 * dot - Hud::textWidth(b.label, dot)) * 0.5f);
            hud.text(b.label, labelX, b.y + 5 * dot, dot,
                     on ? glm::vec4(1.0f, 0.93f, 0.80f, 1.0f) : glm::vec4(0.80f, 0.79f, 0.78f, 1.0f));
        }
    }

    // text line right above the buttons
    void caption(Hud& hud, int width, const std::string& s) const
    {
        const float textW = Hud::textWidth(s, dot);
        const float x = std::round((width - textW) * 0.5f);
        hud.rect(x - 3 * dot, captionY - 2 * dot, textW + 6 * dot, 11 * dot, glm::vec4(0.0f, 0.0f, 0.0f, 0.6f));
        hud.text(s, x, captionY, dot, glm::vec4(0.93f, 0.66f, 0.30f, 1.0f));
    }
};
