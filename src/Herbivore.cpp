#include"Herbivore.h"
#include <SFML/Graphics.hpp>
#include<math.h>

Herbivore::Herbivore(tp::Vector2D position, float angle) : WorldObject(position, angle){}

void Herbivore::update(float deltaTime){
    float currentSpeed = _maxSpeed;
    if (_reversingTimer > 0.0f) {
        currentSpeed = -_maxSpeed * 0.5f; 
        _reversingTimer -= deltaTime;
    }else if(colision) {
        colision=false;
        turn(0.785);
    }else{
        //miejsce na ML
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

void Herbivore::consume(){
    colision = true;
    _reversingTimer = 0.3;
    starvation += 3.f;
}

void Herbivore::kill(){
    _alive = false;
}

float Herbivore::getHunger() { return starvation; }
