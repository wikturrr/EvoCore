#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "World.h"

class Simulation{
private:
    World _world;
    sf::Clock clock;

    int _speed = 1;      
    bool _trainingMode = false; 
    bool _paused = false;
    int _foodCount = 15;
    int _stepsLastFrame = 0;
    std::string _status;

    void save();
    void load();
    void reset(bool keepBrains);
    void drawGui();

public:
    void run();
    Simulation();
    ~Simulation();
};
