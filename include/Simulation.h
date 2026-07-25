#pragma once
#include <SFML/Graphics.hpp>
#include "World.h"
#include<random>

class Simulation{
private:
    World _world;
    sf::Clock clock;
    std::mt19937 _gen;
    std::uniform_real_distribution<float> _distX;
    std::uniform_real_distribution<float> _distY;
    std::uniform_real_distribution<float> _angle;
public:
    void run();
    Simulation();
    ~Simulation();
    void spawnElements(size_t herbivore);
};