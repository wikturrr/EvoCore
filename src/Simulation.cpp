#include "Simulation.h"

Simulation::Simulation() = default;
Simulation::~Simulation() = default;


void Simulation::run(){
    //// Create the main window
    sf::RenderWindow window(sf::VideoMode(WINDOW_HEIGHT,WINDOW_WIDTH), "SFML window");

    
    // Lock FPS limit to 60
    window.setFramerateLimit(60);

    // Start the game loop
    while(window.isOpen()){
        //  Process events
        sf::Event event;
        while(window.pollEvent(event)){
            //Close window: X button
            if(event.type == sf::Event::Closed){
                window.close();
            }
        }
    }
}