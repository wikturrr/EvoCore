// #include"Test.h"
// #include <SFML/Graphics.hpp>
// #include<math.h>

// Test::Test(tp::Vector2D position, float angle) : WorldObject(position, angle){}

// void Test::update(float deltaTime){
//     float currentSpeed = _maxSpeed;
//     if (_reversingTimer > 0.0f) {
//         currentSpeed = -_maxSpeed * 0.5f; 
//         _reversingTimer -= deltaTime;
//         std::cout<<"Trwa cofanie po kolizji\n";
//     }else if(colision) {
//         colision=false;
//         turn(0.785);
//     }else{
//         //miejsce na ML
//     }
//     move(currentSpeed,deltaTime);
//     turn(0);
    
//     // _pos.x+= deltaTime*100;
//     // _pos.y+= deltaTime*100;

//     //std::cout<<colision<<std::endl;
//     //std::cout<<"X: "<<get_position_x()<<" Y: "<<get_position_y()<<std::endl;
//     // std::cout<<"Speed: "<<_speed<<std::endl;
//     //std::cout<<"currentSpeed: "<<currentSpeed<<std::endl;
//     //std::cout<<"_reversingTimer: "<<_reversingTimer<<std::endl;
// }

// void Test::draw(sf::RenderWindow& window) {
//     sf::CircleShape body(_radius);
//     body.setFillColor(sf::Color::Green);
//     body.setOrigin(_radius, _radius);
//     body.setPosition(_pos.x, _pos.y);
//     window.draw(body);    
// }

// void Test::turn(float angle){
//     //std::cout<<_angle<<std::endl;
//     _angle += angle;
// }

// void Test::move(float speed, float deltaTime){
//     _speed = speed;
//     _pos.x += cos(_angle) * _speed * deltaTime;
//     _pos.y += sin(_angle) * _speed * deltaTime;
// }

// void Test::collisionDetected(){
//     colision = true;
//     _reversingTimer = 0.3;
//     //_angle = 3.14;
// }
