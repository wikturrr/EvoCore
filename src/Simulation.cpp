#include "Simulation.h"
//#include "Test.h"
#include "Herbivore.h"
#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720


Simulation::Simulation() : _world(WINDOW_WIDTH, WINDOW_HEIGHT), 
    _gen(std::random_device{}()), 
    _distX(0.0f, WINDOW_WIDTH), 
    _distY(0.0f, WINDOW_HEIGHT), 
    _angle(0.0f, 6.28318f){}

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

    spawnElements(30);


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

void Simulation::spawnElements(size_t herb_num){
    for(size_t i = 0; i<herb_num; i++){
        float x = _distX(_gen);
        float y = _distY(_gen);
        float a = _angle(_gen);
        
        _world.add(std::make_unique<Herbivore>(tp::Vector2D(x,y), a));
    }
}