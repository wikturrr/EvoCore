#include "Simulation.h"
#include <iostream>
#include <imgui.h>
#include <imgui-SFML.h>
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
                    default: break;
                }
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

        window.clear({230, 160, 99});
        if (!_trainingMode) {
            _world.draw(window);
        }
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
}
