#pragma once
#include <SFML/Graphics.hpp>
#include "World.h"

class Simulation{
private:
    World _world;
    sf::Clock clock;

    
public:
    void run();
    Simulation();
    ~Simulation();
};