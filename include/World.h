#pragma once
#include<vector>
#include<memory>
#include "Types.h"

namespace sf{
    class RenderWindow;
}

class WorldObject;

class World{
private:
    std::vector<std::unique_ptr<WorldObject>> _obj;
    float w_width , w_height;
public:
    World();
    World(float width, float height);
    ~World();
    void update(float deltaTime);
    void draw(sf::RenderWindow& window);
    void add(std::unique_ptr<WorldObject> obj);
};