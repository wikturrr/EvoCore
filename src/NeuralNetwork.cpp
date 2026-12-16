#include "NeuralNetwork.h"
#include <cmath>
#include <random>

NeuralNetwork::NeuralNetwork(size_t inputCount) : _inputs(inputCount) {
    // Inicjalizacja losowymi wagami z zakresu [-1, 1]
    static std::mt19937 gen(std::random_device{}());
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

    _weights.resize(inputCount * outputCount);
    for (auto& w : _weights) w = dist(gen);
    _biases.resize(outputCount);
    for (auto& b : _biases) b = dist(gen);
    // nowy, losowy mózg ma skłonność do ruchu (bias prędkości 0..2 zamiast -1..1):
    // stojące w miejscu losowe mózgi głodowały, zanim ewolucja zdążyła coś znaleźć
    _biases[1] += 1.0f;
}

std::vector<float> NeuralNetwork::feedForward(const std::vector<float>& inputs) const {
    std::vector<float> out(outputCount);
    for (size_t o = 0; o < outputCount; o++) {
        float sum = _biases[o];
        for (size_t i = 0; i < _inputs && i < inputs.size(); i++) {
            sum += inputs[i] * _weights[o * _inputs + i];
        }
        // Funkcja aktywacji tanh daje wynik w przedziale [-1.0, 1.0]
        out[o] = std::tanh(sum);
    }
    return out;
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
    for (auto& b : _biases) {
        if (chance(gen) < mutationRate) {
            b += variation(gen);
        }
    }
}

bool NeuralNetwork::setParams(const std::vector<float>& weights, const std::vector<float>& biases) {
    if (weights.size() != _inputs * outputCount || biases.size() != outputCount) return false;
    _weights = weights;
    _biases = biases;
    return true;
}
