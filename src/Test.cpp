#include"Test.h"
#include <SFML/Graphics.hpp>
//#include<iostream>

Test::Test(tp::Vector2D position, float sight) : WorldObject(position, sight){}

void Test::update(float deltaTime){
    _pos.x+= deltaTime*100;
    _pos.y+= deltaTime*100;
    std::cout<<"X: "<<get_position_x()<<" Y: "<<get_position_y()<<std::endl;
}

void Test::draw(sf::RenderWindow& window) {
    sf::CircleShape body(_radius);
    body.setFillColor(sf::Color::Green);
    body.setPosition(_pos.x, _pos.y);
    window.draw(body);    
}