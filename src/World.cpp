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

// limit populacji: powyżej nie rodzą się nowe osobniki (chroni przed eksplozją)
constexpr size_t MAX_HERBIVORES = 400;
constexpr size_t MAX_PREDATORS = 150;

// rozmnażanie przez podział: gdy zapas przekroczy próg, osobnik tworzy dziecko
// i oddaje mu część zapasu; dziecko startuje tylko z tym, co dostało
constexpr float SPLIT_THRESHOLD = 10.f;
constexpr float REPRODUCTION_COST = 4.f;

// przy odtwarzaniu wymarłej klasy taka część osobników dostaje zupełnie nowy, losowy mózg
// (reszta z listy najlepszych) - świeże pomysły, gdy lista najlepszych utknęła
constexpr float FRESH_BRAINS_FRACTION = 0.3f;
// przy każdym wymarciu oceny na liście najlepszych maleją o tyle - stare rekordy
// nie blokują listy w nieskończoność i nowe mózgi mają szansę na nią wejść
constexpr float BEST_FITNESS_DECAY = 0.8f;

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
    _simTime += deltaTime;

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
    reproduce();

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
    recordHistory(deltaTime);
}

// ile próbek trzymamy na wykresie, zanim zagęścimy historię
constexpr size_t MAX_HISTORY = 400;

void World::recordHistory(float deltaTime){
    countPopulation();
    _herbSecondsAcc += _herbivoreCount * deltaTime;
    _predSecondsAcc += _predatorCount * deltaTime;
    _sampleTimer += deltaTime;
    if (_sampleTimer < _history.sampleInterval) return;

    _history.herbivores.push_back(static_cast<float>(_herbivoreCount));
    _history.predators.push_back(static_cast<float>(_predatorCount));
    _history.herbEfficiency.push_back(_herbSecondsAcc > 0 ? static_cast<float>(_foodEatenAcc / (_herbSecondsAcc / 60.0)) : 0.f);
    _history.predEfficiency.push_back(_predSecondsAcc > 0 ? static_cast<float>(_preyEatenAcc / (_predSecondsAcc / 60.0)) : 0.f);
    _sampleTimer = 0.f;
    _foodEatenAcc = _preyEatenAcc = _herbSecondsAcc = _predSecondsAcc = 0;

    if (_history.herbivores.size() >= MAX_HISTORY) {
        // uśredniamy pary sąsiednich próbek - wykres obejmuje teraz 2x dłuższy czas
        for (auto* v : {&_history.herbivores, &_history.predators, &_history.herbEfficiency, &_history.predEfficiency}) {
            std::vector<float> half;
            for (size_t i = 0; i + 1 < v->size(); i += 2) half.push_back(((*v)[i] + (*v)[i + 1]) * 0.5f);
            *v = std::move(half);
        }
        _history.sampleInterval *= 2.f;
    }
}

void World::reproduce(){
    // _obj nie zmienia się w tej pętli - dzieci trafiają do _toAdd
    for (auto& obj : _obj) {
        if (!obj->isAlive()) continue;
        char c = obj->getClass();
        if ((c == 'H' || c == 'P') && obj->getHunger() > SPLIT_THRESHOLD) {
            createNewObject(c, *obj);
        }
    }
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
            }

            //Zderzenia się ze sobą drapieżnik i roślinożerca
            if((a->getClass() == 'P' && b->getClass() == 'H') || (a->getClass() == 'H' && b->getClass() == 'P')){
                // drapieżnik w trakcie trawienia nie poluje
                const auto& predator = static_cast<const Predator&>(a->getClass() == 'P' ? *a : *b);
                if (!predator.canEat()) return;
                if(a->getClass() == 'H'){
                    a->kill();
                    b->consume(_preyValue);
                    _preyEatenAcc++;
                }else{
                    b->kill();
                    a->consume(_preyValue);
                    _preyEatenAcc++;
                }
            }

            //Zderzenia roślinożerca i jedzenie
            if((a->getClass() == 'H' && b->getClass() == 'F') || (a->getClass() == 'F' && b->getClass() == 'H')){
                if(a->getClass() == 'H'){
                    a->consume(_foodValue);
                    _foodEatenAcc++;
                    b->respawn(_distX(_gen), _distY(_gen));
                }else{
                    b->consume(_foodValue);
                    _foodEatenAcc++;
                    a->respawn(_distX(_gen), _distY(_gen));
                }
            }
        });
    }
}

static void keepBest(std::vector<BrainRecord>& best, const NeuralNetwork& brain, float fitness, int generation){
    if (best.size() >= BEST_BRAINS_KEPT && fitness <= best.back().fitness) return;
    best.push_back({brain, fitness, generation});
    std::sort(best.begin(), best.end(),
        [](const BrainRecord& x, const BrainRecord& y){ return x.fitness > y.fitness; });
    if (best.size() > BEST_BRAINS_KEPT) best.resize(BEST_BRAINS_KEPT);
}

void World::recordDeadBrains(){
    for (const auto& obj : _obj) {
        if (obj->isAlive()) continue;
        if (obj->getClass() == 'H') {
            const auto& h = static_cast<const Herbivore&>(*obj);
            keepBest(_bestHerbivores, h.getBrain(), h.getLifetime(), h.getGeneration());
        } else if (obj->getClass() == 'P') {
            const auto& p = static_cast<const Predator&>(*obj);
            keepBest(_bestPredators, p.getBrain(), p.getLifetime(), p.getGeneration());
        }
    }
}

void World::repopulate(){
    countPopulation();
    if (_herbivoreCount == 0 && _startHerbivores > 0) {
        _extinctionsHerbivore++;
        for (auto& r : _bestHerbivores) r.fitness *= BEST_FITNESS_DECAY;
        spawnFromBest('H', _startHerbivores, FRESH_BRAINS_FRACTION);
    }
    if (_predatorsEnabled && _predatorCount == 0 && _startPredators > 0) {
        _extinctionsPredator++;
        for (auto& r : _bestPredators) r.fitness *= BEST_FITNESS_DECAY;
        spawnFromBest('P', _startPredators, FRESH_BRAINS_FRACTION);
    }
}

void World::spawnFromBest(char type, size_t count, float freshFraction){
    const auto& best = (type == 'H') ? _bestHerbivores : _bestPredators;
    std::uniform_real_distribution<float> chance(0.f, 1.f);

    for (size_t i = 0; i < count; i++) {
        tp::Vector2D pos(_distX(_gen), _distY(_gen));
        float a = _angle(_gen);

        // mózg jednego z najlepszych z mutacją; gdy brak zapisanych
        // (albo wylosowano "świeży") - zupełnie nowy, losowy
        NeuralNetwork brain;
        int generation = 0;
        if (!best.empty() && chance(_gen) >= freshFraction) {
            std::uniform_int_distribution<size_t> pick(0, best.size() - 1);
            const BrainRecord& parent = best[pick(_gen)];
            brain = parent.brain;
            brain.mutate(_mutationRate, _mutationStrength);
            generation = parent.generation + 1;
        }

        if (type == 'H') {
            auto obj = std::make_unique<Herbivore>(pos, a);
            obj->setBrain(brain);
            obj->setGeneration(generation);
            add(std::move(obj));
        } else {
            auto obj = std::make_unique<Predator>(pos, a);
            obj->setBrain(brain);
            obj->setGeneration(generation);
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
    _foodCount = food_num;

    // z wczytanych najlepszych mózgów, a gdy ich brak - losowe
    spawnFromBest('H', herb_num);
    if (_predatorsEnabled) spawnFromBest('P', pred_num);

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
            auto child = std::make_unique<Herbivore>(position, _angle(_gen));
            // dziecko dziedziczy mózg rodzica z drobną mutacją
            auto& p = static_cast<Herbivore&>(parent);
            NeuralNetwork brain = p.getBrain();
            brain.mutate(_mutationRate, _mutationStrength);
            child->setBrain(brain);
            // koszt rozmnażania: zapas przechodzi z rodzica na dziecko
            p.setHunger(p.getHunger() - REPRODUCTION_COST);
            child->setHunger(REPRODUCTION_COST);
            child->setGeneration(p.getGeneration() + 1);
            _toAdd.push_back(std::move(child));
            _herbivoreCount++;
            break;
        }
        case 'P': {
            if (_predatorCount >= MAX_PREDATORS) break;
            auto child = std::make_unique<Predator>(position, _angle(_gen));
            auto& p = static_cast<Predator&>(parent);
            NeuralNetwork brain = p.getBrain();
            brain.mutate(_mutationRate, _mutationStrength);
            child->setBrain(brain);
            // koszt rozmnażania: zapas przechodzi z rodzica na dziecko
            p.setHunger(p.getHunger() - REPRODUCTION_COST);
            child->setHunger(REPRODUCTION_COST);
            child->setGeneration(p.getGeneration() + 1);
            _toAdd.push_back(std::move(child));
            _predatorCount++;
            break;
        }
        case 'F':
            break;
    }
}

// Format pliku (tekst):
//   EvoCore-brains 4
//   H <liczba>
//   <fitness> <pokolenie> <liczba_parametrów> <p1> ... <pn>
//   P <liczba>
//   ...
// Parametry mózgu jednym ciągiem: w1 (8 neuronów ukrytych x 8 wejść), b1 (8),
// w2 (2 wyjścia x 8 neuronów ukrytych), b2 (2) - razem 90 liczb.
// Kolejność wejść: kąt/dystans jedzenia, roślinożercy, drapieżnika, własny zapas, własna prędkość.
// Wcześniejsze wersje (mózg bez warstwy ukrytej) nie pasują i nie są wczytywane.
static void writeRecords(std::ostream& out, char cls, const std::vector<BrainRecord>& records){
    out << cls << ' ' << records.size() << '\n';
    for (const auto& r : records) {
        const std::vector<float> p = r.brain.getParams();
        out << r.fitness << ' ' << r.generation << ' ' << p.size();
        for (float x : p) out << ' ' << x;
        out << '\n';
    }
}

bool World::saveBrains(const std::string& path) const {
    // zapisujemy najlepszych martwych oraz żyjących (ich dotychczasowy czas życia)
    std::vector<BrainRecord> herb = _bestHerbivores;
    std::vector<BrainRecord> pred = _bestPredators;
    for (const auto& obj : _obj) {
        if (!obj->isAlive()) continue;
        if (obj->getClass() == 'H') {
            const auto& h = static_cast<const Herbivore&>(*obj);
            keepBest(herb, h.getBrain(), h.getLifetime(), h.getGeneration());
        } else if (obj->getClass() == 'P') {
            const auto& p = static_cast<const Predator&>(*obj);
            keepBest(pred, p.getBrain(), p.getLifetime(), p.getGeneration());
        }
    }

    // najpierw do pliku tymczasowego, żeby przerwany zapis nie zniszczył starego
    const std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp);
        if (!out) return false;
        out.precision(9); // pełna precyzja float, wagi wracają bez zmian
        out << "EvoCore-brains 4\n";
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
        float fitness; int generation; size_t n;
        if (!(in >> fitness >> generation >> n)) return false;
        std::vector<float> p(n);
        for (auto& x : p) if (!(in >> x)) return false;
        // mózg o innych rozmiarach (np. po zmianie zmysłów) nie pasuje - pomijamy
        NeuralNetwork brain;
        if (!brain.setParams(p)) continue;
        records.push_back({brain, fitness, generation});
    }
    return true;
}

bool World::loadBrains(const std::string& path){
    std::ifstream in(path);
    if (!in) return false;

    std::string header; int version;
    if (!(in >> header >> version) || header != "EvoCore-brains") return false;
    // wersje 1-3 to mózg bez warstwy ukrytej - nie da się go użyć
    if (version != 4) return false;

    std::vector<BrainRecord> herb, pred;
    if (!readRecords(in, 'H', herb) || !readRecords(in, 'P', pred)) return false;

    _bestHerbivores = std::move(herb);
    _bestPredators = std::move(pred);
    return true;
}

void World::reset(bool keepBrains){
    _obj.clear();
    _toAdd.clear();
    if (!keepBrains) {
        _bestHerbivores.clear();
        _bestPredators.clear();
    }
    _simTime = 0.f;
    _history = StatsHistory{};
    _sampleTimer = 0.f;
    _foodEatenAcc = _preyEatenAcc = _herbSecondsAcc = _predSecondsAcc = 0;
    _extinctionsHerbivore = 0;
    _extinctionsPredator = 0;
    spawnElements(_startHerbivores, _startPredators, _foodCount);
}

void World::setFoodCount(size_t count){
    size_t current = 0;
    for (auto& obj : _obj) {
        if (obj->getClass() != 'F' || !obj->isAlive()) continue;
        // nadmiar jedzenia znika przy najbliższym sprzątaniu martwych obiektów
        if (current >= count) obj->kill();
        else current++;
    }
    for (; current < count; current++) {
        add(std::make_unique<Food>(tp::Vector2D(_distX(_gen), _distY(_gen)), _angle(_gen)));
    }
    _foodCount = count;
}

WorldStats World::getStats() const {
    WorldStats st;
    for (const auto& obj : _obj) {
        if (!obj->isAlive()) continue;
        switch (obj->getClass()) {
            case 'F': st.food++; break;
            case 'H': {
                const auto& h = static_cast<const Herbivore&>(*obj);
                st.herbivores++;
                st.maxGenHerbivore = std::max(st.maxGenHerbivore, h.getGeneration());
                st.oldestHerbivore = std::max(st.oldestHerbivore, h.getLifetime());
                break;
            }
            case 'P': {
                const auto& p = static_cast<const Predator&>(*obj);
                st.predators++;
                st.maxGenPredator = std::max(st.maxGenPredator, p.getGeneration());
                st.oldestPredator = std::max(st.oldestPredator, p.getLifetime());
                break;
            }
        }
    }
    if (!_bestHerbivores.empty()) st.bestLifeHerbivore = _bestHerbivores.front().fitness;
    if (!_bestPredators.empty()) st.bestLifePredator = _bestPredators.front().fitness;
    st.extinctionsHerbivore = _extinctionsHerbivore;
    st.extinctionsPredator = _extinctionsPredator;
    st.simTime = _simTime;
    return st;
}

void World::setPredatorsEnabled(bool enabled){
    if (enabled == _predatorsEnabled) return;
    _predatorsEnabled = enabled;
    if (!enabled) {
        // wyłączenie: drapieżniki znikają (ich mózgi trafiają na listę najlepszych przy sprzątaniu)
        for (auto& obj : _obj)
            if (obj->getClass() == 'P') obj->kill();
    } else {
        // włączenie: nowe drapieżniki z listy najlepszych (gdy pusta - losowe)
        spawnFromBest('P', _startPredators);
    }
}
