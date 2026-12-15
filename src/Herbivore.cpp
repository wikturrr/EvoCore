#include"Herbivore.h"
#include <SFML/Graphics.hpp>
#include "Food.h"
#include <cmath>
#include "NeuralNetwork.h"
#include "World.h"

Herbivore::Herbivore(tp::Vector2D position, float angle) : WorldObject(position, angle){}


void Herbivore::update(float deltaTime, const World& world){
    _lifetime += deltaTime;
    float currentSpeed = _maxSpeed;
    if (_reversingTimer > 0.0f) {
        currentSpeed = -_maxSpeed * 0.5f; 
        _reversingTimer -= deltaTime;
    }else if(colision) {
        colision=false;
        turn(0.785);
    }else{
        Senses s = sense(world);
        float turnDecision = _brain.feedForward(s.toInputs());

        // np. max skręt o 2 radiany na sekundę:
        turn(turnDecision * 2.0f * deltaTime);
    }
    move(currentSpeed,deltaTime);
    turn(0);
    starvation -= 0.01f;
    if(starvation<0){
        kill();
    }
}

void Herbivore::draw(sf::RenderWindow& window) {
    sf::CircleShape body(_radius);
    body.setFillColor({67, 115, 73});
    body.setOrigin(_radius, _radius);
    body.setPosition(_pos.x, _pos.y);
    window.draw(body);    
}

void Herbivore::turn(float angle){
    _angle += angle;
}

void Herbivore::move(float speed, float deltaTime){
    _speed = speed;
    _pos.x += cos(_angle) * _speed * deltaTime;
    _pos.y += sin(_angle) * _speed * deltaTime;
}

void Herbivore::collisionWithTheSameClass(){
    colision = true;
    _reversingTimer = 0.3;
}

void Herbivore::consume(float energy){
    colision = true;
    _reversingTimer = 0.3;
    starvation += energy;
}

void Herbivore::kill(){
    _alive = false;
}

float Herbivore::getHunger() { return starvation; }

Senses Herbivore::sense(const World& world) {
    return senseAll(world, _sightRadius);
}
