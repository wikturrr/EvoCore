#pragma once
#include <vector>
#include <cstddef>
#include "Types.h"

class NeuralNetwork {
public:
    static constexpr size_t outputCount = 2;

private:
    size_t _inputs;
    std::vector<float> _weights;
    std::vector<float> _biases;   // po jednym na wyjście

public:
    explicit NeuralNetwork(size_t inputCount = Senses::inputCount);

    // decyzje w zakresie [-1, 1]: [0] skręt, [1] prędkość
    std::vector<float> feedForward(const std::vector<float>& inputs) const;

    //losowa zmiana wag dla nowego pokolenia
    void mutate(float mutationRate, float mutationStrength);

    // zapis wag
    size_t inputCount() const { return _inputs; }
    const std::vector<float>& getWeights() const { return _weights; }
    const std::vector<float>& getBiases() const { return _biases; }
    bool setParams(const std::vector<float>& weights, const std::vector<float>& biases);
};
