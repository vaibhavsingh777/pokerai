#include "poker/game.hpp"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

double probability(const char* input, double limit = 1.0) {
    std::size_t end;
    double value = std::stod(input, &end);
    if (input[end] || !std::isfinite(value) || value < 0 || value > limit)
        throw std::invalid_argument("out of range");
    return value;
}

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: pokerai q d budget\n";
        return 2;
    }
    double q, d, budget;
    try {
        q = probability(argv[1]);
        d = probability(argv[2]);
        budget = probability(argv[3], 0.25);
    } catch (const std::exception&) {
        std::cerr << "Expected q and d in [0,1], budget in [0,0.25]\n";
        return 2;
    }
    auto print = [](const char* key, std::optional<double> result) {
        std::cout << key << '=';
        if (!result) std::cout << "TODO";
        else if (!std::isfinite(*result)) std::cout << "INVALID";
        else std::cout << std::setprecision(15) << *result;
        std::cout << '\n';
    };
    print("ev", poker::expected_value(q, d));
    print("loss", poker::worst_case_loss(d));
    print("call", poker::safe_call(q, budget));
}
