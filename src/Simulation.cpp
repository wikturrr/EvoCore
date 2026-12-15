#include "Simulation.h"
//#include "Test.h"

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720


Simulation::Simulation() : _world(WINDOW_WIDTH, WINDOW_HEIGHT){}

Simulation::~Simulation() = default;


void Simulation::run(){
    //// Create the main window
    sf::RenderWindow window(sf::VideoMode(WINDOW_WIDTH,WINDOW_HEIGHT), "SFML window");
    
    //test 22.07.2026 19:45
    // auto t1 = std::make_unique<Test>(tp::Vector2D(600,600), 3.14);
    // auto t2 = std::make_unique<Test>(tp::Vector2D(600,600), 0);
    // auto t3 = std::make_unique<Test>(tp::Vector2D(600,600), 1.57);
    // _world.add(std::move(t1));
    // _world.add(std::move(t2));
    // _world.add(std::move(t3));

    _world.spawnElements(30,8,40); //herb, pred, food


    // Lock FPS limit to 60
    window.setFramerateLimit(60);

    // Start the game loop
    while(window.isOpen()){
        //  Process events
        sf::Event event;
        float deltaTime = clock.restart().asSeconds();
        while(window.pollEvent(event)){
            //Close window: X button
            if(event.type == sf::Event::Closed){
                window.close();
            }
        }
        window.clear({230, 160, 99});
        _world.update(deltaTime);
        _world.draw(window);
        window.display();
    }
}