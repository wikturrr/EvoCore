#include "World.h"
#include "WorldObject.h"
#include<iostream>

World::World() =default;
World::World(float width, float height) : w_width(width), w_height(height){}
World::~World() =default;

void World::update(float deltaTime){
    for(auto& a : _obj){
        a->update(deltaTime);
        
        //Sprawdzanie lewej granicy
        if (a->get_position_x() - a->get_radius() < 0) {
            a->set_position_x(w_width - a->get_radius());
        }
        //Sprawdzanie prawej granicy
        else if (a->get_position_x() + a->get_radius() > w_width) {
            a->set_position_x(a->get_radius());
        }

        //Sprawdzanie górnej granicy
        if (a->get_position_y() - a->get_radius() < 0) {
            a->set_position_y(w_height - a->get_radius());
        }

        //Sprawdzanie dolnej granicy
        else if (a->get_position_y() + a->get_radius() > w_height) {
            a->set_position_y(a->get_radius());
        }
        
        for(size_t i = 0; i<_obj.size(); i++){
            for(size_t j = i+1; j<_obj.size(); j++){
                auto& b = _obj[j];
                if(a != b && !a->colisionStatus() && !b->colisionStatus()){
                    //Zdeżenia się ze sobą obiektów
                    if(a->getVector().distance(b->getVector()) <= a->get_radius() + b->get_radius() + 1){
                        a->collisionDetected();
                        b->collisionDetected();
                    }
                }else{
                    continue;
                }
            }
        }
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

