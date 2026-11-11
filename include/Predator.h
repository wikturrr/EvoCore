#pragma once
#include "WorldObject.h"

namespace sf{
    class RenderWindow;
}
class World;

class Predator : public WorldObject{
private:
    float _sight;
    float _speed = 200;
    float _maxSpeed = 200.;
    float _reversingTimer = 0.;
    float _starvation = 9.f;
    bool colision = false;
    bool _alive = true;
    
    char _info = 'P';
public:
    Predator(tp::Vector2D position, float angle);
    
    void collisionWithTheSameClass() override;
    void consume() override;
    void update(float deltaTime, const World& world) override;   

    void draw(sf::RenderWindow& window) override;
    void turn(float angle);
    void move(float speed, float deltaTime);
    void kill() override; 
    float getHunger() override; 

    bool colisionStatus() const override { return colision; }

    char getClass()  const override { return _info;}
    bool isAlive() override { return _alive; }

};