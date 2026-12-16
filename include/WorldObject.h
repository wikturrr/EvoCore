#pragma once
#include "Types.h"

class World;

// Ruch i energia (wspólne dla roślinożerców i drapieżników)
namespace motion {
    constexpr float MAX_TURN_RATE = 5.0f;   // rad/s przy pełnym skręcie (wcześniej 2)
    constexpr float ACCELERATION  = 400.f;  // px/s^2 - jak szybko zmienia się prędkość
    constexpr float BASE_DRAIN    = 0.3f;   // zapas/s zużywany zawsze (także w miejscu)
    constexpr float MOVE_DRAIN    = 0.3f;   // dodatkowo zapas/s przy pełnej prędkości
    constexpr float ENERGY_SENSE_MAX = 10.f; // zapas odpowiadający zmysłowi "najedzony" = 1 (próg podziału)
}

namespace sf{
    class RenderWindow;
}

class WorldObject{
protected:
    tp::Vector2D _pos;
    float _radius = 4.; //wielkosc elementu 
    float _angle =0;
    float _respawnTime = 0.;
    unsigned long long _id; // unikalny numer (do zaznaczania kropki w GUI)

    // najbliższy żywy obiekt każdej klasy (F, H, P) w promieniu widzenia (bez siebie)
    Senses senseAll(const World& world, float sightRadius) const;

public:
    WorldObject(tp::Vector2D position, float angle);
    virtual ~WorldObject();
    virtual void update(float deltaTime, const World& world) = 0;
    virtual void draw(sf::RenderWindow& window) = 0;
    virtual void collisionWithTheSameClass() = 0;
    virtual void consume(float energy) = 0; // zjedzenie czegoś: +energy do zapasu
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
    float getAngle() const { return _angle; }
    unsigned long long getId() const { return _id; }
    virtual bool isAlive() = 0;

    void set_position_x(float a)  { _pos.x = a; }
    void set_position_y(float a)  { _pos.y = a; }

    virtual bool colisionStatus() const = 0;

    virtual char getClass() const = 0;

    tp::Vector2D& getVector() {return _pos; }
};