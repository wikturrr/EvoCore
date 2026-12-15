#pragma once
#include<vector>
#include<memory>
#include<algorithm>
#include "Types.h"
#include "NeuralNetwork.h"
#include<random>
#include<string>

namespace sf{
    class RenderWindow;
}

class WorldObject;

// mózg osobnika, który już zginął, razem z oceną (jak długo żył)
struct BrainRecord {
    NeuralNetwork brain;
    float fitness;
};

class World{
private:
    std::vector<std::unique_ptr<WorldObject>> _obj;
    std::vector<std::unique_ptr<WorldObject>> _toAdd;
    float w_width , w_height;
    std::mt19937 _gen;
    std::uniform_real_distribution<float> _distX;
    std::uniform_real_distribution<float> _distY;
    std::uniform_real_distribution<float> _angle;

    // ile osobników było na starcie (tyle odtwarzamy, gdy klasa wymrze)
    size_t _startHerbivores = 0;
    size_t _startPredators = 0;

    // aktualna liczebność (z nowo narodzonymi), pilnuje limitu populacji
    size_t _herbivoreCount = 0;
    size_t _predatorCount = 0;

    // najlepsze mózgi spośród martwych osobników
    std::vector<BrainRecord> _bestHerbivores;
    std::vector<BrainRecord> _bestPredators;

    // siatka przestrzenna: każda komórka trzyma indeksy obiektów z _obj
    float _cellSize = 64.f;
    int _cols = 1, _rows = 1;
    std::vector<std::vector<size_t>> _cells;

    void rebuildGrid();
    void handleCollisions();
    void countPopulation();
    void recordDeadBrains();
    void repopulate();
    void spawnFromBest(char type, size_t count);

    int cellX(float x) const { return std::clamp(static_cast<int>(x / _cellSize), 0, _cols - 1); }
    int cellY(float y) const { return std::clamp(static_cast<int>(y / _cellSize), 0, _rows - 1); }

    // wywołuje fn(indeks) dla obiektów z komórek pokrywających kwadrat o boku 2r
    template<class F>
    void forEachIndexNear(float x, float y, float r, F&& fn) const {
        int x0 = cellX(x - r), x1 = cellX(x + r);
        int y0 = cellY(y - r), y1 = cellY(y + r);
        for (int cy = y0; cy <= y1; cy++)
            for (int cx = x0; cx <= x1; cx++)
                for (size_t idx : _cells[cy * _cols + cx])
                    fn(idx);
    }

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

    bool saveBrains(const std::string& path) const;
    bool loadBrains(const std::string& path);

    template<class F>
    void forEachNear(float x, float y, float r, F&& fn) const {
        forEachIndexNear(x, y, r, [&](size_t idx){ fn(*_obj[idx]); });
    }
};
