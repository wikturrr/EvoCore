#pragma once
#include <vector>
#include <cstddef>
#include "Types.h"

class NeuralNetwork {
private:
    // po jednej wadze na wejście (kąt+dystans dla F, H, P) i 1 wyjście (skręt):
    std::vector<float> _weights; 
    float _bias;

public:
    explicit NeuralNetwork(size_t inputCount = Senses::inputCount);

    // oblicza decyzję o skręcie w zakresie -1, 1
    float feedForward(const std::vector<float>& inputs) const;

    //losowa zmiana wag dla nowego pokolenia
    void mutate(float mutationRate, float mutationStrength);

    // kopiowanie wag z innego osobnika
    const std::vector<float>& getWeights() const { return _weights; }
    float getBias() const { return _bias; }
    void setWeights(const std::vector<float>& w, float b) { _weights = w; _bias = b; }
};