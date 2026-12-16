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
    int generation = 0;
};

// liczby do pokazania w GUI
struct WorldStats {
    size_t herbivores = 0, predators = 0, food = 0;
    int maxGenHerbivore = 0, maxGenPredator = 0;          // najdalsze pokolenie wśród żywych
    float bestLifeHerbivore = 0.f, bestLifePredator = 0.f; // rekord czasu życia (lista najlepszych)
    float oldestHerbivore = 0.f, oldestPredator = 0.f;     // najdłużej żyjący teraz
    size_t extinctionsHerbivore = 0, extinctionsPredator = 0;
    float simTime = 0.f;                                   // czas symulacji w sekundach
};

// historia do wykresów w GUI (próbka co sampleInterval sekund symulacji;
// gdy próbek jest za dużo, sąsiednie są uśredniane, a odstęp się podwaja)
struct StatsHistory {
    std::vector<float> herbivores, predators;
    std::vector<float> herbEfficiency; // zjedzone jedzenie na roślinożercę na minutę
    std::vector<float> predEfficiency; // upolowane ofiary na drapieżnika na minutę
    float sampleInterval = 2.f;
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
    size_t _foodCount = 0;

    // parametry ewolucji (zmieniane z GUI)
    float _mutationRate = 0.1f;
    float _mutationStrength = 0.2f;
    // ile zapasu daje roślinożercy jedno jedzenie
    float _foodValue = 5.f;
    // ile zapasu daje drapieżnikowi zjedzenie roślinożercy
    float _preyValue = 6.f;
    // trening etapami: drapieżniki można wyłączyć, aż roślinożercy się czegoś nauczą
    bool _predatorsEnabled = true;

    float _simTime = 0.f;

    // historia do wykresów i liczniki od ostatniej próbki
    StatsHistory _history;
    float _sampleTimer = 0.f;
    double _foodEatenAcc = 0, _preyEatenAcc = 0;
    double _herbSecondsAcc = 0, _predSecondsAcc = 0;
    void recordHistory(float deltaTime);
    size_t _extinctionsHerbivore = 0;
    size_t _extinctionsPredator = 0;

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
    void reproduce();
    void countPopulation();
    void recordDeadBrains();
    void repopulate();
    // freshFraction: jaka część dostaje zupełnie nowy, losowy mózg zamiast z listy najlepszych
    void spawnFromBest(char type, size_t count, float freshFraction = 0.f);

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

    // zapis/odczyt najlepszych mózgów (progres nauki); zwracają false przy błędzie
    bool saveBrains(const std::string& path) const;
    bool loadBrains(const std::string& path);

    // czyści świat i zaczyna od nowa; keepBrains=true - z najlepszych mózgów, false - od zera
    void reset(bool keepBrains);

    void setFoodCount(size_t count);
    size_t getFoodCount() const { return _foodCount; }
    float& mutationRate() { return _mutationRate; }
    float& mutationStrength() { return _mutationStrength; }
    float& foodValue() { return _foodValue; }
    float& preyValue() { return _preyValue; }

    // ile drapieżników powstaje przy starcie, resecie, włączeniu i odtworzeniu po wymarciu
    size_t getStartPredators() const { return _startPredators; }
    void setStartPredators(size_t count) { _startPredators = count; }
    bool predatorsEnabled() const { return _predatorsEnabled; }
    void setPredatorsEnabled(bool enabled);

    WorldStats getStats() const;
    const StatsHistory& history() const { return _history; }

    // kandydaci w pobliżu punktu (x, y): obiekty z komórek w promieniu r
    // (odległość trzeba jeszcze sprawdzić samemu)
    template<class F>
    void forEachNear(float x, float y, float r, F&& fn) const {
        forEachIndexNear(x, y, r, [&](size_t idx){ fn(*_obj[idx]); });
    }
};
