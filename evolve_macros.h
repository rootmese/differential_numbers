#ifndef EVOLVE_MACROS_H
#define EVOLVE_MACROS_H

#include "differential_number.h"

/*
 * DEFINE_EVOLVE(name, body)
 *
 * Macro que gera uma função de evolução inline (pseudo‑lambda).
 * A lambda deve:
 *   - Atualizar theta1 e theta2
 *   - Atualizar dn->candidate com o valor latente desejado
 *
 * Parâmetros disponíveis dentro do body:
 *   DifferentialNumber* dn
 *   double              dt
 *   void*               ctx
 */
#define DEFINE_EVOLVE(name, body) \
    static inline void name(DifferentialNumber* dn, double dt, void* ctx) body

/*
 * evolve_sin
 * Candidato = amplitude modulada por sin(θ₂) e sin(θ₁) cruzados.
 */
DEFINE_EVOLVE(evolve_sin, {
    double amp = ctx ? *(double*)ctx : 1.0;
    dn->theta1 += (dn->omega1 + amp * sin(dn->theta2)) * dt;
    dn->theta2 += (dn->omega2 + amp * sin(dn->theta1)) * dt;

    /* candidato = amplitude instantânea da interferência */
    dn->candidate = amp * (sin(dn->theta1) * cos(dn->theta2));
})

#endif /* EVOLVE_MACROS_H */
