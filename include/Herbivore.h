#pragma once
#include "WorldObject.h"
#include <vector>
#include "NeuralNetwork.h"

namespace sf{
    class RenderWindow;
}

class Food;
class World;

class Herbivore : public WorldObject{
private:
    float _sight;
    float _speed = 0;          // aktualna prędkość (decyduje mózg)
    float _maxSpeed = 200.;
    float _reversingTimer = 0.;
    float starvation = 9.f;
    bool colision = false;
    bool _alive = true;
    float _sightRadius = 250.0f;
    float _lifetime = 0.0f;
    int _generation = 0; // 0 = losowy mózg, dziecko = rodzic + 1
    
    char _info = 'H';

    NeuralNetwork _brain;

    // ostatnie zmysły i decyzje mózgu (do podglądu w GUI)
    Senses _lastSenses;
    std::vector<float> _lastHidden = std::vector<float>(NeuralNetwork::hiddenCount, 0.f);
    std::vector<float> _lastDecision = std::vector<float>(NeuralNetwork::outputCount, 0.f);
public:
    Herbivore(tp::Vector2D position, float angle);
    
    void update(float deltaTime, const World& world) override;   
    void collisionWithTheSameClass() override;
    void draw(sf::RenderWindow& window) override;
    void turn(float angle);
    void move(float speed, float deltaTime);
    void kill() override; 
    void consume(float energy) override;
    float getHunger() override; 

    bool colisionStatus() const override { return colision; }

    char getClass() const override { return _info;}
    bool isAlive() override { return _alive; }


    Senses sense(const World& world);
    float getLifetime() const { return _lifetime; }
    float getSpeed() const { return _speed; }
    float getMaxSpeed() const { return _maxSpeed; }
    float getSightRadius() const { return _sightRadius; }
    const Senses& lastSenses() const { return _lastSenses; }
    const std::vector<float>& lastHidden() const { return _lastHidden; }
    const std::vector<float>& lastDecision() const { return _lastDecision; }
    int getGeneration() const { return _generation; }
    void setGeneration(int g) { _generation = g; }
    void setHunger(float h) { starvation = h; }

    NeuralNetwork& getBrain() { return _brain; }
    const NeuralNetwork& getBrain() const { return _brain; }
    void setBrain(const NeuralNetwork& brain) { _brain = brain; }
};