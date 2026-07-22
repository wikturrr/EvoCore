#pragma once

namespace tp{
    struct Vector2D{
        float x = 0; float y = 0;
        Vector2D(float p_x, float p_y) : x(p_x), y(p_y){}
        Vector2D() = default;
    };
}