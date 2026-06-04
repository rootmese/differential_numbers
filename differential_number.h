#ifndef __DIFFERENTIAL_NUMBER_H__
#define __DIFFERENTIAL_NUMBER_H__

#include <stdio.h>
#include <math.h>

/* Define 2π using standard M_PI */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define TWO_PI (M_PI * 2)

/*
 * DifferentialNumber
 *
 * Três camadas semânticas:
 *   1. Estado contínuo  – theta1 / theta2 evoluem sempre
 *   2. Candidato        – valor latente, atualizado a cada passo
 *   3. Realizado        – copiado do candidato quando o trigger topológico dispara
 */
typedef struct {
    /* osciladores */
    double theta1, theta2;
    double omega1, omega2;

    /* detecção de sincronização */
    int last_w1, last_w2;

    /* estado em evolução (latente) */
    double candidate;

    /* último valor realizado (collapse) */
    double realized;

    /* quantos collapses já ocorreram */
    unsigned long generation;

} DifferentialNumber;

/* Tipo da função de evolução (pseudo‑lambda) */
typedef void (*EvolveFunc)(DifferentialNumber* dn, double dt, void* context);

/*
 * run_differential_number
 *
 * Itera o tempo, chama a lambda de evolução e dispara o colapso
 * quando a condição topológica (winding numbers sincronizados) é satisfeita.
 */
static inline void run_differential_number(
    DifferentialNumber* dn,
    double t_max,
    double dt,
    EvolveFunc evolve_lambda,
    void* context)
{
    for (double t = 0.0; t < t_max; t += dt) {

        /* 1. Evolução contínua – atualiza ângulos E candidato */
        evolve_lambda(dn, dt, context);

        /* 2. Trigger topológico */
        int w1 = (int)(dn->theta1 / TWO_PI);
        int w2 = (int)(dn->theta2 / TWO_PI);
        int trigger = (w1 == w2) && (w1 != dn->last_w1);
        dn->last_w1 = w1;
        dn->last_w2 = w2;

        /* 3. Colapso – candidato vira valor realizado */
        if (trigger) {
            dn->realized = dn->candidate;
            printf(
                "COLLAPSE generation=%lu  value=%.6f  (w=%d)  t=%.3f\n",
                dn->generation,
                dn->realized,
                w1,
                t);
            dn->generation++;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Lambdas integradas (podem ser movidas para evolve_macros.h)         */
/* ------------------------------------------------------------------ */

/*
 * evolve_linear
 * Candidato = sin(θ₁) + cos(θ₂)  –  combinação suave dos dois ângulos.
 */
static inline void evolve_linear(DifferentialNumber* dn, double dt, void* ctx)
{
    (void)ctx;
    dn->theta1 += dn->omega1 * dt;
    dn->theta2 += dn->omega2 * dt;

    /* valor latente evolui continuamente */
    dn->candidate = sin(dn->theta1) + cos(dn->theta2);
}

/*
 * evolve_coupled
 * Acoplamento de Kuramoto  –  candidato = diferença de fase normalizada.
 */
static inline void evolve_coupled(DifferentialNumber* dn, double dt, void* ctx)
{
    double strength = ctx ? *(double*)ctx : 0.5;
    double diff = dn->theta2 - dn->theta1;
    dn->theta1 += (dn->omega1 + strength * sin( diff)) * dt;
    dn->theta2 += (dn->omega2 + strength * sin(-diff)) * dt;

    /* candidato = grau de coerência de fase */
    dn->candidate = cos(dn->theta2 - dn->theta1);
}

#endif /* DIFFERENTIAL_NUMBER_H */
