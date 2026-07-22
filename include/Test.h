#pragma once
#include "WorldObject.h"
#include<iostream>

class Test : public WorldObject{
private:
public:
    void update(float deltaTime) override{
        std::cout<<"Test update";
    }
    void draw(sf::RenderWindow& window) override{
        std::cout<<"Test draw";
    }
};