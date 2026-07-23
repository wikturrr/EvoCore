#pragma once
#include "WorldObject.h"
#include<iostream>

namespace sf{
    class RenderWindow;
}

class Test : public WorldObject{
private:
    float _speed = 0;
    float _angle =0;
public:
    Test(tp::Vector2D position, float sight);

    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) override;
    void turn(float angle);
    void move(float speed, float deltaTime);
};