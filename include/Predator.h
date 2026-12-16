#pragma once
#include "WorldObject.h"
#include <vector>
#include "NeuralNetwork.h"

namespace sf{
    class RenderWindow;
}
class World;
class Herbivore;

class Predator : public WorldObject{
private:
    float _sight;
    float _speed = 0;          // aktualna prędkość (decyduje mózg)
    float _maxSpeed = 150.;   // wolniejszy od roślinożercy (200) - uciekająca ofiara ma szansę
    float _digestTimer = 0.f; // po zjedzeniu przez chwilę nie może jeść (trawi)
    float _reversingTimer = 0.;
    float _starvation = 9.f;
    bool colision = false;
    bool _alive = true;
    float _sightRadius = 250.0f;
    float _lifetime = 0.0f;
    int _generation = 0; // 0 = losowy mózg, dziecko = rodzic + 1
    
    char _info = 'P';

    NeuralNetwork _brain;

    // ostatnie zmysły i decyzje mózgu (do podglądu w GUI)
    Senses _lastSenses;
    std::vector<float> _lastHidden = std::vector<float>(NeuralNetwork::hiddenCount, 0.f);
    std::vector<float> _lastDecision = std::vector<float>(NeuralNetwork::outputCount, 0.f);
public:
    Predator(tp::Vector2D position, float angle);
    
    void collisionWithTheSameClass() override;
    void consume(float energy) override;
    void update(float deltaTime, const World& world) override;   

    void draw(sf::RenderWindow& window) override;
    void turn(float angle);
    void move(float speed, float deltaTime);
    void kill() override; 
    float getHunger() override; 

    bool colisionStatus() const override { return colision; }

    char getClass()  const override { return _info;}
    bool isAlive() override { return _alive; }

    Senses sense(const World& world);
    float getLifetime() const { return _lifetime; }
    float getSpeed() const { return _speed; }
    float getMaxSpeed() const { return _maxSpeed; }
    float getSightRadius() const { return _sightRadius; }
    const Senses& lastSenses() const { return _lastSenses; }
    const std::vector<float>& lastHidden() const { return _lastHidden; }
    const std::vector<float>& lastDecision() const { return _lastDecision; }
    bool canEat() const { return _digestTimer <= 0.f; }
    int getGeneration() const { return _generation; }
    void setGeneration(int g) { _generation = g; }
    void setHunger(float h) { _starvation = h; }

    NeuralNetwork& getBrain() { return _brain; }
    const NeuralNetwork& getBrain() const { return _brain; }
    void setBrain(const NeuralNetwork& brain) { _brain = brain; }
};