#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "World.h"

class Simulation{
private:
    World _world;
    sf::Clock clock;

    // sterowanie z GUI
    int _speed = 1;              // ile kroków symulacji na klatkę
    bool _trainingMode = false;  // bez rysowania, tyle kroków ile się zmieści w klatce
    bool _paused = false;
    int _foodCount = 15;
    int _stepsLastFrame = 0;
    std::string _status;         // ostatni komunikat (zapis/wczytanie/reset)
    unsigned long long _selectedId = 0; // kliknięta kropka do podglądu mózgu (0 = brak)

    void save();
    void load();
    void reset(bool keepBrains);
    void drawGui();
    void drawPlots();
    void drawBrainPreview();
    void selectAt(float x, float y);
    void drawSelectionOverlay(sf::RenderWindow& window);

public:
    void run();
    Simulation();
    ~Simulation();
};
