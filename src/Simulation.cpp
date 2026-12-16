#include "Simulation.h"
#include <iostream>
#include <imgui.h>
#include <imgui-SFML.h>
#include <cfloat>
#include <cmath>
#include "WorldObject.h"
#include "Herbivore.h"
#include "Predator.h"
//#include "Test.h"

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720

// plik z progresem nauki (w katalogu, z którego uruchamiany jest program)
static const char* BRAINS_FILE = "brains.txt";
// co ile sekund automatyczny zapis (na wypadek crasha)
constexpr float AUTOSAVE_INTERVAL = 60.f;
// stały krok symulacji: wynik nie zależy od FPS, a przyspieszenie to po prostu więcej kroków
constexpr float SIM_DT = 1.f / 60.f;
// w trybie treningu liczymy kroki przez tyle sekund na klatkę (reszta na GUI)
constexpr float TRAINING_BUDGET = 0.012f;


Simulation::Simulation() : _world(WINDOW_WIDTH, WINDOW_HEIGHT){}

// Wspólny widok na roślinożercę i drapieżnika - do podglądu mózgu
namespace {
struct CreatureView {
    char cls = 0;
    unsigned long long id = 0;
    float x = 0, y = 0, angle = 0, sight = 0;
    float energy = 0, speed = 0, maxSpeed = 1, lifetime = 0;
    int generation = 0;
    const NeuralNetwork* brain = nullptr;
    const Senses* senses = nullptr;
    const std::vector<float>* hidden = nullptr;
    const std::vector<float>* decision = nullptr;
};

template<class T>
CreatureView makeView(T& c){
    CreatureView v;
    v.cls = c.getClass(); v.id = c.getId();
    v.x = c.get_position_x(); v.y = c.get_position_y(); v.angle = c.getAngle();
    v.sight = c.getSightRadius(); v.energy = c.getHunger(); v.speed = c.getSpeed();
    v.maxSpeed = c.getMaxSpeed(); v.lifetime = c.getLifetime(); v.generation = c.getGeneration();
    v.brain = &c.getBrain(); v.senses = &c.lastSenses();
    v.hidden = &c.lastHidden(); v.decision = &c.lastDecision();
    return v;
}

// szuka żywej kropki o danym id; false, gdy zginęła
bool findCreature(const World& world, unsigned long long id, CreatureView& out){
    if (id == 0) return false;
    for (const auto& obj : world.getObjects()) {
        if (obj->getId() != id || !obj->isAlive()) continue;
        if (obj->getClass() == 'H') { out = makeView(static_cast<Herbivore&>(*obj)); return true; }
        if (obj->getClass() == 'P') { out = makeView(static_cast<Predator&>(*obj)); return true; }
    }
    return false;
}

constexpr float PI_F = 3.14159265358979323846f;

// pozycja obiektu widzianego przez kropkę, odtworzona z jej zmysłu (kąt + dystans)
sf::Vector2f perceivedPoint(const CreatureView& v, const Perception& p){
    float a = v.angle + p.normalizedAngle * PI_F;
    float d = p.normalizedDist * v.sight;
    return { v.x + std::cos(a) * d, v.y + std::sin(a) * d };
}

// kolor wagi: niebieski ujemna, czerwony dodatnia, im mocniejsza tym jaśniejsza
ImVec4 weightColor(float w){
    float t = std::min(std::abs(w) / 2.f, 1.f);
    return w >= 0 ? ImVec4(0.25f + 0.75f * t, 0.25f, 0.25f, 1.f) : ImVec4(0.25f, 0.25f, 0.25f + 0.75f * t, 1.f);
}

void weightCell(const char* id, float w, const char* rowName, const char* colName){
    ImGui::ColorButton(id, weightColor(w), ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoBorder, ImVec2(16, 16));
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s <- %s\nwaga %+.3f", rowName, colName, w);
}
}


Simulation::~Simulation() = default;

void Simulation::save(){
    _status = _world.saveBrains(BRAINS_FILE)
        ? std::string("Zapisano mozgi do ") + BRAINS_FILE
        : std::string("Nie udalo sie zapisac ") + BRAINS_FILE;
    std::cout << _status << "\n";
}

void Simulation::load(){
    if (_world.loadBrains(BRAINS_FILE)) {
        // wczytane mózgi od razu trafiają do nowej populacji
        _world.reset(true);
        _status = std::string("Wczytano mozgi z ") + BRAINS_FILE + " - start z nich";
    } else {
        _status = std::string("Nie udalo sie wczytac ") + BRAINS_FILE;
    }
    std::cout << _status << "\n";
}

void Simulation::reset(bool keepBrains){
    _world.reset(keepBrains);
    _status = keepBrains ? "Reset - start z najlepszych mozgow" : "Reset od zera - losowe mozgi";
    std::cout << _status << "\n";
}

void Simulation::drawGui(){
    ImGui::SetNextWindowPos({10, 10}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.85f);
    ImGui::Begin("EvoCore", nullptr, ImGuiWindowFlags_AlwaysAutoResize);

    // --- przyciski
    if (ImGui::Button("Reset (najlepsze mozgi)")) reset(true);
    ImGui::SameLine();
    if (ImGui::Button("Reset od zera")) reset(false);
    if (ImGui::Button("Zapisz")) save();
    ImGui::SameLine();
    if (ImGui::Button("Wczytaj")) load();
    ImGui::SameLine();
    ImGui::Checkbox("Pauza", &_paused);
    ImGui::TextDisabled("Skroty: R reset, S zapis, L wczytaj, Spacja pauza");
    ImGui::TextDisabled("Kliknij kropke, aby zobaczyc jej mozg (Esc - zamknij)");

    // --- sterowanie
    ImGui::SeparatorText("Sterowanie");
    ImGui::Checkbox("Trenuj bez rysowania", &_trainingMode);
    if (!_trainingMode) {
        ImGui::SliderInt("Predkosc (x)", &_speed, 1, 50);
    }
    ImGui::Text("Krokow na klatke: %d", _stepsLastFrame);

    if (ImGui::SliderInt("Ilosc jedzenia", &_foodCount, 0, 300)) {
        _world.setFoodCount(static_cast<size_t>(_foodCount));
    }
    ImGui::SliderFloat("Wartosc jedzenia", &_world.foodValue(), 0.5f, 15.f, "+%.1f");

    // --- drapieżniki (trening etapami: najpierw same roślinożerce)
    ImGui::SeparatorText("Drapiezniki");
    bool predatorsOn = _world.predatorsEnabled();
    if (ImGui::Checkbox("Drapiezniki wlaczone", &predatorsOn)) {
        _world.setPredatorsEnabled(predatorsOn);
    }
    ImGui::TextDisabled("Wylacz na start, wlacz gdy roslinozercy naucza sie jesc");
    int startPredators = static_cast<int>(_world.getStartPredators());
    if (ImGui::SliderInt("Liczba drapieznikow", &startPredators, 0, 50)) {
        _world.setStartPredators(static_cast<size_t>(startPredators));
    }
    ImGui::TextDisabled("Tyle powstaje przy wlaczeniu, resecie i po wymarciu");
    ImGui::SliderFloat("Energia za ofiare", &_world.preyValue(), 0.5f, 15.f, "+%.1f");
    ImGui::SliderFloat("Szansa mutacji", &_world.mutationRate(), 0.f, 1.f, "%.2f");
    ImGui::SliderFloat("Sila mutacji", &_world.mutationStrength(), 0.f, 1.f, "%.2f");

    // --- statystyki
    WorldStats st = _world.getStats();
    ImGui::SeparatorText("Statystyki");
    int minutes = static_cast<int>(st.simTime) / 60;
    ImGui::Text("Czas symulacji: %d min %02d s", minutes, static_cast<int>(st.simTime) % 60);
    if (ImGui::BeginTable("stats", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("");
        ImGui::TableSetupColumn("Roslinozercy");
        ImGui::TableSetupColumn("Drapiezniki");
        ImGui::TableHeadersRow();

        auto row = [](const char* label, const char* fmt, auto h, auto p) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted(label);
            ImGui::TableNextColumn(); ImGui::Text(fmt, h);
            ImGui::TableNextColumn(); ImGui::Text(fmt, p);
        };
        row("Liczba", "%zu", st.herbivores, st.predators);
        row("Najdalsze pokolenie", "%d", st.maxGenHerbivore, st.maxGenPredator);
        row("Rekord zycia [s]", "%.1f", st.bestLifeHerbivore, st.bestLifePredator);
        row("Najstarszy teraz [s]", "%.1f", st.oldestHerbivore, st.oldestPredator);
        row("Wymarcia", "%zu", st.extinctionsHerbivore, st.extinctionsPredator);
        ImGui::EndTable();
    }
    ImGui::Text("Jedzenie: %zu", st.food);

    if (!_status.empty()) {
        ImGui::Separator();
        ImGui::TextWrapped("%s", _status.c_str());
    }
    ImGui::End();
}

void Simulation::drawPlots(){
    const StatsHistory& h = _world.history();
    ImGui::SetNextWindowPos({WINDOW_WIDTH - 390.f, 10.f}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.85f);
    ImGui::Begin("Wykresy", nullptr, ImGuiWindowFlags_AlwaysAutoResize);

    int n = static_cast<int>(h.herbivores.size());
    float span = n * h.sampleInterval / 60.f;
    ImGui::Text("Ostatnie %.1f min symulacji (punkt co %.0f s)", span, h.sampleInterval);
    if (n == 0) {
        ImGui::TextDisabled("Zbieram dane...");
        ImGui::End();
        return;
    }

    char overlay[64];
    const ImVec2 size(360, 42);
    auto plot = [&](const char* label, const std::vector<float>& v, const char* fmt){
        snprintf(overlay, sizeof(overlay), fmt, v.back());
        ImGui::TextUnformatted(label);
        ImGui::PlotLines((std::string("##") + label).c_str(), v.data(), static_cast<int>(v.size()), 0, overlay, 0.f, FLT_MAX, size);
    };
    plot("Liczba roslinozercow", h.herbivores, "teraz %.0f");
    plot("Liczba drapieznikow", h.predators, "teraz %.0f");
    plot("Skutecznosc roslinozercow (jedzenie / osobnik / min)", h.herbEfficiency, "teraz %.2f");
    plot("Skutecznosc drapieznikow (ofiary / osobnik / min)", h.predEfficiency, "teraz %.2f");
    ImGui::TextDisabled("Nauka idzie do przodu, gdy skutecznosc rosnie");
    ImGui::End();
}

void Simulation::selectAt(float x, float y){
    // najbliższy roślinożerca lub drapieżnik w promieniu 15 px od kliknięcia
    unsigned long long best = 0;
    float bestDist = 15.f * 15.f;
    for (const auto& obj : _world.getObjects()) {
        char c = obj->getClass();
        if ((c != 'H' && c != 'P') || !obj->isAlive()) continue;
        float dx = obj->get_position_x() - x, dy = obj->get_position_y() - y;
        float d = dx * dx + dy * dy;
        if (d < bestDist) { bestDist = d; best = obj->getId(); }
    }
    _selectedId = best;
}

void Simulation::drawSelectionOverlay(sf::RenderWindow& window){
    CreatureView v;
    if (!findCreature(_world, _selectedId, v)) return;

    // zasięg wzroku
    sf::CircleShape sight(v.sight);
    sight.setOrigin(v.sight, v.sight);
    sight.setPosition(v.x, v.y);
    sight.setFillColor({255, 255, 255, 25});
    sight.setOutlineColor({255, 255, 255, 120});
    sight.setOutlineThickness(1.f);
    window.draw(sight);

    // linie do tego, co widzi (odtworzone ze zmysłów)
    auto line = [&](const Perception& p, sf::Color color){
        if (p.normalizedDist >= 1.f) return; // nic nie widzi
        sf::Vertex l[] = { sf::Vertex({v.x, v.y}, color), sf::Vertex(perceivedPoint(v, p), color) };
        window.draw(l, 2, sf::Lines);
    };
    line(v.senses->food, {200, 170, 0});
    line(v.senses->herbivore, {30, 110, 40});
    line(v.senses->predator, {200, 0, 0});

    // kierunek jazdy i obwódka
    sf::Vertex dir[] = { sf::Vertex({v.x, v.y}, sf::Color::White),
                         sf::Vertex({v.x + std::cos(v.angle) * 25.f, v.y + std::sin(v.angle) * 25.f}, sf::Color::White) };
    window.draw(dir, 2, sf::Lines);
    sf::CircleShape ring(9.f);
    ring.setOrigin(9.f, 9.f);
    ring.setPosition(v.x, v.y);
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineColor(sf::Color::White);
    ring.setOutlineThickness(2.f);
    window.draw(ring);
}

void Simulation::drawBrainPreview(){
    if (_selectedId == 0) return;
    CreatureView v;
    if (!findCreature(_world, _selectedId, v)) {
        _selectedId = 0;
        _status = "Zaznaczona kropka zginela";
        return;
    }

    ImGui::SetNextWindowPos({WINDOW_WIDTH - 390.f, 330.f}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.9f);
    bool open = true;
    ImGui::Begin("Podglad mozgu", &open, ImGuiWindowFlags_AlwaysAutoResize);
    if (!open) { _selectedId = 0; ImGui::End(); return; }

    ImGui::Text("%s #%llu, pokolenie %d", v.cls == 'H' ? "Roslinozerca" : "Drapieznik", v.id, v.generation);
    ImGui::Text("Wiek %.1f s | zapas %.2f | predkosc %.0f / %.0f", v.lifetime, v.energy, v.speed, v.maxSpeed);

    if (!ImGui::BeginTabBar("brainTabs")) { ImGui::End(); return; }

    // ===== zakładka 1: zmysły i decyzje
    if (ImGui::BeginTabItem("Zmysly i decyzje")) {
    ImGui::SeparatorText("Co widzi (wejscia)");
    auto seen = [&](const char* name, const Perception& p){
        if (p.normalizedDist >= 1.f) ImGui::Text("%-12s nic w zasiegu", name);
        else ImGui::Text("%-12s %+4.0f st., %3.0f px", name, p.normalizedAngle * 180.f, p.normalizedDist * v.sight);
    };
    seen("Jedzenie", v.senses->food);
    seen("Roslinozerca", v.senses->herbivore);
    seen("Drapieznik", v.senses->predator);
    ImGui::Text("Wlasny zapas %.2f, wlasna predkosc %.2f", v.senses->ownEnergy, v.senses->ownSpeed);
    ImGui::TextDisabled("Kat: + w prawo, - w lewo.");
    ImGui::TextDisabled("Linie na planszy pokazuja widziane obiekty.");

    // --- decyzje
    ImGui::SeparatorText("Decyzje (wyjscia)");
    float turn = (*v.decision)[0], spd = (*v.decision)[1];
    ImGui::Text("Skret    %+.2f (%s)", turn, turn > 0.1f ? "w prawo" : turn < -0.1f ? "w lewo" : "prosto");
    ImGui::ProgressBar((turn + 1.f) * 0.5f, ImVec2(250, 0), "");
    ImGui::Text("Predkosc %+.2f (cel %.0f px/s)", spd, (spd + 1.f) * 0.5f * v.maxSpeed);
    ImGui::ProgressBar((spd + 1.f) * 0.5f, ImVec2(250, 0), "");

    // --- warstwa ukryta
    ImGui::SeparatorText("Warstwa ukryta (aktywacje)");
    for (size_t j = 0; j < v.hidden->size(); j++) {
        if (j) ImGui::SameLine();
        float a = (*v.hidden)[j];
        ImGui::ColorButton(("##h" + std::to_string(j)).c_str(), weightColor(a * 2.f),
                           ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoBorder, ImVec2(24, 24));
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("neuron ukryty %zu: %+.2f", j + 1, a);
    }
    ImGui::EndTabItem();
    }

    // ===== zakładka 2: wagi jako mapa kolorów
    if (ImGui::BeginTabItem("Wagi")) {
    ImGui::TextDisabled("Czerwone dodatnie, niebieskie ujemne");
    static const char* inNames[] = {"kat jedz.", "odl. jedz.", "kat rosl.", "odl. rosl.",
                                    "kat drap.", "odl. drap.", "zapas", "predkosc"};
    static const char* inShort[] = {"Fk", "Fo", "Hk", "Ho", "Pk", "Po", "Z", "V"};
    const NeuralNetwork& b = *v.brain;
    size_t in = b.inputCount();

    ImGui::TextDisabled("Wejscia -> neurony ukryte");
    ImGui::TextDisabled("(wiersz = neuron, ostatnia kolumna = bias)");
    ImGui::Text("   ");
    for (size_t i = 0; i < in; i++) { ImGui::SameLine(0, 4); ImGui::Text("%-2s", inShort[i]); }
    ImGui::SameLine(0, 4); ImGui::Text("b");
    for (size_t j = 0; j < NeuralNetwork::hiddenCount; j++) {
        std::string row = "neuron " + std::to_string(j + 1);
        ImGui::Text("N%zu ", j + 1);
        for (size_t i = 0; i < in; i++) {
            ImGui::SameLine(0, 4);
            weightCell(("##w1_" + std::to_string(j) + "_" + std::to_string(i)).c_str(), b.w1()[j * in + i], row.c_str(), inNames[i]);
        }
        ImGui::SameLine(0, 4);
        weightCell(("##b1_" + std::to_string(j)).c_str(), b.b1()[j], row.c_str(), "bias");
    }

    ImGui::TextDisabled("Neurony ukryte -> wyjscia");
    static const char* outNames[] = {"skret", "predkosc"};
    for (size_t o = 0; o < NeuralNetwork::outputCount; o++) {
        ImGui::Text("%-3s", o == 0 ? "S" : "V");
        for (size_t j = 0; j < NeuralNetwork::hiddenCount; j++) {
            ImGui::SameLine(0, 4);
            std::string col = "neuron " + std::to_string(j + 1);
            weightCell(("##w2_" + std::to_string(o) + "_" + std::to_string(j)).c_str(), b.w2()[o * NeuralNetwork::hiddenCount + j], outNames[o], col.c_str());
        }
        ImGui::SameLine(0, 4);
        weightCell(("##b2_" + std::to_string(o)).c_str(), b.b2()[o], outNames[o], "bias");
    }
    ImGui::TextDisabled("Najedz mysza na kwadrat, aby zobaczyc wartosc.");
    ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
    ImGui::End();
}

void Simulation::run(){
    //// Create the main window
    sf::RenderWindow window(sf::VideoMode(WINDOW_WIDTH,WINDOW_HEIGHT), "EvoCore");
    if (!ImGui::SFML::Init(window)) {
        std::cout << "Nie udalo sie uruchomic ImGui\n";
        return;
    }

    //test 22.07.2026 19:45
    // auto t1 = std::make_unique<Test>(tp::Vector2D(600,600), 3.14);
    // auto t2 = std::make_unique<Test>(tp::Vector2D(600,600), 0);
    // auto t3 = std::make_unique<Test>(tp::Vector2D(600,600), 1.57);
    // _world.add(std::move(t1));
    // _world.add(std::move(t2));
    // _world.add(std::move(t3));

    if (_world.loadBrains(BRAINS_FILE)) {
        _status = std::string("Wczytano mozgi z ") + BRAINS_FILE + " - nauka idzie dalej";
    } else {
        _status = std::string("Nie wczytano ") + BRAINS_FILE + " (brak pliku albo stary format) - start z losowymi mozgami";
    }
    std::cout << _status << "\n";

    // trening etapami: start bez drapieżników - włącza się je w panelu,
    // gdy roślinożercy nauczą się jeść (rośnie pokolenie, ustają wymarcia)
    _world.setPredatorsEnabled(false);
    _world.spawnElements(30,4,static_cast<size_t>(_foodCount)); //herb, pred, food
    sf::Clock autosaveClock;


    // Lock FPS limit to 60
    window.setFramerateLimit(60);

    // Start the game loop
    while(window.isOpen()){
        //  Process events
        sf::Event event;
        sf::Time frameTime = clock.restart();
        while(window.pollEvent(event)){
            ImGui::SFML::ProcessEvent(window, event);

            //Close window: X button
            if(event.type == sf::Event::Closed){
                save();
                window.close();
            }

            // skróty klawiszowe (gdy nie piszemy w polu GUI)
            if (event.type == sf::Event::KeyPressed && !ImGui::GetIO().WantCaptureKeyboard) {
                switch (event.key.code) {
                    case sf::Keyboard::R: reset(true); break;
                    case sf::Keyboard::S: save(); break;
                    case sf::Keyboard::L: load(); break;
                    case sf::Keyboard::Space: _paused = !_paused; break;
                    case sf::Keyboard::Escape: _selectedId = 0; break;
                    default: break;
                }
            }

            // kliknięcie kropki na planszy - podgląd jej mózgu
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left
                && !ImGui::GetIO().WantCaptureMouse && !_trainingMode) {
                sf::Vector2f p = window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
                selectAt(p.x, p.y);
            }
        }
        if (!window.isOpen()) break;

        ImGui::SFML::Update(window, frameTime);

        // --- kroki symulacji
        _stepsLastFrame = 0;
        if (!_paused) {
            if (_trainingMode) {
                sf::Clock budget;
                while (budget.getElapsedTime().asSeconds() < TRAINING_BUDGET) {
                    _world.update(SIM_DT);
                    _stepsLastFrame++;
                }
            } else {
                for (int i = 0; i < _speed; i++) {
                    _world.update(SIM_DT);
                    _stepsLastFrame++;
                }
            }
        }

        if (autosaveClock.getElapsedTime().asSeconds() >= AUTOSAVE_INTERVAL) {
            autosaveClock.restart();
            _world.saveBrains(BRAINS_FILE);
        }

        drawGui();
        drawPlots();
        drawBrainPreview();

        window.clear({230, 160, 99});
        if (!_trainingMode) {
            _world.draw(window);
            drawSelectionOverlay(window);
        }
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
}
