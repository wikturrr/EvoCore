#pragma once
#include <SFML/Graphics.hpp>
#include "World.h"

class Simulation{
private:
    const float WINDOW_WIDTH = 1280;
    const float WINDOW_HEIGHT = 720;
    World _world;
    sf::Clock clock;

public:
    void run();
    Simulation();
    ~Simulation();
};