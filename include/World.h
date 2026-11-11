#pragma once
#include<vector>
#include<memory>
#include "Types.h"
#include<random>

namespace sf{
    class RenderWindow;
}

class WorldObject;

class World{
private:
    std::vector<std::unique_ptr<WorldObject>> _obj;
    std::vector<std::unique_ptr<WorldObject>> _toAdd;
    float w_width , w_height;
    std::mt19937 _gen;
    std::uniform_real_distribution<float> _distX;
    std::uniform_real_distribution<float> _distY;
    std::uniform_real_distribution<float> _angle;
public:
    World();
    World(float width, float height);
    ~World();
    void update(float deltaTime);
    void draw(sf::RenderWindow& window);
    void add(std::unique_ptr<WorldObject> obj);
    void spawnElements(size_t herbivore, size_t predator, size_t food);
    void createNewObject(char type, WorldObject& parent);
    const std::vector<std::unique_ptr<WorldObject>>& getObjects() const { return _obj; }
};