#pragma once
#include <SFML/Graphics.hpp>
#include "World.h"

class Simulation{
private:
    const float WINDOW_HEIGHT = 1280;
    const float WINDOW_WIDTH = 720;
    World _world;

public:
    void run();
    Simulation();
    ~Simulation();
};