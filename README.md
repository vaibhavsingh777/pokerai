# PokerAI | Hand coding the entire engine in cpp because why not?

**Status** · The C++ scaffold, local browser interface and starter tests are ready. The model and research experiments are pending.

A hand-written C++17 experiment in sequential decision-making under incomplete information. A bettor changes how often they bluff. The defender sees every bet and check, but learns the bettor's hand only after calling.

**Research question** · How much can the defender gain by learning from past actions if each decision must stay within a fixed loss budget against a worst-case bettor?

The main result will be a plot of **average gain over equilibrium versus worst-case loss budget**, with uncertainty intervals. A second plot will show how quickly the defender adapts after a change in bluff frequency.

## Run your first experiment

The first version models **one river decision**. The cards have already been reduced to two possible outcomes: your bluff catcher beats a weak hand and loses to a strong one. There are no flop, turn, river or hole-card inputs. A card-based version would also need an opponent range and a way to estimate how often that range beats your hand.

You build **one executable from multiple C++ files**. From the repository root, with a C++17 compiler and Make installed, run:

```sh
make
./build/pokerai 0.80 0.70 0.05
```

The arguments in order are the opponent's bluff frequency **among weak hands**, your call frequency **when facing a bet**, and your allowed worst-case shortfall in pots per dealt hand. The first two range from 0 to 1 and the budget ranges from 0 to 0.25.

The first two outputs evaluate your chosen call rate. The third recommends a separate call rate using the supplied q as an estimate. In the later simulation, the learner must supply its own estimate from observations.

| Output | Before implementation | Expected for the example |
|---|---|---|
| Expected payoff | ev=TODO | ev=0.31 |
| Worst-case shortfall | loss=TODO | loss=0.1 |
| Suggested call frequency | call=TODO | call=0.6 |

Here the chosen 70% call rate exceeds the loss budget. Compare it with 60% by changing the second argument. These are analytical expectations, so repeating an input should give the same result.

### Where to write code

```text
.
├── Makefile                 Build and test commands
├── include/poker/game.hpp   Function declarations and units
├── src/
│   ├── game.cpp             Your payoff and worst-case loss functions
│   └── policy.cpp           Your constrained call policy
├── app/
│   ├── main.cpp             CLI argument parsing and output
│   └── server.py            Local browser-to-CLI bridge
├── tests/test_game.cpp      14 starter checks with fixed expected values
├── web/                     HTML, CSS and JavaScript controls
├── experiments/             Future seeded simulation runner
├── results/                 Generated data and plots
└── build/                   Generated executables
```

1. Start in [src/game.cpp](src/game.cpp). Replace the first `return std::nullopt;` with your implementation of `expected_value`. Return a double. The optional return type distinguishes unfinished work from a valid zero payoff.
2. Run `make test GROUP=EV`. It rebuilds the test executable. Aim for six passes. Check the payoff table below if a case fails.
3. Implement `worst_case_loss` and run `make test GROUP=Loss`. Then implement `safe_call` in [src/policy.cpp](src/policy.cpp) and run `make test GROUP=Policy`.
4. Run `make test` for all 14 checks. Pending or failed checks give a nonzero exit status. Add your own tests as you go.
5. Run `make` to update the CLI after edits. New .cpp files under src/ are compiled automatically. Keep main functions outside src/.

### Browser interface

Run `make web` with Python 3 installed, then open [River lab](http://127.0.0.1:8080). Pick a preset or move the sliders and click **Run C++ model**. The page shows the equivalent terminal command. Python passes inputs to the compiled program and returns its output. All model calculations belong in C++.

Leave the server running. After editing C++, run `make` in a second terminal and click **Run C++ model** again. Stop the server with Ctrl+C.

## The game

Start with a single river decision. The defender holds a bluff catcher. Each hand is independent given the bettor's current strategy.

- The pot is one unit. The only legal bet is one unit. Payoffs below are the defender's net change from the decision point, excluding sunk contributions.
- Chance gives the bettor a strong or weak hand with equal probability. Only the bettor sees it.
- A strong hand always bets. A weak hand bets with probability `q` and otherwise checks.
- Facing a bet, the defender calls with probability `d` and otherwise folds. A check ends the hand without revealing the private cards to the learner.

| Bettor's hand | Check | Bet → fold | Bet → call |
|---|---:|---:|---:|
| Strong | unavailable | 0 | −1 |
| Weak | +1 | 0 | +2 |

The bettor receives the remaining share of the original pot. This is a constant-sum game. The restricted action set makes the worst case computable by hand and gives the C++ solver an independent correctness check.

### Derive before coding

The defender's expected payoff per dealt hand is

$$
V(q,d) = \tfrac12(1-q) + \tfrac12 d(2q-1).
$$

At equilibrium, `q = 1/2` makes the defender indifferent between calling and folding. Meanwhile, `d = 1/2` makes the weak bettor indifferent between betting and checking. The defender's game value is **0.25 pot units per hand**.

Three probabilities worth keeping separate at equilibrium:

| Quantity | Probability |
|---|---:|
| Bet given a weak hand | 1/2 |
| Bet on a random hand | 3/4 |
| Weak hand given a bet | 1/3 |

Implement tabular counterfactual regret minimization (CFR) for both players. Compare the **average strategy** with the analytical solution. Plot the best-response gap against iterations and document the averaging convention. For this game the gap is `max_d V(q,d) − min_q V(q,d)`.

## Learning from incomplete feedback

The experiment assumes a known, fixed strong-hand probability. This matters because it lets the defender estimate bluffing from public actions alone.

| Observation | Likelihood given q |
|---|---:|
| Check | (1 − q) / 2 |
| Bet, then fold | (1 + q) / 2 |
| Bet, then call and see strong | 1 / 2 |
| Bet, then call and see weak | q / 2 |

These are likelihoods for the observed evidence, omitting the defender's own action probability, which is fixed given its information. A folded bet contributes evidence even though the hand stays hidden.

Maintain a posterior over a small grid of possible values of `q`. Start with a uniform prior. Compare two versions of the learner:

1. **Public actions only** uses bet or check on every hand, ignoring revealed cards.
2. **All available evidence** uses the table above, with one update per hand.

Choose the call policy from **past hands only**. The policy specifies what to do if a bet arrives. Update the posterior after the hand ends. Keep the simulator's private state separate from the learner's observation type.

For changing opponents, compare full-history inference with a rolling window. Tune the window on development runs and freeze it before evaluation. Study why a single Beta posterior over `q` is insufficient when folded bets enter the likelihood.

**Limitation** · If the strong-hand frequency also changes, a rising bet rate alone cannot distinguish stronger cards from more bluffing. Test this assumption by changing the deal distribution in a separate stress test if time permits.

## A measurable safety constraint

For each proposed call probability, compute the defender's worst-case shortfall from equilibrium:

$$
L(d) = 0.25 - \min_{q \in [0,1]} V(q,d)
     = \tfrac12 |d-0.5|.
$$

The minimum occurs at an endpoint because the payoff is linear in `q`. Verify both endpoints independently in tests.

Given a budget `ε` in pot units per dealt hand, maximize posterior expected payoff subject to `L(d) ≤ ε`. Derive the feasible interval for `d` and use the equilibrium policy to break ties. Sweep `ε` from 0 to 0.25.

The bound is on **conditional expected payoff per dealt hand** under the stated game assumptions. It does not cap realized losses, drawdowns, or losses in unrestricted Hold'em. Check the bound on every deployed policy, including immediately after a regime change.

## Experiment design

| Opponent | Weak-hand betting probability |
|---|---|
| Equilibrium | 0.5 |
| Underbluffer | 0.2 |
| Overbluffer | 0.8 |
| Sudden switch | 0.2 → 0.8 halfway through a run, then repeat with the order reversed |
| Mild switch | 0.4 → 0.6 halfway through a run, then repeat with the order reversed |

Compare the equilibrium defender, an unconstrained learner, the budget-constrained learner, and an oracle that knows the current `q`. Give the oracle the same budget when measuring the cost of learning. The learner never sees the switch time.

- **Paired simulation** · Start with 100 independent seeds and 10,000 hands per seed. Share each seed's deals, bettor random draws and defender random draws across policies. Generate draws independently of which action branches execute.
- **Primary metric** · Compute each seed's paired payoff difference versus equilibrium in pot units per hand. Report the mean and a 95% confidence interval across independent seeds.
- **Adaptation** · Plot mean call probability around the switch. Measure cumulative expected payoff lost to the budget-matched oracle over the first 200 hands after each switch.
- **Correctness** · Report the maximum analytical budget violation. Compare simulated returns with exact expected returns for fixed policy pairs.
- **Performance** · Measure hands per second for simulation alone and with inference enabled. Record CPU, compiler, build flags, grid size and window length.

A useful result could be that the extra information from showdowns barely helps, or that a short window performs poorly against mild changes. Report both directions of each switch separately.

## Two-week C++ build plan

The engine, inference, tests and experiment runner will be written by hand in C++17 using the standard library. Use Make for builds and tests. Python is optional for plotting exported CSV files.

| Days | Build | Study and verify |
|---|---|---|
| 1–2 | Payoff model, exact expectation and best responses | Conditional probability, indifference, minimax. Check every terminal payoff and both pure responses. |
| 3–4 | Tabular CFR and convergence log | Information sets, counterfactual reach, regret matching, average strategies. Check the gap against the analytical solution. |
| 5–6 | Seeded simulator and observation interface | Random streams, reproducibility, data ownership. Verify that hidden cards never reach the learner after a fold. |
| 7–8 | Grid posterior and rolling window | Likelihoods, log-space normalization, zero likelihoods. Compare small observation sequences with hand calculations. |
| 9–10 | Constrained defender and oracle | Linear optimization, worst-case loss. Test zero budget, maximum budget, ties and abrupt switches. |
| 11–12 | Paired experiments and benchmarks | Confidence intervals, common random numbers, profiling. Freeze settings and run held-out seeds. |
| 13–14 | Figures, short report and clean build | Explain one failure case, reproduce results from a fresh checkout and document exact commands. |

### C++ design challenges

- Represent private game state and public observations with distinct types. Make invalid observations difficult to construct.
- Use fixed-size storage for the game tree and regret tables. Allocate posterior and history buffers once, then profile the hot loop.
- Keep exact payoff calculations independent of sampled game transitions so the two implementations can catch each other's mistakes.
- Run tests under address and undefined-behavior sanitizers. Benchmark an optimized build separately.

## Definition of done

- [ ] A clean checkout builds and runs the test suite with documented commands.
- [ ] The equilibrium derivation, CFR convergence curve and exact best-response checks agree.
- [ ] One reproducible experiment command exports per-seed results and configuration.
- [ ] The gain-versus-budget and adaptation plots include uncertainty across seeds.
- [ ] A short technical report explains the assumptions, results, limitations and one failed approach.

**Scope rule** · If time runs short, keep the analytical baseline, simulator, constrained learner and paired evaluation. Defer CFR convergence experiments first. Full card evaluation, multiple bet sizes, CUSUM, bankroll optimization and card-based play are future extensions.
