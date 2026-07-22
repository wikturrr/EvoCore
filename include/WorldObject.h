#pragma once
#include "Types.h"

namespace sf{
    class RenderWindow;
}

class WorldObject{
private:
    tp::Vector2D _vec;
    float _radius = 5.;
public:
    WorldObject(tp::Vector2D position, float radius);
    virtual ~WorldObject();
    virtual void update(float deltaTime) = 0;
    virtual void draw(sf::RenderWindow& window) = 0;
};