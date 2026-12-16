#include"Herbivore.h"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include "Food.h"
#include <cmath>
#include "NeuralNetwork.h"
#include "World.h"

Herbivore::Herbivore(tp::Vector2D position, float angle) : WorldObject(position, angle){}


void Herbivore::update(float deltaTime, const World& world){
    _lifetime += deltaTime;
    if (_reversingTimer > 0.0f) {
        _speed = -_maxSpeed * 0.5f;
        _reversingTimer -= deltaTime;
    }else if(colision) {
        colision=false;
        turn(0.785);
    }else{
        Senses s = sense(world);
        std::vector<float> decision = _brain.feedForward(s.toInputs(), &_lastHidden);
        _lastSenses = s;
        _lastDecision = decision;

        // wyjście 0: skręt, max MAX_TURN_RATE rad/s
        turn(decision[0] * motion::MAX_TURN_RATE * deltaTime);

        // wyjście 1: docelowa prędkość od 0 (stój) do _maxSpeed;
        // dojście do niej ograniczone przyspieszeniem (płynne hamowanie/rozpędzanie)
        float targetSpeed = (decision[1] + 1.0f) * 0.5f * _maxSpeed;
        float maxChange = motion::ACCELERATION * deltaTime;
        _speed += std::clamp(targetSpeed - _speed, -maxChange, maxChange);
    }
    move(_speed, deltaTime);
    turn(0);

    // im szybciej jedzie, tym szybciej głodnieje (przy pełnej prędkości 0.6/s jak dotąd)
    float effort = std::abs(_speed) / _maxSpeed;
    starvation -= (motion::BASE_DRAIN + motion::MOVE_DRAIN * effort) * deltaTime;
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
    Senses s = senseAll(world, _sightRadius);
    s.ownEnergy = std::clamp(starvation / motion::ENERGY_SENSE_MAX, 0.0f, 1.0f);
    s.ownSpeed  = _speed / _maxSpeed;
    return s;
}
