#include "NeuralNetwork.h"
#include <cmath>
#include <random>

NeuralNetwork::NeuralNetwork(size_t inputCount) : _inputs(inputCount) {
    // Inicjalizacja losowymi wagami z zakresu [-1, 1]
    static std::mt19937 gen(std::random_device{}());
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

    _w1.resize(hiddenCount * inputCount);
    _b1.resize(hiddenCount);
    _w2.resize(outputCount * hiddenCount);
    _b2.resize(outputCount);
    for (auto* v : {&_w1, &_b1, &_w2, &_b2})
        for (auto& x : *v) x = dist(gen);

    // nowy, losowy mózg ma skłonność do ruchu (bias prędkości 0..2 zamiast -1..1):
    // stojące w miejscu losowe mózgi głodowały, zanim ewolucja zdążyła coś znaleźć
    _b2[1] += 1.0f;
}

std::vector<float> NeuralNetwork::feedForward(const std::vector<float>& inputs, std::vector<float>* hidden) const {
    std::vector<float> h(hiddenCount);
    for (size_t j = 0; j < hiddenCount; j++) {
        float sum = _b1[j];
        for (size_t i = 0; i < _inputs && i < inputs.size(); i++) {
            sum += inputs[i] * _w1[j * _inputs + i];
        }
        h[j] = std::tanh(sum);
    }

    std::vector<float> out(outputCount);
    for (size_t o = 0; o < outputCount; o++) {
        float sum = _b2[o];
        for (size_t j = 0; j < hiddenCount; j++) {
            sum += h[j] * _w2[o * hiddenCount + j];
        }
        // Funkcja aktywacji tanh daje wynik w przedziale [-1.0, 1.0]
        out[o] = std::tanh(sum);
    }

    if (hidden) *hidden = std::move(h);
    return out;
}

void NeuralNetwork::mutate(float mutationRate, float mutationStrength) {
    static std::mt19937 gen(std::random_device{}());
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    std::normal_distribution<float> variation(0.0f, mutationStrength);

    for (auto* v : {&_w1, &_b1, &_w2, &_b2}) {
        for (auto& x : *v) {
            if (chance(gen) < mutationRate) {
                x += variation(gen);
            }
        }
    }
}

std::vector<float> NeuralNetwork::getParams() const {
    std::vector<float> p;
    p.reserve(paramCount(_inputs));
    for (const auto* v : {&_w1, &_b1, &_w2, &_b2})
        p.insert(p.end(), v->begin(), v->end());
    return p;
}

bool NeuralNetwork::setParams(const std::vector<float>& params) {
    if (params.size() != paramCount(_inputs)) return false;
    size_t k = 0;
    for (auto* v : {&_w1, &_b1, &_w2, &_b2})
        for (auto& x : *v) x = params[k++];
    return true;
}
