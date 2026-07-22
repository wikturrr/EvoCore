#pragma once
#include<vector>
#include<memory>

namespace sf{
    class RenderWindow;
}

class WorldObject;

class World{
private:
    std::vector<std::unique_ptr<WorldObject>> _obj;
public:
    World();
    ~World();
    void update(float deltaTime);
    void draw(sf::RenderWindow& window);
    void add(std::unique_ptr<WorldObject> obj);
};