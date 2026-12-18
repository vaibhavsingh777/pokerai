#include "poker/game.hpp"
#include <cmath>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    const std::string_view group = argc > 1 ? argv[1] : "";
    int failed = 0, pending = 0, passed = 0;
    auto check = [&](const char* name, std::optional<double> value, double expected) {
        if (std::string_view(name).substr(0, group.size()) != group) return;
        if (!value) {
            ++pending;
            std::cout << "TODO " << name << '\n';
        } else if (std::abs(*value - expected) <= 1e-10) {
            ++passed;
            std::cout << "PASS " << name << '\n';
        } else {
            ++failed;
            std::cout << "FAIL " << name << " expected " << expected
                      << ", got " << *value << '\n';
        }
    };
    using namespace poker;
    check("EV: never bluff, always fold", expected_value(0, 0), 0.5);
    check("EV: never bluff, always call", expected_value(0, 1), 0);
    check("EV: always bluff, always fold", expected_value(1, 0), 0);
    check("EV: always bluff, always call", expected_value(1, 1), 0.5);
    check("EV: equilibrium", expected_value(0.5, 0.5), 0.25);
    check("EV: mixed strategies", expected_value(0.8, 0.7), 0.31);
    check("Loss: equilibrium", worst_case_loss(0.5), 0);
    check("Loss: always fold", worst_case_loss(0), 0.25);
    check("Loss: frequent calls", worst_case_loss(0.7), 0.1);
    check("Policy: zero budget", safe_call(0.9, 0), 0.5);
    check("Policy: indifferent", safe_call(0.5, 0.2), 0.5);
    check("Policy: underbluffer", safe_call(0.2, 0.05), 0.4);
    check("Policy: overbluffer", safe_call(0.8, 0.05), 0.6);
    check("Policy: full budget", safe_call(1, 0.25), 1);
    std::cout << passed << " passed, " << failed << " failed, " << pending << " pending\n";
    return failed || pending || !passed;
}
