#include"Test.h"
#include <SFML/Graphics.hpp>
#include<math.h>

Test::Test(tp::Vector2D position, float sight) : WorldObject(position, sight){}

void Test::update(float deltaTime){
    move(200,deltaTime);
    turn(0);
    
    // _pos.x+= deltaTime*100;
    // _pos.y+= deltaTime*100;

    //std::cout<<"X: "<<get_position_x()<<" Y: "<<get_position_y()<<std::endl;
}

void Test::draw(sf::RenderWindow& window) {
    sf::CircleShape body(_radius);
    body.setFillColor(sf::Color::Green);
    body.setPosition(_pos.x, _pos.y);
    window.draw(body);    
}

void Test::turn(float angle){
    _angle += angle;
}

void Test::move(float speed, float deltaTime){
    _pos.x += cos(_angle) * speed * deltaTime;
    _pos.y += sin(_angle) * speed * deltaTime;
}
