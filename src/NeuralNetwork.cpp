#include "NeuralNetwork.h"
#include <cmath>
#include <random>

NeuralNetwork::NeuralNetwork() {
    // Inicjalizacja losowymi wagami z zakresu [-1, 1]
    static std::mt19937 gen(std::random_device{}());
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

    _weights = { dist(gen), dist(gen) };
    _bias = dist(gen);
}

float NeuralNetwork::feedForward(float inputAngle, float inputDist) const {
    float sum = inputAngle * _weights[0] + inputDist * _weights[1] + _bias;
    
    // Funkcja aktywacji tanh daje wynik w przedziale [-1.0, 1.0]
    return std::tanh(sum);
}

void NeuralNetwork::mutate(float mutationRate, float mutationStrength) {
    static std::mt19937 gen(std::random_device{}());
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    std::normal_distribution<float> variation(0.0f, mutationStrength);

    for (auto& w : _weights) {
        if (chance(gen) < mutationRate) {
            w += variation(gen);
        }
    }
    if (chance(gen) < mutationRate) {
        _bias += variation(gen);
    }
}