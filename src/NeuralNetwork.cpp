#include "NeuralNetwork.h"
#include <cmath>
#include <random>

NeuralNetwork::NeuralNetwork(size_t inputCount) {
    // Inicjalizacja losowymi wagami z zakresu [-1, 1]
    static std::mt19937 gen(std::random_device{}());
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

    _weights.resize(inputCount);
    for (auto& w : _weights) w = dist(gen);
    _bias = dist(gen);
}

float NeuralNetwork::feedForward(const std::vector<float>& inputs) const {
    float sum = _bias;
    for (size_t i = 0; i < _weights.size() && i < inputs.size(); i++) {
        sum += inputs[i] * _weights[i];
    }
    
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