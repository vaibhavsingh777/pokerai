# River-Spot Adverse Selection & Sequential Decision Engine

A zero-dependency **C++17** quantitative decision engine that models Heads-Up No-Limit Texas Hold'em river betting as a sequential **Glosten-Milgrom adverse selection** problem. The engine establishes an exact Nash Equilibrium prior via Counterfactual Regret Minimization (CFR), detects non-stationary opponent regime shifts online using Beta-Binomial inference and Page's CUSUM, blends safe exploitative responses via posterior-variance shrinkage, and evaluates risk-sensitive Kelly/CVaR sizing across variance-reduced duplicate-deal simulations.

Includes a lightweight, **zero-backend WebAssembly (WASM)** browser simulator that runs the compiled C++17 solver client-side for live hand-by-hand inspection—no API server, no heavy graphics.

---

## 1. Decision Science & Quant Finance Framing

A Texas Hold'em river decision (zero cards remaining, pure betting under asymmetric information) serves as a mathematically closed laboratory for market microstructure and sequential decision-making under uncertainty:

| Poker Mechanic | Quant Finance / Decision Science Equivalent |
| :--- | :--- |
| **Opponent Value Bet** | **Informed order flow** (adverse selection / toxic flow) |
| **Opponent Bluff** | **Uninformed / noise flow** (source of positive alpha) |
| **Opponent Tilts or Tightens** | **Non-stationary regime shift** in flow distribution |
| **GTO Prior vs. Exploitative Policy** | **Minimax robust prior vs. alpha tilt** (bias–variance trade-off) |
| **Finite Stack & Bankroll** | **Tail-risk & drawdown control** via Fractional Kelly / $\text{CVaR}_{95\%}$ |

---

## 2. Core Mathematical Pipeline (4-Act Architecture)

### Act 1 — Analytical Nash Prior & C++17 River CFR
* Models discrete pot-relative river actions (`Check/Call`, `Fold`, `0.5x Pot`, `1.0x Pot`, `2.0x Pot`, `All-In`) over a fast `uint64_t` bitmask 5/7-card hand evaluator.
* Solves for the baseline equilibrium strategy $\sigma_{\text{GTO}}$ using alternating-update **Discounted CFR (DCFR)** with Regret Matching+.
* Mathematically verifies numerical convergence against closed-form river indifference ratios for pot $P$ and bet $B$:
  $$\text{Optimal Bluff Ratio} = \frac{B}{P + B}, \qquad \text{Minimum Defense Frequency (MDF)} = \frac{P}{P + B}$$

### Act 2 — Online Regime Detection (Beta-Binomial + Page's CUSUM)
* Maintains conjugate **Beta-Binomial** posteriors over opponent folding and bluffing intensities $\theta$, initialized at the analytical Nash prior so small samples never produce erratic estimates.
* Runs **Page's CUSUM** sequential log-likelihood ratio test over incoming action streams to detect structural breaks (e.g., an opponent suddenly over-folding or tilting):
  $$S_t = \max\!\left(0,\; S_{t-1} + \log\frac{p_1(x_t)}{p_0(x_t)}\right)$$
* Calibrates threshold $h$ to balance in-control false-alarm Average Run Length ($\text{ARL}_0$) against out-of-control detection delay ($\text{ARL}_1$). Crossing $h$ flags a regime shift and exponentially decays stale observations.

### Act 3 — Risk-Bounded Exploitation (Posterior-Variance Shrinkage)
* Avoids naive Best Response over-fitting by shrinking the exploitative policy toward the Nash prior as a function of posterior uncertainty and CUSUM recency (analogous to Black-Litterman blending):
  $$\sigma_{\text{live}} = (1 - \lambda)\,\sigma_{\text{GTO}} + \lambda\,\sigma_{\text{BR}}(\hat{\theta}), \qquad \lambda \in [0, 1]$$
* Enforces a certified upper bound $\epsilon_{\max}$ on worst-case exploitability (`mbb/h`) computed via an Exact Best Response oracle.

### Act 4 — Risk-Sensitive Sizing & Variance-Reduced Backtesting
* Compares risk-neutral EV maximization against **Fractional Kelly** (log-wealth growth) and **$\text{CVaR}_{95\%}$ drawdown-penalized** action selection across finite bankroll trajectories.
* Benchmarks all policies in a **duplicate-deal tournament arena** (antithetic variance reduction: both agents play opposite sides of identical deals) against GTO, tight, maniac, and regime-switching bots.

---

## 3. Lightweight Zero-Backend Frontend Simulator

Instead of maintaining a Python/Node backend or rendering heavy 3D/canvas table graphics, the C++17 core compiles directly to **WebAssembly** via Emscripten (`bindings/wasm_bridge.cpp`).

* **Architecture:** Static client-side web app (`Next.js` static export + `TypeScript` + `Tailwind CSS`) loading `poker_core.wasm` directly in the browser.
* **UI Philosophy:** Minimalist, typography-focused decision terminal—clean card text badges (`Kh Qh`), probability bars, and live diagnostic numbers.
* **What You Can Simulate Live:**
  1. Set board cards, hero hand, pot size, effective stack, and opponent regime profile (Stationary, Tight, Maniac, or Mid-Session Shift).
  2. Step hand-by-hand or run fast 100-hand bursts entirely in-browser.
  3. Inspect live **GTO vs. Adapted action probabilities**, **Action EVs**, **CUSUM statistic $S_t$**, **shrinkage weight $\lambda$**, and **cumulative bankroll curves**.

---

## 4. Repository Folder Structure

```text
river-adverse-selection-engine/
├── CMakeLists.txt                  # Native C++17 build (zero external deps) & WASM target
├── README.md
│
├── include/poker/                  # [HAND-WRITTEN CORE] Modular headers & data structs
│   ├── types.hpp                   # uint64_t card bitmasks, Action enum, RiverState, SolverOutput
│   ├── evaluator.hpp               # 5/7-card hand ranker & showdown equity interface
│   ├── river_game.hpp              # River state machine, discrete sizing & Exact Best Response
│   ├── dcfr.hpp                    # Alternating Discounted CFR solver interface
│   ├── detector.hpp                # Beta-Binomial posterior & Page's CUSUM detector
│   ├── shrinkage.hpp               # Variance-scaled GTO/BR blending & exploitability cap
│   └── risk_sizer.hpp              # Raw EV, Fractional Kelly, and CVaR-95% action selector
│
├── src/                            # [HAND-WRITTEN CORE] Zero-dependency C++17 logic
│   ├── evaluator/
│   │   ├── lookup_tables.hpp       # Precomputed rank tables (generated once by script)
│   │   └── hand_evaluator.cpp      # High-throughput bitmask 5/7-card evaluation
│   ├── game/
│   │   ├── river_game.cpp          # Hold'em river transitions, showdown payoffs, InfoSet arena
│   │   └── best_response.cpp       # Exact Best Response oracle for exploitability bounds
│   ├── solver/
│   │   └── dcfr_solver.cpp         # Allocation-free DCFR hot loop & strategy extraction
│   ├── decision/
│   │   ├── detector.cpp            # Beta-Binomial updates & Page's CUSUM log-likelihood tracker
│   │   ├── shrinkage.cpp           # Adaptive lambda controller & safe policy blending
│   │   └── risk_sizer.cpp          # Kelly log-utility & CVaR tail-drawdown scoring
│   └── main.cpp                    # CLI runner to solve a single river spot & inspect outputs
│
├── bindings/                       # Thin WebAssembly bridge (no backend server)
│   └── wasm_bridge.cpp             # ~60-line Embind export exposing step/solve to JS/TS
│
├── experiments/                    # Quantitative backtesting & CSV metric generation
│   ├── opponents.hpp               # GTO, tight, maniac, and regime-switching opponent bots
│   └── arena.cpp                   # 500K-hand duplicate-deal tournament harness
│
├── tests/                          # Mathematical verification & unit tests
│   ├── test_evaluator.cpp          # Wheel-straight/kicker correctness & throughput benchmark
│   ├── test_nash_exact.cpp         # Proves DCFR matches closed-form Nash ratios (< 0.01% err)
│   └── test_cusum_arl.cpp          # Calibrates CUSUM threshold h for ARL_0 vs. ARL_1
│
├── scripts/                        # Offline utilities (not required at runtime)
│   ├── gen_eval_tables.py          # One-time generator for lookup_tables.hpp
│   └── plot_figures.py             # Generates Pareto frontier, CUSUM trace & drawdown plots
│
└── web/                            # Lightweight static simulator (Next.js + TS + Tailwind)
    ├── public/wasm/                # Compiled poker_core.wasm & poker_core.js
    ├── src/
    │   ├── lib/engine.ts           # Typed wrapper calling the client-side WASM module
    │   ├── components/
    │   │   ├── SpotControls.tsx    # Text-based board, stack, pot & opponent regime selector
    │   │   ├── PolicyTable.tsx     # GTO vs. Adapted action probabilities & EV readouts
    │   │   └── DiagnosticsPanel.tsx# Live CUSUM trace, lambda gauge & bankroll chart
    │   └── app/page.tsx            # Single-page minimalist simulation terminal
    └── package.json
```

---

## 5. Build & Run Instructions

### Native C++17 Core & Benchmarks (macOS / Linux)
```bash
# 1. Generate static hand-evaluator lookup tables (one-time)
python3 scripts/gen_eval_tables.py

# 2. Configure and compile with native optimizations
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# 3. Run mathematical verification & speed tests
ctest --test-dir build --output-on-failure

# 4. Run 500K-hand duplicate-deal backtest & generate plots
./build/arena --hands 500000 --seed 42 --out results/backtest.csv
python3 scripts/plot_figures.py --input results/backtest.csv --out results/figures/
```

### Zero-Backend WebAssembly Simulator (Optional Static Frontend)
```bash
# 1. Compile the exact C++17 core to client-side WASM using Emscripten
emcmake cmake -B build-wasm -DBUILD_WASM=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-wasm -j
cp build-wasm/poker_core.{js,wasm} web/public/wasm/

# 2. Run the static frontend locally (or deploy web/out to Vercel / GitHub Pages)
cd web && npm install && npm run dev
```

---

## 6. Verification Gates & Target Metrics

*(Update bracketed targets with exact logged outputs after running `ctest` and `./build/arena`.)*

| Metric | Module / Test | Target Benchmark |
| :--- | :--- | :--- |
| Hand Evaluation Throughput | `tests/test_evaluator.cpp` | `[25M+]` evals/sec (single-threaded) |
| Analytical Nash Convergence Error | `tests/test_nash_exact.cpp` | `< [0.01%]` vs. closed-form $B/(P+B)$ |
| In-Control False-Alarm Rate ($\text{ARL}_0$) | `tests/test_cusum_arl.cpp` | `> [500]` hands |
| Out-of-Control Detection Delay ($\text{ARL}_1$) | `tests/test_cusum_arl.cpp` | `~[20–25]` hands |
| Exploitative Gain vs. Regime-Switching Bots | `experiments/arena.cpp` | `[+30 to +40 mbb/h]` over pure GTO |
| 95th-Percentile Drawdown Reduction (CVaR/Kelly) | `experiments/arena.cpp` | `[-25% to -30%]` vs. raw EV sizing |

---

## 7. Expected Resume Pointers (1-Line Format)

**River Adverse Selection & Sequential Decision Engine | Self Project (Dec ’26 - Jan ’27)**
- Modeled Hold’em river betting as adverse selection in C++17, matching analytical Nash equilibria within `[0.01%]`
- Built Beta-Binomial and Page’s CUSUM detectors, flagging opponent shifts in `[22 hands]` at `[500+]` false-alarm ARL0
- Engineered variance-shrinkage exploitation, gaining `[+34 mbb/h]` over Nash under a strict worst-case exploitability cap
- Backtested Kelly/CVaR sizing across `[500K]` duplicate hands, cutting tail drawdowns `[28%]` with a WASM browser simulator
