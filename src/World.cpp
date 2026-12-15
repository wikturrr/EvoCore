#include "World.h"
#include "WorldObject.h"
#include<iostream>
#include<algorithm>
#include "Herbivore.h"
#include "Predator.h"
#include "Food.h"
#include "NeuralNetwork.h"

constexpr float MUTATION_RATE = 0.1f;
constexpr float MUTATION_STRENGTH = 0.2f;

World::World() =default;
World::World(float width, float height) : w_width(width), w_height(height),
    _gen(std::random_device{}()), 
    _distX(0.0f, w_width), 
    _distY(0.0f, w_height), 
    _angle(0.0f, 6.28318f){}

World::~World() =default;

void World::update(float deltaTime){
    for(auto& a : _obj){
        a->update(deltaTime, *this);
        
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
                        
                        //Zderzenia się ze sobą tych samych obiektów
                        if(a->getClass() == b->getClass()){
                            a->collisionWithTheSameClass();
                            b->collisionWithTheSameClass();
                            if(a->getHunger() > 4.5f && b->getHunger() > 4.5f){
                                createNewObject(a->getClass(), *a);
                            }
                        }

                        //Zderzenia się ze sobą drapieżnik i roślinożerca
                        if((a->getClass() == 'P' && b->getClass() == 'H') || (a->getClass() == 'H' && b->getClass() == 'P')){
                            if(a->getClass() == 'H'){
                                a->kill();
                                b->consume();
                            }else{
                                b->kill();
                                a->consume();
                            }
                        }
                        
                        //Zderzenia roślinożerca i jedzenie
                        if((a->getClass() == 'H' && b->getClass() == 'F') || (a->getClass() == 'F' && b->getClass() == 'H')){
                            if(a->getClass() == 'H'){
                                a->consume();
                                b->respawn(_distX(_gen), _distY(_gen));
                            }else{
                                b->consume();
                                a->respawn(_distX(_gen), _distY(_gen));
                            }
                        }
                    }
                }else{
                    continue;
                }
            }
        }
    }


    for (auto& newObj : _toAdd) {
        _obj.push_back(std::move(newObj));
    }
    _toAdd.clear();

    _obj.erase(std::remove_if(_obj.begin(), _obj.end(),
        [](const std::unique_ptr<WorldObject>& ptr){
            return !ptr->isAlive();
        }), _obj.end());

}

void World::draw(sf::RenderWindow& window){
    for(auto& a : _obj){
        a->draw(window);
    }
}

void World::add(std::unique_ptr<WorldObject> obj){
    _obj.push_back(std::move(obj));
}

void World::spawnElements(size_t herb_num, size_t pred_num, size_t food_num){
    for(size_t i = 0; i<herb_num; i++){
        float x = _distX(_gen);
        float y = _distY(_gen);
        float a = _angle(_gen);
        
        add(std::make_unique<Herbivore>(tp::Vector2D(x,y), a));
    }

    for(size_t i = 0; i<pred_num; i++){
        float x = _distX(_gen);
        float y = _distY(_gen);
        float a = _angle(_gen);
        
        add(std::make_unique<Predator>(tp::Vector2D(x,y), a));
    }

    for(size_t i = 0; i<food_num; i++){
        float x = _distX(_gen);
        float y = _distY(_gen);
        float a = _angle(_gen);
        
        add(std::make_unique<Food>(tp::Vector2D(x,y), a));
    }
}

void World::createNewObject(char type, WorldObject& parent){

    const tp::Vector2D position(parent.get_position_x(), parent.get_position_y());
    switch (type) {
        case 'H': {
            auto child = std::make_unique<Herbivore>(position, parent.get_radius());
            //dziecko dziedziczy mózg rodzica
            NeuralNetwork brain = static_cast<Herbivore&>(parent).getBrain();
            brain.mutate(MUTATION_RATE, MUTATION_STRENGTH);
            child->setBrain(brain);
            _toAdd.push_back(std::move(child));
            break;
        }
        case 'P': {
            auto child = std::make_unique<Predator>(position, parent.get_radius());
            NeuralNetwork brain = static_cast<Predator&>(parent).getBrain();
            brain.mutate(MUTATION_RATE, MUTATION_STRENGTH);
            child->setBrain(brain);
            _toAdd.push_back(std::move(child));
            break;
        }
        case 'F':
            break;
    }
}