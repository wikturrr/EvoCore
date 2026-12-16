#pragma once
#include <vector>
#include <cstddef>
#include "Types.h"

// Sieć z jedną warstwą ukrytą:
//   ukryty[j] = tanh(b1[j] + suma_i(wejście[i] * w1[j][i]))
//   wyjście[o] = tanh(b2[o] + suma_j(ukryty[j] * w2[o][j]))
// Wyjścia: [0] skręt (-1 lewo .. 1 prawo), [1] prędkość (-1 stój .. 1 pełna)
// Warstwa ukryta pozwala na reguły typu "jeśli drapieżnik blisko - uciekaj, inaczej jedz",
// których pojedynczy neuron na wyjście nie potrafi wyrazić.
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
    // false, gdy liczba parametrów nie pasuje do tej sieci
    bool setParams(const std::vector<float>& params);
    static size_t paramCount(size_t inputs) {
        return hiddenCount * inputs + hiddenCount + outputCount * hiddenCount + outputCount;
    }
};
