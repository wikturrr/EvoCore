#include "World.h"
#include "WorldObject.h"
#include<iostream>
#include<algorithm>
#include<cmath>
#include<cstdio>
#include<fstream>
#include "Herbivore.h"
#include "Predator.h"
#include "Food.h"
#include "NeuralNetwork.h"

// szansa na zmianę każdej wagi i jak mocno (odchylenie standardowe)
constexpr float MUTATION_RATE = 0.1f;
constexpr float MUTATION_STRENGTH = 0.2f;

// limit populacji: powyżej nie rodzą się nowe osobniki (chroni przed eksplozją)
constexpr size_t MAX_HERBIVORES = 400;
constexpr size_t MAX_PREDATORS = 150;

// rodzic oddaje dziecku tyle zapasu głodu; dziecko startuje tylko z tym
constexpr float REPRODUCTION_COST = 3.f;

// ile najlepszych mózgów każdej klasy pamiętamy
constexpr size_t BEST_BRAINS_KEPT = 10;

World::World() =default;
World::World(float width, float height) : w_width(width), w_height(height),
    _gen(std::random_device{}()),
    _distX(0.0f, w_width),
    _distY(0.0f, w_height),
    _angle(0.0f, 6.28318f){
    _cols = std::max(1, static_cast<int>(std::ceil(w_width / _cellSize)));
    _rows = std::max(1, static_cast<int>(std::ceil(w_height / _cellSize)));
    _cells.resize(static_cast<size_t>(_cols * _rows));
}

World::~World() =default;

void World::update(float deltaTime){
    // siatka z pozycji z poprzedniej klatki - z niej korzystają zmysły
    rebuildGrid();

    for(auto& a : _obj){
        a->update(deltaTime, *this);

        //Sprawdzanie lewej granicy
        if (a->get_position_x() - a->get_radius() < 0) {
            a->set_position_x(w_width - a->get_radius());
        }
        //Sprawdzanie prawej granicy
        else if (a->get_position_x() + a->get_radius() > w_width) {
            a->set_position_x(a->get_radius());
        }

        //Sprawdzanie górnej granicy
        if (a->get_position_y() - a->get_radius() < 0) {
            a->set_position_y(w_height - a->get_radius());
        }

        //Sprawdzanie dolnej granicy
        else if (a->get_position_y() + a->get_radius() > w_height) {
            a->set_position_y(a->get_radius());
        }
    }

    handleCollisions();

    for (auto& newObj : _toAdd) {
        _obj.push_back(std::move(newObj));
    }
    _toAdd.clear();

    recordDeadBrains();

    _obj.erase(std::remove_if(_obj.begin(), _obj.end(),
        [](const std::unique_ptr<WorldObject>& ptr){
            return !ptr->isAlive();
        }), _obj.end());

    repopulate();
}

void World::rebuildGrid(){
    for (auto& cell : _cells) cell.clear();
    for (size_t i = 0; i < _obj.size(); i++) {
        int cx = cellX(_obj[i]->get_position_x());
        int cy = cellY(_obj[i]->get_position_y());
        _cells[cy * _cols + cx].push_back(i);
    }
}

void World::countPopulation(){
    _herbivoreCount = 0;
    _predatorCount = 0;
    for (const auto& obj : _obj) {
        if (!obj->isAlive()) continue;
        if (obj->getClass() == 'H') _herbivoreCount++;
        else if (obj->getClass() == 'P') _predatorCount++;
    }
}

void World::handleCollisions(){
    // pozycje po ruchu - każda para sprawdzana tylko raz, tylko z sąsiednich komórek
    rebuildGrid();
    countPopulation();

    float maxRadius = 0.f;
    for (const auto& obj : _obj) maxRadius = std::max(maxRadius, obj->get_radius());

    for (size_t i = 0; i < _obj.size(); i++) {
        auto& a = _obj[i];
        float range = a->get_radius() + maxRadius + 1;

        forEachIndexNear(a->get_position_x(), a->get_position_y(), range, [&](size_t j){
            if (j <= i) return;
            auto& b = _obj[j];
            if (!a->isAlive() || !b->isAlive()) return;
            if (a->colisionStatus() || b->colisionStatus()) return;

            float dx = a->get_position_x() - b->get_position_x();
            float dy = a->get_position_y() - b->get_position_y();
            float touch = a->get_radius() + b->get_radius() + 1;
            if (dx * dx + dy * dy > touch * touch) return;

            //Zderzenia się ze sobą tych samych obiektów
            if(a->getClass() == b->getClass()){
                a->collisionWithTheSameClass();
                b->collisionWithTheSameClass();
                if(a->getHunger() > 4.5f && b->getHunger() > 4.5f){
                    createNewObject(a->getClass(), *a);
                }
            }

            //Zderzenia się ze sobą drapieżnik i roślinożerca
            if((a->getClass() == 'P' && b->getClass() == 'H') || (a->getClass() == 'H' && b->getClass() == 'P')){
                if(a->getClass() == 'H'){
                    a->kill();
                    b->consume();
                }else{
                    b->kill();
                    a->consume();
                }
            }

            //Zderzenia roślinożerca i jedzenie
            if((a->getClass() == 'H' && b->getClass() == 'F') || (a->getClass() == 'F' && b->getClass() == 'H')){
                if(a->getClass() == 'H'){
                    a->consume();
                    b->respawn(_distX(_gen), _distY(_gen));
                }else{
                    b->consume();
                    a->respawn(_distX(_gen), _distY(_gen));
                }
            }
        });
    }
}

static void keepBest(std::vector<BrainRecord>& best, const NeuralNetwork& brain, float fitness){
    if (best.size() >= BEST_BRAINS_KEPT && fitness <= best.back().fitness) return;
    best.push_back({brain, fitness});
    std::sort(best.begin(), best.end(),
        [](const BrainRecord& x, const BrainRecord& y){ return x.fitness > y.fitness; });
    if (best.size() > BEST_BRAINS_KEPT) best.resize(BEST_BRAINS_KEPT);
}

void World::recordDeadBrains(){
    for (const auto& obj : _obj) {
        if (obj->isAlive()) continue;
        if (obj->getClass() == 'H') {
            const auto& h = static_cast<const Herbivore&>(*obj);
            keepBest(_bestHerbivores, h.getBrain(), h.getLifetime());
        } else if (obj->getClass() == 'P') {
            const auto& p = static_cast<const Predator&>(*obj);
            keepBest(_bestPredators, p.getBrain(), p.getLifetime());
        }
    }
}

void World::repopulate(){
    countPopulation();
    if (_herbivoreCount == 0 && _startHerbivores > 0) {
        std::cout << "Roslinozercy wymarli - odtwarzam z najlepszych mozgow\n";
        spawnFromBest('H', _startHerbivores);
    }
    if (_predatorCount == 0 && _startPredators > 0) {
        std::cout << "Drapiezniki wymarly - odtwarzam z najlepszych mozgow\n";
        spawnFromBest('P', _startPredators);
    }
}

void World::spawnFromBest(char type, size_t count){
    const auto& best = (type == 'H') ? _bestHerbivores : _bestPredators;

    for (size_t i = 0; i < count; i++) {
        tp::Vector2D pos(_distX(_gen), _distY(_gen));
        float a = _angle(_gen);

        NeuralNetwork brain;
        if (!best.empty()) {
            std::uniform_int_distribution<size_t> pick(0, best.size() - 1);
            brain = best[pick(_gen)].brain;
            brain.mutate(MUTATION_RATE, MUTATION_STRENGTH);
        }

        if (type == 'H') {
            auto obj = std::make_unique<Herbivore>(pos, a);
            obj->setBrain(brain);
            add(std::move(obj));
        } else {
            auto obj = std::make_unique<Predator>(pos, a);
            obj->setBrain(brain);
            add(std::move(obj));
        }
    }
}

void World::draw(sf::RenderWindow& window){
    for(auto& a : _obj){
        a->draw(window);
    }
}

void World::add(std::unique_ptr<WorldObject> obj){
    _obj.push_back(std::move(obj));
}

void World::spawnElements(size_t herb_num, size_t pred_num, size_t food_num){
    _startHerbivores = herb_num;
    _startPredators = pred_num;

    spawnFromBest('H', herb_num);
    spawnFromBest('P', pred_num);

    for(size_t i = 0; i<food_num; i++){
        float x = _distX(_gen);
        float y = _distY(_gen);
        float a = _angle(_gen);

        add(std::make_unique<Food>(tp::Vector2D(x,y), a));
    }
}

void World::createNewObject(char type, WorldObject& parent){

    const tp::Vector2D position(parent.get_position_x(), parent.get_position_y());
    switch (type) {
        case 'H': {
            if (_herbivoreCount >= MAX_HERBIVORES) break;
            auto child = std::make_unique<Herbivore>(position, parent.get_radius());
            // dziecko dziedziczy mózg rodzica z drobną mutacją
            auto& p = static_cast<Herbivore&>(parent);
            NeuralNetwork brain = p.getBrain();
            brain.mutate(MUTATION_RATE, MUTATION_STRENGTH);
            child->setBrain(brain);
            p.setHunger(p.getHunger() - REPRODUCTION_COST);
            child->setHunger(REPRODUCTION_COST);
            _toAdd.push_back(std::move(child));
            _herbivoreCount++;
            break;
        }
        case 'P': {
            if (_predatorCount >= MAX_PREDATORS) break;
            auto child = std::make_unique<Predator>(position, parent.get_radius());
            auto& p = static_cast<Predator&>(parent);
            NeuralNetwork brain = p.getBrain();
            brain.mutate(MUTATION_RATE, MUTATION_STRENGTH);
            child->setBrain(brain);
            p.setHunger(p.getHunger() - REPRODUCTION_COST);
            child->setHunger(REPRODUCTION_COST);
            _toAdd.push_back(std::move(child));
            _predatorCount++;
            break;
        }
        case 'F':
            break;
    }
}

static void writeRecords(std::ostream& out, char cls, const std::vector<BrainRecord>& records){
    out << cls << ' ' << records.size() << '\n';
    for (const auto& r : records) {
        const auto& w = r.brain.getWeights();
        out << r.fitness << ' ' << r.brain.getBias() << ' ' << w.size();
        for (float x : w) out << ' ' << x;
        out << '\n';
    }
}

bool World::saveBrains(const std::string& path) const {
    std::vector<BrainRecord> herb = _bestHerbivores;
    std::vector<BrainRecord> pred = _bestPredators;
    for (const auto& obj : _obj) {
        if (!obj->isAlive()) continue;
        if (obj->getClass() == 'H') {
            const auto& h = static_cast<const Herbivore&>(*obj);
            keepBest(herb, h.getBrain(), h.getLifetime());
        } else if (obj->getClass() == 'P') {
            const auto& p = static_cast<const Predator&>(*obj);
            keepBest(pred, p.getBrain(), p.getLifetime());
        }
    }

    const std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp);
        if (!out) return false;
        out.precision(9); 
        out << "EvoCore-brains 1\n";
        writeRecords(out, 'H', herb);
        writeRecords(out, 'P', pred);
        if (!out) return false;
    }
    return std::rename(tmp.c_str(), path.c_str()) == 0;
}

static bool readRecords(std::istream& in, char cls, std::vector<BrainRecord>& records){
    char c; size_t count;
    if (!(in >> c >> count) || c != cls) return false;
    records.clear();
    for (size_t i = 0; i < count; i++) {
        float fitness, bias; size_t n;
        if (!(in >> fitness >> bias >> n)) return false;
        std::vector<float> w(n);
        for (auto& x : w) if (!(in >> x)) return false;
        if (n != Senses::inputCount) continue;
        NeuralNetwork brain;
        brain.setWeights(w, bias);
        records.push_back({brain, fitness});
    }
    return true;
}

bool World::loadBrains(const std::string& path){
    std::ifstream in(path);
    if (!in) return false;

    std::string header; int version;
    if (!(in >> header >> version) || header != "EvoCore-brains" || version != 1) return false;

    std::vector<BrainRecord> herb, pred;
    if (!readRecords(in, 'H', herb) || !readRecords(in, 'P', pred)) return false;

    _bestHerbivores = std::move(herb);
    _bestPredators = std::move(pred);
    return true;
}
