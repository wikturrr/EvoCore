// #pragma once
// #include "WorldObject.h"
// #include<iostream>

// namespace sf{
//     class RenderWindow;
// }

// class Test : public WorldObject{
// private:
//     float _sight;
//     float _speed = 200;
//     float _maxSpeed = 200.;
//     float _reversingTimer = 0.;
//     bool colision = false;
    
// public:
//     Test(tp::Vector2D position, float angle);
    
//     void collisionDetected() override;
//     void update(float deltaTime) override;
//     void draw(sf::RenderWindow& window) override;
//     void turn(float angle);
//     void move(float speed, float deltaTime);

//     bool colisionStatus() const override { return colision; }
// };