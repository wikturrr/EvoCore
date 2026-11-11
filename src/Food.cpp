#include"Food.h"
#include <SFML/Graphics.hpp>
#include<math.h>

Food::Food(tp::Vector2D position, float angle) : WorldObject(position, angle){}

void Food::update(float deltaTime, const World& world){
     if (_respawnTime > 0.0f) {
        _respawnTime -= deltaTime;
    }
}

void Food::draw(sf::RenderWindow& window) {
    sf::CircleShape body(_radius);
    body.setFillColor({247, 235, 72});
    body.setOrigin(_radius, _radius);
    body.setPosition(_pos.x, _pos.y);
    window.draw(body);    
}

void Food::collisionWithTheSameClass(){
    colision = true;
}

void Food::consume(){
    colision = true;
}

void Food::kill(){
    _alive = false;
}

float Food::getHunger() { return 0.f; }


