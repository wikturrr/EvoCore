#include "World.h"
#include "WorldObject.h"

World::World() =default;
World::~World() =default;

void World::update(float deltaTime){
    for(auto& a : _obj){
        a->update(deltaTime);
    }
}

void World::draw(sf::RenderWindow& window){
    for(auto& a : _obj){
        a->draw(window);
    }
}

void World::add(std::unique_ptr<WorldObject> obj){
    _obj.push_back(std::move(obj));
}

