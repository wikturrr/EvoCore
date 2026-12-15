#pragma once
#include "Types.h"

class World;

namespace sf{
    class RenderWindow;
}

class WorldObject{
protected:
    tp::Vector2D _pos;
    float _radius = 5.; //wielkosc elementu 
    float _angle =0;
    float _respawnTime = 0.;

    Perception senseNearest(const World& world, char cls, float sightRadius) const;
    Senses senseAll(const World& world, float sightRadius) const;

public:
    WorldObject(tp::Vector2D position, float angle);
    virtual ~WorldObject();
    virtual void update(float deltaTime, const World& world) = 0;
    virtual void draw(sf::RenderWindow& window) = 0;
    virtual void collisionWithTheSameClass() = 0;
    virtual void consume() = 0;
    virtual void kill() = 0;
    virtual float getHunger() = 0;

    void respawn(float x, float y) {
        set_position_x(x);
        set_position_y(y);
        _respawnTime = 5.;
    }

    float get_position_x() const { return _pos.x; }
    float get_position_y() const { return _pos.y; }
    float get_radius() const { return _radius; }
    virtual bool isAlive() = 0;

    void set_position_x(float a)  { _pos.x = a; }
    void set_position_y(float a)  { _pos.y = a; }

    virtual bool colisionStatus() const = 0;

    virtual char getClass() const = 0;

    tp::Vector2D& getVector() {return _pos; }
};