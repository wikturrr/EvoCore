#include"Predator.h"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include<math.h>
#include "Herbivore.h"
#include "NeuralNetwork.h"
#include "World.h"

Predator::Predator(tp::Vector2D position, float angle) : WorldObject(position, angle){}

void Predator::update(float deltaTime, const World& world){
    _lifetime += deltaTime;
    if (_digestTimer > 0.f) _digestTimer -= deltaTime;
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
    _starvation -= (motion::BASE_DRAIN + motion::MOVE_DRAIN * effort) * deltaTime;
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

// ile sekund drapieżnik trawi po zjedzeniu ofiary (ogranicza tempo polowania)
constexpr float DIGEST_TIME = 6.f;

void Predator::consume(float energy){
    _digestTimer = DIGEST_TIME;
    colision = true;
    _reversingTimer = 0.3;
    _starvation += energy;
}

void Predator::kill(){
    _alive = false;
}

float Predator::getHunger() { return _starvation; }

Senses Predator::sense(const World& world) {
    Senses s = senseAll(world, _sightRadius);
    s.ownEnergy = std::clamp(_starvation / motion::ENERGY_SENSE_MAX, 0.0f, 1.0f);
    s.ownSpeed  = _speed / _maxSpeed;
    return s;
}
