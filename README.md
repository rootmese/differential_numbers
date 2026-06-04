# Differential Numbers — C Implementation

> **Companion code for:**
> *"Differential Numbers: A Topological and Computational Framework"*
> Alessandro Silveira (preprint)

---

## What is a Differential Number?

A **Differential Number** is a hybrid computational object that:

- **Evolves continuously** — two coupled angles trace a path on a torus T²
- **Accumulates a latent value** — a *candidate* that changes at every step
- **Collapses discretely** — only when a *topological trigger* fires

The trigger is not a threshold check. It is based on **winding number synchronization** (a homotopy invariant of \(\pi_1(T^2)\)). The object speaks only when global topology says so.

```
Continuous state  →  candidate (latent value)
      ↓  (topological trigger)
Realized value    →  printed as COLLAPSE gen=N val=V
```

---

## File Structure

```
diferecial_number/
├── differential_number.h   # Core library (header‑only, all inline)
├── evolve_macros.h         # DEFINE_EVOLVE macro + evolve_sin example
├── sample.c                # Minimal demo (linear + coupled + sin)
└── examples.c              # Full suite of dynamical examples (§5.1–§5.6)
```

### `differential_number.h`

The entire core library lives here as `static inline` functions.

| Symbol | Kind | Description |
|--------|------|-------------|
| `DifferentialNumber` | `struct` | State: angles, velocities, winding history, candidate, realized, generation |
| `EvolveFunc` | `typedef` | Function pointer type for evolution lambdas |
| `run_differential_number()` | `inline fn` | Simulation driver: evolve → trigger → collapse |
| `evolve_linear()` | `inline fn` | Independent oscillators, candidate = sin(θ₁) + cos(θ₂) |
| `evolve_coupled()` | `inline fn` | Kuramoto coupling, candidate = cos(θ₂ − θ₁) |

### `evolve_macros.h`

Provides the `DEFINE_EVOLVE` macro for defining evolution functions (pseudo‑lambdas) without boilerplate:

```c
#define DEFINE_EVOLVE(name, body) \
    static inline void name(DifferentialNumber* dn, double dt, void* ctx) body

DEFINE_EVOLVE(my_evolve, {
    dn->theta1 += dn->omega1 * dt;
    dn->candidate = sin(dn->theta1);
})
```

---

## The Data Structure

```c
typedef struct {
    double theta1, theta2;      // continuous state — angles on T²
    double omega1, omega2;      // angular velocities
    int    last_w1, last_w2;    // winding number history (trigger detection)
    double candidate;           // latent value — updated every step
    double realized;            // last collapsed value
    unsigned long generation;   // collapse counter
} DifferentialNumber;
```

---

## Topological Trigger

```c
int w1 = (int)(dn->theta1 / TWO_PI);
int w2 = (int)(dn->theta2 / TWO_PI);
int trigger = (w1 == w2) && (w1 != dn->last_w1);
```

- `w1 == w2` — both oscillators have completed the same number of full turns
- `w1 != last_w1` — this is a *new* winding class (the event just happened)

This is a **homotopy‑class condition**, not a distance threshold.

---

## Dynamical Examples (`examples.c`)

| Section | Name | Description |
|---------|------|-------------|
| §5.1 | `evolve_linear` | Synchronized independent oscillators |
| §5.2 | `evolve_coupled` | Kuramoto phase coupling |
| §5.3 | Phase‑Drift | \(\omega_1 \neq \omega_2\), no coupling → **topological silence** (zero collapses) |
| §5.4 | `evolve_chirp` | Frequency sweep — collisions become irregular as \(\omega_1\) grows |
| §5.5 | `evolve_vdp` | Van der Pol non‑linear limit cycle snapshotted at synchrony |
| §5.6 | `evolve_am` | Slow amplitude envelope — candidate tracks instantaneous energy |

---

## Build & Run

### Requirements

- GCC (or any C11‑compatible compiler)
- `libm` (standard math library)

### Compile

```bash
# Full example suite
gcc examples.c -o examples -lm

# Minimal demo
gcc sample.c -o sample -lm
```

### Run

```bash
./examples
./sample
```

### Expected output (excerpt)

```
==================================================
  5.1  Independent Oscillators (Linear)
==================================================
  omega1=1.0  omega2=1.0  theta2_0=0.1
  candidate = sin(theta1) + cos(theta2)

COLLAPSE gen=0  val=0.540302  w=1  t=6.270
COLLAPSE gen=1  val=0.540302  w=2  t=12.550
COLLAPSE gen=2  val=0.540302  w=3  t=18.830

  -> final realized = 0.540302  (generation 3)

==================================================
  5.3  Phase‑Drift  [no collapse expected]
==================================================
  omega1=1.0  omega2=1.5  -- winding numbers drift apart

  -> [topological silence]  no collapse occurred.
```

---

## Design Principles

| Property | Differential Number | Distance Threshold |
|----------|--------------------|--------------------|
| Invariant under deformation | ✅ Yes (homotopy) | ❌ No |
| Depends on global structure | ✅ Yes (winding number) | ❌ No (local) |
| Discrete output | ✅ Integers (\(\mathbb{Z}^2\)) | ❌ Continuous |
| Actually topological | ✅ \(\pi_1(T^2)\) | ❌ No |

---

## Adding a New Evolution Lambda

Create a `.h` or `.c` file and use the macro:

```c
#include "evolve_macros.h"

typedef struct { double my_param; } MyCtx;

DEFINE_EVOLVE(my_custom_evolve, {
    MyCtx* c = ctx ? (MyCtx*)ctx : NULL;
    double p = c ? c->my_param : 1.0;

    dn->theta1 += (dn->omega1 + p * cos(dn->theta2)) * dt;
    dn->theta2 += dn->omega2 * dt;

    // Update the latent candidate value
    dn->candidate = p * sin(dn->theta1 - dn->theta2);
})
```

Then pass it to the simulation engine:

```c
MyCtx ctx = { .my_param = 0.7 };
run_differential_number(&dn, 30.0, 0.01, my_custom_evolve, &ctx);
```

---

## Installation

1. **Clone the repository** (or copy the folder you already have):
   ```bash
   git clone https://github.com/yourname/differential-number.git
   cd differential-number
   ```
2. **Compile** one of the provided examples or your own program using the header‑only library:
   ```bash
   gcc examples.c -o examples -lm   # Full suite
   gcc sample.c -o sample -lm       # Minimal demo
   ```
3. **Run** the binary; no runtime dependencies other than the standard C library.

---

## Usage Example (the minimal demo)

```c
#include "differential_number.h"
#include "evolve_macros.h"

int main(void) {
    DifferentialNumber dn = {
        .theta1 = 0.0, .theta2 = 0.1,
        .omega1 = 1.0, .omega2 = 1.0,
        .last_w1 = 0, .last_w2 = 0,
        .candidate = 0.0, .realized = 0.0,
        .generation = 0
    };

    // Run a short simulation with the linear evolve lambda
    run_differential_number(&dn, 20.0, 0.01, evolve_linear, NULL);
    return 0;
}
```

Compile and execute as shown in the *Build & Run* section to see the first collapse printed to the console.

---

## License

This project is licensed under the **Creative Commons Attribution-NonCommercial 4.0 International (CC BY-NC 4.0)** license.

- ✅ You **may** use, copy, modify, and share this code for **personal, academic, and research** purposes.
- ❌ You **may not** use this code or any derivative work for **commercial purposes** without explicit written permission from the author.
- 📝 Attribution is required: please cite the original paper and link back to this repository.

See the [`LICENSE`](LICENSE) file for the full legal text, or visit:
https://creativecommons.org/licenses/by-nc/4.0/

---

## Contributing

Contributions are welcome! If you would like to extend the library, add new evolution lambdas, or improve documentation:

1. Fork the repository.
2. Create a feature branch (`git checkout -b my‑feature`).
3. Commit your changes with clear messages.
4. Open a pull request targeting the `main` branch.

Please ensure that any new code follows the existing **header‑only, `static inline`** style and that the topological trigger remains unchanged unless a new theoretical variant is explicitly proposed.

---

## Contact

**Alessandro Silveira**
📧 [agsilveira.7@gmail.com](mailto:agsilveira.7@gmail.com)

Feel free to reach out for questions about the paper, the code, or collaboration proposals.

---

## Acknowledgments

- **Alessandro Silveira** – for the original *Differential Numbers* manuscript that inspired this implementation.
- The open‑source community for providing the tooling (`gcc`, `make`, `git`).
- **Computational Topology** researchers whose work on homotopy invariants underpins the trigger mechanism.

---

*Happy coding and enjoy exploring the frontier where topology meets computation!*
