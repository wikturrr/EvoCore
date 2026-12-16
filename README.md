# EvoCore

**A real-time evolution simulator where herbivores and predators learn to survive — no training data, no backpropagation, just natural selection.**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![SFML](https://img.shields.io/badge/SFML-2.6.2-8CC445)
![Dear ImGui](https://img.shields.io/badge/Dear%20ImGui-1.91-blue)
![CMake](https://img.shields.io/badge/CMake-3.10+-064F8C?logo=cmake)

![EvoCore overview](docs/overview.png)

Every dot has its own small neural network. At first, every creature moves at random. After about 20 minutes of simulated time, herbivores have learned to steer toward food. Once predators are added, herbivores evolve to turn away from them and predators evolve to chase. Nobody programs this behaviour: it emerges because creatures that eat enough reproduce, and their offspring inherit a slightly mutated copy of their brain.

---

## Features

- **Neuroevolution.** Each creature has a feed-forward neural network: 8 inputs → 8 hidden neurons (tanh) → 2 outputs, with 90 parameters in total.
- **Reproduction by division.** A creature with enough energy splits in two, and the child inherits a mutated copy of the parent's brain.
- **A predator–prey ecosystem.** Herbivores eat food, predators eat herbivores, and every class can sense every other class.
- **Hall of fame.** The best brains of each class are kept. After an extinction, the population is reseeded from them, mixed with some fresh random brains to keep diversity.
- **Brain inspector.** Click any creature to see what it sees, what it decides, its hidden-layer activations and a heatmap of all its weights.
- **Live graphs.** Population size and feeding efficiency over the whole run.
- **Headless training mode.** Rendering is skipped and the simulation runs about 1000× faster than real time.
- **Persistent progress.** The best brains are saved to `brains.txt`, every 60 s and on exit, and loaded again on startup.
- **Live tuning.** Simulation speed, amount and value of food, predator count, prey energy, mutation rate and mutation strength can all be changed while the simulation runs.

## Brain inspector

| Senses & decisions | Network weights |
|---|---|
| ![Senses and decisions](docs/senses.png) | ![Weights heatmap](docs/weights.png) |

When a creature is selected, the world view shows its sight radius (250 px) and lines to the nearest food (yellow), herbivore (green) and predator (red). In the left screenshot, the selected herbivore sees a predator 67 px away to its left and decides to back off and turn.

The **Weights** tab shows every connection as a heatmap, red for positive and blue for negative. Hover over a cell to see its exact value and which input or neuron it connects.

## How it works

### Senses (network inputs)

| # | Input | Range |
|---|---|---|
| 1–2 | Angle and distance to the nearest **food** | −1…1 / 0…1 |
| 3–4 | Angle and distance to the nearest **herbivore** | −1…1 / 0…1 |
| 5–6 | Angle and distance to the nearest **predator** | −1…1 / 0…1 |
| 7 | Own energy reserve | 0…1 |
| 8 | Own current speed (negative when reversing) | −1…1 |

### Actions (network outputs)

1. **Turn**: up to 5 rad/s left or right.
2. **Target speed**: from stopping to full speed. Speed changes with limited acceleration, so creatures can brake, accelerate and slow down to turn.

### Life cycle

```
eat ──► energy grows ──► energy > 10 ──► split in two (child gets a mutated brain)
 ▲                                                         │
 └────────── moving costs energy (faster = more) ◄─────────┘
                    energy hits 0 ──► death
```

- **Mutation rate** is the chance that any single weight changes in a child.
- **Mutation strength** is how much a changed weight moves.
- Creatures that find food efficiently reproduce more, so their brains spread through the population. That is the whole learning algorithm.

### Performance

Sensing and collision detection use a **uniform spatial grid** (64 px cells), so each creature only checks its neighbours instead of every object in the world. With about 2300 objects on screen, a frame went from **18 s** to **1.3 ms** with the grid. The simulation uses a fixed time step (1/60 s), so results are the same whether it runs at 1× or in headless training mode.

## Recommended way to train

1. Start with **predators off** (the default) and enable **"Trenuj bez rysowania"** (train without drawing).
2. Watch the *herbivore efficiency* graph. When it climbs above about 6 meals per creature per minute, herbivores have learned to eat.
3. Turn **predators on** and keep training. The predators evolve to hunt, and the herbivores evolve to escape.
4. Press **S** to save. Progress is loaded automatically next time.

## Building

Requirements: a C++17 compiler, CMake 3.10+ and Git. SFML, Dear ImGui and ImGui-SFML are downloaded automatically with CMake `FetchContent`.

On Linux you also need SFML's system dependencies, for example on Ubuntu/Debian:

```bash
sudo apt install libx11-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev libgl1-mesa-dev libfreetype-dev
```

Then:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/EvoCore
```

## Controls

| Key / action | Effect |
|---|---|
| **Left click** on a creature | Open the brain inspector |
| `Esc` | Close the brain inspector |
| `Space` | Pause / resume |
| `R` | Reset the world, keeping the best brains |
| `S` | Save brains to `brains.txt` |
| `L` | Load brains from `brains.txt` |

All other settings are in the **EvoCore** panel.

## Project structure

```
include/, src/
├── Simulation     window, main loop, ImGui panels, brain inspector
├── World          objects, spatial grid, collisions, reproduction,
│                  hall of fame, statistics, save/load
├── WorldObject    base class: position, energy, senses
├── Herbivore      eats food, flees predators
├── Predator       hunts herbivores (slower, digests between meals)
├── Food           static energy source, respawns when eaten
├── NeuralNetwork  8-8-2 network, mutation, parameter (de)serialization
└── Types          Vector2D, Senses, Perception
```
