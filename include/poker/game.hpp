#pragma once

#include <optional>

namespace poker {
// All inputs are probabilities in [0, 1]. Return nullopt until implemented.
std::optional<double> expected_value(double q, double d); // pots per dealt hand
std::optional<double> worst_case_loss(double d);         // shortfall vs equilibrium
std::optional<double> safe_call(double mean_q, double budget); // budget in [0, 0.25]
}
