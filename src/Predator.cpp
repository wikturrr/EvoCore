#include"Predator.h"
#include <SFML/Graphics.hpp>
#include<math.h>
#include "Herbivore.h"
#include "NeuralNetwork.h"
#include "World.h"

constexpr float PI = 3.14159265358979323846f;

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
        float turnDecision = _brain.feedForward(s.normalizedAngle, s.normalizedDist);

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

void Predator::consume(){
    colision = true;
    _reversingTimer = 0.3;
    _starvation += 3.f;
}

void Predator::kill(){
    _alive = false;
}

float Predator::getHunger() { return _starvation; }

Senses Predator::sense(const World& world) {
    Senses s;
    float minDistSq = _sightRadius * _sightRadius;
    const WorldObject* closest = nullptr;

    for (const auto& obj : world.getObjects()) {
        if (obj->getClass() == 'F') {
            float dx = obj->get_position_x() - _pos.x;
            float dy = obj->get_position_y() - _pos.y;
            float distSq = dx * dx + dy * dy;

            if (distSq < minDistSq) {
                minDistSq = distSq;
                closest = obj.get();
            }
        }
    }

    if (closest) {
        float dx = closest->get_position_x() - _pos.x;
        float dy = closest->get_position_y() - _pos.y;
        float targetAngle = std::atan2(dy, dx);
        float deltaAngle = targetAngle - _angle;

        while (deltaAngle >  PI) deltaAngle -= 2.0f * PI;
        while (deltaAngle < -PI) deltaAngle += 2.0f * PI;

        s.normalizedDist = std::sqrt(minDistSq) / _sightRadius;
        s.normalizedAngle = deltaAngle / PI;
    }

    return s;
}