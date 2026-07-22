#pragma once
#include "WorldObject.h"
#include<iostream>

namespace sf{
    class RenderWindow;
}

class Test : public WorldObject{
private:
public:
    Test(tp::Vector2D position, float sight);

    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) override;

    
};