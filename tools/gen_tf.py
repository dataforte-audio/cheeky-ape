#!/usr/bin/env python3
"""
Generate src/cheekyape_tf.lib: Faust transfer functions of the linear stages
of the DigiTech Bad Monkey, derived by nodal analysis of the traced circuit
(Virgil Overdrive / freestompboxes trace).

Stages:
  high(xh)  IC1.1 treble cut/boost, HIGH pot between the + and - inputs,
            wiper loaded by C7 47n + R11 1k.
  low(xl)   IC1.2 bass cut/boost, LOW pot between the + and - inputs,
            wiper loaded by C9 470n and the one-transistor gyrator
            (Q2, R14/R15/R16, C10).  The gyrator is solved at its traced DC
            bias (Ie ~ 0.367 mA, beta 200, rpi ~ 14.1 k).
  cab       fixed MIXER-output cab-sim low-pass, based on the DigiTech
            Screamin' Blues speaker-sim stage (the Bad Monkey trace notes
            describe its speaker sim as similar).  The exact Bad Monkey
            speaker-sim values are not public; see README.

Pot positions are the B-taper fractions 0..1 (the measured RhPf tone map
matches B100K for GAIN/LOW/HIGH).  LEVEL uses the A-taper in the .dsp.

Usage: tools/gen_tf.py > src/cheekyape_tf.lib
"""

import sys
import numpy as np
import sympy as sp

s = sp.Symbol("s")
x = sp.Symbol("x")

k, n, u, p = 1e3, 1e-9, 1e-6, 1e-12

# --- Bad Monkey values (designators per the Virgil/PedalPCB trace) ---------
R8, R9, R10, R11 = 5 * k, 5 * k, 100 * k, 1 * k
C6, C7 = 47 * n, 47 * n
R12, R13, C8 = 22 * k, 22 * k, 47 * p
R14, R15, R16 = 10 * k, 1 * k, 100 * k
C9, C10 = 470 * n, 47 * n

# clipper feedback network (IC1.1)
R6, R7, RGAIN, C4, C5 = 1 * k, 10 * k, 100 * k, 220 * p, 220 * n

POT = 100 * k
RMIN = 100.0          # residual wiper/end resistance, keeps the extremes finite
BETA = 200.0
VT = 25.85e-3
IE = 0.3667e-3        # Q2 emitter DC current from the traced bias
GM = IE / VT
RPI = BETA / GM

# --- cab sim values (Screamin' Blues speaker-sim stage) --------------------
R72 = R73 = 10 * k
C41, C43 = 15 * n, 2.2 * n
R74 = R75 = 3.32 * k
C36, C44 = 10 * n, 2.2 * n


def poly_BA(expr):
    num, den = sp.fraction(sp.cancel(sp.together(expr)))
    num = sp.Poly(sp.expand(num), s)
    den = sp.Poly(sp.expand(den), s)
    B = list(reversed(num.all_coeffs()))
    A = list(reversed(den.all_coeffs()))
    return B, A


def solve_stage(elements, nodes, unknowns, opamp, extra=None):
    V = {nd: sp.Symbol("V_" + nd) for nd in nodes}
    V["gnd"] = 0
    V["in"] = 1
    eqs = []
    for nd in unknowns:
        e = 0
        for kind, a, b, val in elements:
            Y = (1 / val) if kind == "R" else s * val
            if a == nd:
                e += Y * (V[a] - V[b])
            elif b == nd:
                e += Y * (V[b] - V[a])
        if extra is not None and nd == extra[0]:
            e += extra[1] * V[nd]
        eqs.append(e)
    pl, mi, o = opamp
    eqs.append(V[pl] - V[mi])
    sol = sp.solve(eqs, [V[nd] for nd in unknowns] + [V[o]], dict=True)[0]
    return sol[V[o]]


def gyrator_y():
    """Input admittance of the one-transistor gyrator at the LOW wiper node."""
    zc = 1 / (s * C10)
    a = 1 / zc + 1 / R16 + 1 / RPI
    b = -1 / RPI
    c = -(BETA + 1) / RPI
    d = 1 / R15 + 1 / R14 + (BETA + 1) / RPI
    det = a * d - b * c
    vb = ((1 / zc) * d - b * (1 / R15)) / det
    ve = (a * (1 / R15) - c * (1 / zc)) / det
    return sp.cancel(sp.together((1 - vb) / zc + (1 - ve) / R15))


def stage_high():
    el = [
        ("R", "in", "P", R8),
        ("C", "P", "gnd", C6),
        ("R", "P", "gnd", R10),
        ("R", "P", "W", x * POT + RMIN),
        ("R", "W", "M", (1 - x) * POT + RMIN),
        ("C", "W", "K", C7),
        ("R", "K", "gnd", R11),
        ("R", "M", "O", R9),
    ]
    return poly_BA(solve_stage(el, ["in", "P", "W", "K", "M", "O"], ["P", "W", "K", "M"], ("P", "M", "O")))


def stage_low():
    yg = gyrator_y()
    el = [
        ("R", "in", "P", R12),
        ("R", "P", "W", x * POT + RMIN),
        ("R", "W", "M", (1 - x) * POT + RMIN),
        ("C", "W", "B", C9),
        ("R", "M", "O", R13),
        ("C", "M", "O", C8),
    ]
    return poly_BA(solve_stage(el, ["in", "P", "W", "B", "M", "O"], ["P", "W", "B", "M"], ("P", "M", "O"), extra=("B", yg)))


def stage_clipfb():
    """Linear feedback voltage u = Vin * Zf/Zg for the clipper, with
    Zf = Rf || 1/(s C4) and Zg = R6 + 1/(s C5).  The diode pair across
    the feedback network then clamps u statically (see the .dsp)."""
    Rf = R7 + x * RGAIN + RMIN
    H = sp.cancel(sp.together(Rf * s * C5 / ((1 + s * Rf * C4) * (1 + s * R6 * C5))))
    return poly_BA(H)


def stage_cab():
    # First stage: unity-gain Sallen-Key low-pass (R72/R73/C41/C43).
    num1 = sp.Integer(1)
    den1 = (1 + s * C43 * (R72 + R73) + s ** 2 * R72 * R73 * C41 * C43)
    # Second stage: passive R74/C36/R75/C44 low-pass into U3-B's buffer.
    # R76 sits in front of the JFET-like high-Z input and carries no signal
    # current; C42 is a compensation cap and is not in the audio transfer.
    D, E, O = sp.symbols("D E O")
    eqD = (D - 1) / R74 + D * s * C36 + (D - E) / R75
    eqE = (E - D) / R75 + E * s * C44
    E = sp.solve([eqD, eqE], [D, E], dict=True)[0][E]
    H = sp.cancel(sp.together(num1 / den1 * E))
    return poly_BA(H)


def bilinear_matrix(N):
    z = sp.Symbol("z")
    M = [[0] * (N + 1) for _ in range(N + 1)]
    for kk in range(N + 1):
        poly = sp.Poly(sp.expand((1 - z) ** kk * (1 + z) ** (N - kk)), z)
        for j in range(N + 1):
            M[j][kk] = int(poly.coeff_monomial(z ** j))
    return M


def fexpr(e):
    e = sp.expand(e)
    e = sp.horner(e)
    return sp.ccode(sp.N(e, 17))


def pad(L, N):
    return list(L) + [sp.Integer(0)] * (N + 1 - len(L))


def emit_stage(name, args, doc, B, A, fixed=False):
    N = max(len(B), len(A)) - 1
    B, A = pad(B, N), pad(A, N)
    # Normalize the whole stage by the largest coefficient at x=1/2 so the
    # emitted expressions stay in a sane numeric range.
    scale = max(abs(float(sp.N(b.subs(x, sp.Rational(1, 2))))) for b in B + A)
    if scale == 0:
        sys.exit("%s: zero transfer function" % name)
    B = [sp.simplify(b / scale) for b in B]
    A = [sp.simplify(a / scale) for a in A]
    M = bilinear_matrix(N)
    out = ["// %s" % doc]
    sig = ", ".join(args)
    if fixed:
        out.append("%s = fi.iir((%s), (%s)) with {" % (
            name,
            ", ".join("b%d/a0" % j for j in range(N + 1)),
            ", ".join("a%d/a0" % j for j in range(1, N + 1))))
    else:
        out.append("%s(%s) = fi.iir((%s), (%s)) with {" % (
            name, sig,
            ", ".join("b%d/a0" % j for j in range(N + 1)),
            ", ".join("a%d/a0" % j for j in range(1, N + 1))))
    out.append("    c = 2.0*ma.SR;")
    var = sp.Symbol(args[0]) if args else None
    B = [b.subs(x, var) if var is not None else b for b in B]
    A = [a.subs(x, var) if var is not None else a for a in A]
    for kk in range(N + 1):
        out.append("    B%d = %s;" % (kk, fexpr(B[kk])))
    for kk in range(N + 1):
        out.append("    A%d = %s;" % (kk, fexpr(A[kk])))
    for kk in range(1, N + 1):
        out.append("    c%d = %s;" % (kk, "*".join(["c"] * kk)))
    for j in range(N + 1):
        tb, ta = [], []
        for kk in range(N + 1):
            mjk = M[j][kk]
            if mjk == 0:
                continue
            ck = "" if kk == 0 else "*c%d" % kk
            tb.append("(%d)*B%d%s" % (mjk, kk, ck))
            ta.append("(%d)*A%d%s" % (mjk, kk, ck))
        out.append("    b%d = %s;" % (j, " + ".join(tb)))
        out.append("    a%d = %s;" % (j, " + ".join(ta)))
    out.append("};")
    out.append("")
    return "\n".join(out), B, A, N


def check_stability(name, B, A, N):
    B = list(B) + [sp.Integer(0)] * (N + 1 - len(B))
    A = list(A) + [sp.Integer(0)] * (N + 1 - len(A))
    M = bilinear_matrix(N)
    worst = 0.0
    for sr in (44100.0, 48000.0, 96000.0, 192000.0):
        c = 2.0 * sr
        for xv in np.linspace(0, 1, 21):
            b = np.zeros(N + 1)
            a = np.zeros(N + 1)
            for j in range(N + 1):
                for kk in range(N + 1):
                    b[j] += M[j][kk] * float(sp.N(B[kk].subs(x, xv))) * c ** kk
                    a[j] += M[j][kk] * float(sp.N(A[kk].subs(x, xv))) * c ** kk
            if abs(a[0]) < 1e-300:
                continue
            roots = np.roots(a)
            r = float(np.max(np.abs(roots)))
            if r > worst:
                worst = r
    print("// %s max pole radius %.6f" % (name, worst), file=sys.stderr)
    if worst >= 0.99999:
        sys.exit("%s unstable (pole radius %.6f)" % (name, worst))


def main():
    hdr = """// GENERATED by tools/gen_tf.py -- do not edit by hand.
//
// Linear stages of the DigiTech Bad Monkey, solved by nodal analysis of the
// traced circuit (Virgil Overdrive / freestompboxes).  Each function takes
// the B-taper pot fraction (0..1) and discretizes H(s) with the bilinear
// transform at run time.

fi = library("filters.lib");
ma = library("maths.lib");
"""
    parts = [hdr]
    Bf, Af = stage_clipfb()
    Nf = max(len(Bf), len(Af)) - 1
    check_stability("clipfb", Bf, Af, Nf)
    txt, _, _, _ = emit_stage("clipfb", ["pg"],
        "IC1.1 clipper: linear feedback voltage u (Rf || C4 over R6 + C5)",
        Bf, Af)
    parts.append(txt)
    Bh, Ah = stage_high()
    Nh = max(len(Bh), len(Ah)) - 1
    check_stability("high", Bh, Ah, Nh)
    txt, _, _, _ = emit_stage("high", ["xh"],
        "IC1.1 HIGH stage: treble cut/boost (B100K between the op-amp inputs)",
        Bh, Ah)
    parts.append(txt)
    Bl, Al = stage_low()
    Nl = max(len(Bl), len(Al)) - 1
    check_stability("low", Bl, Al, Nl)
    txt, _, _, _ = emit_stage("low", ["xl"],
        "IC1.2 LOW stage: bass cut/boost around the 107 Hz gyrator (B100K)",
        Bl, Al)
    parts.append(txt)
    Bc, Ac = stage_cab()
    Nc = max(len(Bc), len(Ac)) - 1
    check_stability("cab", Bc, Ac, Nc)
    txt, _, _, _ = emit_stage("cab", [],
        "MIXER-output cab sim: Screamin' Blues-style 4th-order low-pass",
        Bc, Ac, fixed=True)
    parts.append(txt)
    sys.stdout.write("\n".join(parts))
    print("// high order %d, low order %d, cab order %d" % (Nh, Nl, Nc), file=sys.stderr)


if __name__ == "__main__":
    main()
