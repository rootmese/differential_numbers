#include <stdio.h>
#include "differential_number.h"
#include "evolve_macros.h"

/* Helper: reseta o estado para uma nova rodada sem perder as velocidades */
static inline void dn_reset(DifferentialNumber* dn) {
    dn->theta1 = 0.0;
    dn->theta2 = 0.1;
    dn->last_w1 = 0;
    dn->last_w2 = 0;
    dn->candidate  = 0.0;
    dn->realized   = 0.0;
    dn->generation = 0;
}

int main(void) {
    /* Estado inicial */
    DifferentialNumber dn = {
        .theta1 = 0.0, .theta2 = 0.1,
        .omega1 = 1.0, .omega2 = 1.03,
        .last_w1 = 0,  .last_w2 = 0,
        .candidate  = 0.0,
        .realized   = 0.0,
        .generation = 0
    };

    /* --- 1. Evolução linear ------------------------------------------ */
    printf("=== evolve_linear (omega1=1.0, omega2=1.03) ===\n");
    run_differential_number(&dn, 20.0, 0.01, evolve_linear, NULL);
    printf("Último valor realizado: %.6f  (generation %lu)\n\n",
           dn.realized, dn.generation);

    /* --- 2. Evolução acoplada ----------------------------------------- */
    dn_reset(&dn);
    dn.omega1 = 1.0; dn.omega2 = 1.03;
    printf("=== evolve_coupled (coupling=0.8) ===\n");
    double coupling = 0.8;
    run_differential_number(&dn, 20.0, 0.01, evolve_coupled, &coupling);
    printf("Último valor realizado: %.6f  (generation %lu)\n\n",
           dn.realized, dn.generation);

    /* --- 3. Evolução sinusoidal cruzada (macro lambda) ---------------- */
    dn_reset(&dn);
    dn.omega1 = 1.0; dn.omega2 = 1.0; /* sincronizados para gerar collapses */
    printf("=== evolve_sin (amp=0.5) ===\n");
    double amp = 0.5;
    run_differential_number(&dn, 20.0, 0.01, evolve_sin, &amp);
    printf("Último valor realizado: %.6f  (generation %lu)\n\n",
           dn.realized, dn.generation);

    return 0;
}
