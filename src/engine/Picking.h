#pragma once

// is point (point_x, point_y) inside the rectangle elly 3and (x, y) w 7agmo (w, h)?
// used for buttons, cards and anything clickable

inline bool pointInRect(float point_x, float point_y, float x, float y, float w, float h)
{
    return (point_x >= x && point_x <= x + w && point_y >= y && point_y <= y + h);
}
