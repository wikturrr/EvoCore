#pragma once
#include "WorldObject.h"

namespace sf{
    class RenderWindow;
}

class Herbivore : public WorldObject{
private:
    float _sight;
    float _speed = 200;
    float _maxSpeed = 200.;
    float _reversingTimer = 0.;
    bool colision = false;
    
    char _info = 'P';
public:
    Herbivore(tp::Vector2D position, float angle);
    
    void collisionDetected() override;
    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) override;
    void turn(float angle);
    void move(float speed, float deltaTime);

    bool colisionStatus() const override { return colision; }

    char getClass() const { return _info;}

};