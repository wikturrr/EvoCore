#pragma once
#include <vector>
#include <cstddef>
#include "Types.h"


class NeuralNetwork {
public:
    static constexpr size_t hiddenCount = 8;
    static constexpr size_t outputCount = 2;

private:
    size_t _inputs;
    std::vector<float> _w1; // hiddenCount x _inputs (wierszami: neuron ukryty po neuronie)
    std::vector<float> _b1; // hiddenCount
    std::vector<float> _w2; // outputCount x hiddenCount
    std::vector<float> _b2; // outputCount

public:
    explicit NeuralNetwork(size_t inputCount = Senses::inputCount);

    // decyzje w zakresie [-1, 1]: [0] skręt, [1] prędkość;
    // gdy hidden != nullptr, zapisuje tam też aktywacje warstwy ukrytej (do podglądu)
    std::vector<float> feedForward(const std::vector<float>& inputs, std::vector<float>* hidden = nullptr) const;

    //losowa zmiana wag dla nowego pokolenia
    void mutate(float mutationRate, float mutationStrength);

    size_t inputCount() const { return _inputs; }
    const std::vector<float>& w1() const { return _w1; }
    const std::vector<float>& b1() const { return _b1; }
    const std::vector<float>& w2() const { return _w2; }
    const std::vector<float>& b2() const { return _b2; }

    // wszystkie parametry jednym ciągiem (w1, b1, w2, b2) - do zapisu w pliku
    std::vector<float> getParams() const;
    bool setParams(const std::vector<float>& params);
    static size_t paramCount(size_t inputs) {
        return hiddenCount * inputs + hiddenCount + outputCount * hiddenCount + outputCount;
    }
};
