#pragma once
#include "WorldObject.h"

namespace sf{
    class RenderWindow;
}

class World;

class Food : public WorldObject{
private:
    bool colision = false;
    bool _alive = true;
    char _info = 'F';
public:
    Food(tp::Vector2D position, float angle);
    
    void collisionWithTheSameClass() override;
    void update(float deltaTime, const World& world) override;   
    void draw(sf::RenderWindow& window) override;
    void kill() override ; 
    bool colisionStatus() const override { return colision; }
    void consume(float energy) override;
    float getHunger() override; 
    
    char getClass() const override{ return _info;}
    bool isAlive() override { return _alive; }

};