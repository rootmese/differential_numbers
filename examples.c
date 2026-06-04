/*
 * examples.c
 *
 * Dynamical examples for Differential Numbers - companion to:
 *   "Differential Numbers: A Topological and Computational Framework"
 *   Alessandro Silveira (preprint)
 *
 * Build:
 *   gcc examples.c -o examples.exe -lm
 *   ./examples.exe
 *
 * Sections:
 *   5.1  Independent Oscillators (Linear)
 *   5.2  Kuramoto Coupling
 *   5.3  Phase-Drift  (omega1 != omega2) -> never collapses
 *   5.4  Chirp        (omega increases over time)
 *   5.5  Van der Pol  (non-linear limit-cycle oscillator)
 *   5.6  Modulated Amplitude
 */

#include <stdio.h>
#include "differential_number.h"
#include "evolve_macros.h"

/* ------------------------------------------------------------------ */
/* Helper: pretty section header                                       */
/* ------------------------------------------------------------------ */
static void section(const char* title) {
    printf("\n");
    printf("==================================================\n");
    printf("  %s\n", title);
    printf("==================================================\n");
}

/* ------------------------------------------------------------------ */
/* Helper: reset state between examples                                */
/* ------------------------------------------------------------------ */
static void dn_reset(DifferentialNumber* dn,
                     double theta1_0, double theta2_0,
                     double omega1,   double omega2)
{
    dn->theta1     = theta1_0;
    dn->theta2     = theta2_0;
    dn->omega1     = omega1;
    dn->omega2     = omega2;
    dn->last_w1    = 0;
    dn->last_w2    = 0;
    dn->candidate  = 0.0;
    dn->realized   = 0.0;
    dn->generation = 0;
}

/* ------------------------------------------------------------------ */
/* 5.4  Chirp Oscillator                                               */
/*      omega1 increases linearly (frequency sweep).                   */
/*      Context: pointer to ChirpCtx with the chirp rate (rad/s^2).   */
/*      Candidate = sin(theta1) * sin(theta2)                          */
/* ------------------------------------------------------------------ */
typedef struct { double rate; } ChirpCtx;

DEFINE_EVOLVE(evolve_chirp, {
    ChirpCtx* c = ctx ? (ChirpCtx*)ctx : NULL;
    double rate = c ? c->rate : 0.05;

    dn->omega1 += rate * dt;      /* omega1 sweeps up */
    dn->theta1 += dn->omega1 * dt;
    dn->theta2 += dn->omega2 * dt;

    dn->candidate = sin(dn->theta1) * sin(dn->theta2);
})

/* ------------------------------------------------------------------ */
/* 5.5  Van der Pol Oscillator                                         */
/*      x'' - mu*(1-x^2)*x' + x = 0  approximated in angle-space:    */
/*        dtheta1/dt = omega1 + mu*(1 - sin^2(theta1))*cos(theta1)    */
/*      theta2 is a reference clock.                                   */
/*      Candidate = sin(theta1) (VdP waveform snapshot)               */
/* ------------------------------------------------------------------ */
typedef struct { double mu; } VdPCtx;

DEFINE_EVOLVE(evolve_vdp, {
    VdPCtx* v = ctx ? (VdPCtx*)ctx : NULL;
    double mu = v ? v->mu : 1.0;

    double s  = sin(dn->theta1);
    double nl = mu * (1.0 - s * s) * cos(dn->theta1);

    dn->theta1 += (dn->omega1 + nl) * dt;
    dn->theta2 += dn->omega2 * dt;

    dn->candidate = s;
})

/* ------------------------------------------------------------------ */
/* 5.6  Amplitude-Modulated Oscillator                                 */
/*      Slow envelope modulates the signal.                            */
/*      Candidate = envelope * sin(theta1) (energy snapshot)          */
/* ------------------------------------------------------------------ */
typedef struct { double mod_freq; } AMCtx;

DEFINE_EVOLVE(evolve_am, {
    AMCtx*  a        = ctx ? (AMCtx*)ctx : NULL;
    double  mod_freq = a ? a->mod_freq : 0.1;

    dn->theta1 += dn->omega1 * dt;
    dn->theta2 += dn->omega2 * dt;

    double envelope  = 0.5 * (1.0 + sin(mod_freq * dn->theta1));
    dn->candidate = envelope * sin(dn->theta1);
})

/* ================================================================== */
int main(void) {

    DifferentialNumber dn;

    /* ---- 5.1  Independent Oscillators (Linear) -------------------- */
    section("5.1  Independent Oscillators (Linear)");
    printf("  omega1=1.0  omega2=1.0  theta2_0=0.1\n");
    printf("  candidate = sin(theta1) + cos(theta2)\n\n");
    dn_reset(&dn, 0.0, 0.1, 1.0, 1.0);
    run_differential_number(&dn, 20.0, 0.01, evolve_linear, NULL);
    printf("\n  -> final realized = %.6f  (generation %lu)\n",
           dn.realized, dn.generation);

    /* ---- 5.2  Kuramoto Coupling ------------------------------------ */
    section("5.2  Kuramoto Coupling");
    printf("  omega1=1.0  omega2=1.03  K=0.8\n");
    printf("  candidate = cos(theta2 - theta1)  [phase coherence]\n\n");
    dn_reset(&dn, 0.0, 0.1, 1.0, 1.03);
    double K = 0.8;
    run_differential_number(&dn, 40.0, 0.01, evolve_coupled, &K);
    printf("\n  -> final realized = %.6f  (generation %lu)\n",
           dn.realized, dn.generation);

    /* ---- 5.3  Phase-Drift (topological silence) ------------------- */
    section("5.3  Phase-Drift  [no collapse expected]");
    printf("  omega1=1.0  omega2=1.5  -- winding numbers drift apart\n\n");
    dn_reset(&dn, 0.0, 0.1, 1.0, 1.5);
    run_differential_number(&dn, 20.0, 0.01, evolve_linear, NULL);
    if (dn.generation == 0)
        printf("  -> [topological silence]  no collapse occurred.\n");
    else
        printf("  -> final realized = %.6f  (generation %lu)\n",
               dn.realized, dn.generation);

    /* ---- 5.4  Chirp Oscillator ------------------------------------ */
    section("5.4  Chirp Oscillator");
    printf("  omega1 sweeps from 0.8, omega2=1.0  rate=0.02\n");
    printf("  candidate = sin(theta1) * sin(theta2)\n\n");
    dn_reset(&dn, 0.0, 0.1, 0.8, 1.0);
    ChirpCtx chirp = { .rate = 0.02 };
    run_differential_number(&dn, 30.0, 0.01, evolve_chirp, &chirp);
    printf("\n  -> final realized = %.6f  (generation %lu)  omega1_final=%.3f\n",
           dn.realized, dn.generation, dn.omega1);

    /* ---- 5.5  Van der Pol ----------------------------------------- */
    section("5.5  Van der Pol Non-linear Oscillator");
    printf("  mu=1.5  omega1=1.0  omega2=1.0\n");
    printf("  candidate = sin(theta1)  [VdP waveform snapshot]\n\n");
    dn_reset(&dn, 0.1, 0.0, 1.0, 1.0);
    VdPCtx vdp = { .mu = 1.5 };
    run_differential_number(&dn, 40.0, 0.01, evolve_vdp, &vdp);
    printf("\n  -> final realized = %.6f  (generation %lu)\n",
           dn.realized, dn.generation);

    /* ---- 5.6  Amplitude Modulation -------------------------------- */
    section("5.6  Amplitude-Modulated Oscillator");
    printf("  omega1=1.0  omega2=1.0  mod_freq=0.1\n");
    printf("  candidate = envelope * sin(theta1)\n\n");
    dn_reset(&dn, 0.0, 0.1, 1.0, 1.0);
    AMCtx am = { .mod_freq = 0.1 };
    run_differential_number(&dn, 40.0, 0.01, evolve_am, &am);
    printf("\n  -> final realized = %.6f  (generation %lu)\n",
           dn.realized, dn.generation);

    return 0;
}
