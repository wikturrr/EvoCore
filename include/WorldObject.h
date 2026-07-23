#pragma once
#include "Types.h"

namespace sf{
    class RenderWindow;
}

class WorldObject{
protected:
    tp::Vector2D _pos;
    float _radius = 5.; //wielkosc elementu 
    float _sight;

public:
    WorldObject(tp::Vector2D position, float sight);
    virtual ~WorldObject();
    virtual void update(float deltaTime) = 0;
    virtual void draw(sf::RenderWindow& window) = 0;

    float get_position_x(){ return _pos.x; }
    float get_position_y(){ return _pos.y; }
    float get_radius(){ return _radius; }

    void set_position_x(float a) { _pos.x = a; }
    void set_position_y(float a) { _pos.y = a; }
};