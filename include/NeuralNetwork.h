#pragma once
#include <vector>

class NeuralNetwork {
private:
    // dla 2 wejść (kąt, dystans) i 1 wyjścia (skręt):
    std::vector<float> _weights; 
    float _bias;

public:
    NeuralNetwork();

    // oblicza decyzję o skręcie w zakresie -1, 1
    float feedForward(float inputAngle, float inputDist) const;

    //losowa zmiana wag dla nowego pokolenia
    void mutate(float mutationRate, float mutationStrength);

    // kopiowanie wag z innego osobnika
    const std::vector<float>& getWeights() const { return _weights; }
    void setWeights(const std::vector<float>& w, float b) { _weights = w; _bias = b; }
};