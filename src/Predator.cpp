#include"Predator.h"
#include <SFML/Graphics.hpp>
#include<math.h>
#include "Herbivore.h"
#include "NeuralNetwork.h"
#include "World.h"

Predator::Predator(tp::Vector2D position, float angle) : WorldObject(position, angle){}

void Predator::update(float deltaTime, const World& world){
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
    _starvation -= 0.01f;
    if(_starvation<0){
        kill();
    }
}

void Predator::draw(sf::RenderWindow& window) {
    sf::CircleShape body(_radius);
    body.setFillColor({237, 21, 21});
    body.setOrigin(_radius, _radius);
    body.setPosition(_pos.x, _pos.y);
    window.draw(body);    
}

void Predator::turn(float angle){
    _angle += angle;
}

void Predator::move(float speed, float deltaTime){
    _speed = speed;
    _pos.x += cos(_angle) * _speed * deltaTime;
    _pos.y += sin(_angle) * _speed * deltaTime;
}

void Predator::collisionWithTheSameClass(){
    colision = true;
    _reversingTimer = 0.3;
}

void Predator::consume(float energy){
    colision = true;
    _reversingTimer = 0.3;
    _starvation += energy;
}

void Predator::kill(){
    _alive = false;
}

float Predator::getHunger() { return _starvation; }

Senses Predator::sense(const World& world) {
    return senseAll(world, _sightRadius);
}
