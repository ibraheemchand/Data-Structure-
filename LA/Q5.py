import numpy as np
import sympy as sp
import matplotlib.pyplot as plt
import ipywidgets as widgets
from IPython.display import display, clear_output

np.set_printoptions(precision=4, suppress=True)


# --- Helpers ---
def char_to_num(c):
    return 26 if c == ' ' else ord(c) - ord('A')

def num_to_char(n):
    n = int(round(n)) % 27
    return ' ' if n == 26 else chr(n + ord('A'))

def to_text(nums):
    return ''.join(num_to_char(n) for n in nums)

def r4(v):
    return np.round(np.asarray(v, dtype=float), 4).tolist()

def vec(sym_vec):
    return np.array(sym_vec, dtype=float).flatten()

def proj(u, onto):
    return (u @ onto) / (onto @ onto) * onto

def R(deg):
    c, s = np.cos(np.radians(deg)), np.sin(np.radians(deg))
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])

def T(h, k):
    return np.array([[1, 0, h], [0, 1, k], [0, 0, 1]])

def xy(v):
    return f"({v[0]:.4f}, {v[1]:.4f})"


# --- Widgets ---
style = {'description_width': 'initial'}

def islider(value, lo, hi, desc):
    return widgets.IntSlider(value=value, min=lo, max=hi, description=desc, style=style)

def fslider(value, lo, hi, step, desc):
    return widgets.FloatSlider(value=value, min=lo, max=hi, step=step, description=desc, style=style)

def text(value, desc, **kw):
    return widgets.Text(value=value, description=desc, style=style, **kw)

w_p, w_q, w_r = islider(5, 1, 10, 'p:'), islider(4, 1, 10, 'q:'), islider(7, 1, 10, 'r:')
w_sentence = text('LINEAR ALGEBRA IS VERY FUN', 'Q1 Sentence:', layout=widgets.Layout(width='500px'))
w_c1_r = islider(50, 0, 255, 'Q2 Red:')
w_c1_g = islider(40, 0, 255, 'Q2 Green:')
w_c1_b = islider(70, 0, 255, 'Q2 Blue:')
w_L1 = fslider(5.0, 1.0, 15.0, 0.5, 'Q3 L1:')
w_L2 = fslider(4.0, 1.0, 15.0, 0.5, 'Q3 L2:')
w_th1 = fslider(30.0, -180.0, 180.0, 5.0, 'Q3 theta1 (deg):')
w_th2 = fslider(70.0, -180.0, 180.0, 5.0, 'Q3 theta2 (deg):')
w_sx = fslider(4.0, -10.0, 15.0, 0.5, 'Drone Start x:')
w_sy = fslider(7.0, -10.0, 15.0, 0.5, 'Drone Start y:')
w_dx = fslider(5.0, -10.0, 15.0, 0.5, 'Drone Move dx:')
w_dy = fslider(0.0, -10.0, 15.0, 0.5, 'Drone Move dy:')
w_rot = fslider(90.0, -180.0, 180.0, 15.0, 'Drone Turn (deg):')
w_x1 = text('5, 4, 3, 2, 1', 'Q4 x1:')
w_x2 = text('4, 5, 4, 1, 3', 'Q4 x2:')
w_x3 = text('2, 1, 3, 5, 4', 'Q4 x3:')
w_x4 = text('3, 2, 1, 4, 5', 'Q4 x4:')
w_z = text('1, 5, 3, 5, 2', 'Q4 New User z:')


# --- Q1: Secure chat (Hill cipher mod 27) ---
def q1(p, q, r):
    print("\n--- Q1: SECURE CHAT ---")
    K = np.array([[1, p, q], [1, p + 1, q + r], [1, p + 1, q + r + 2]])
    print("Key Matrix K:\n", K)

    print(f"(a) T(e1)={K[:, 0]}, T(e2)={K[:, 1]}, T(e3)={K[:, 2]} -> Standard Matrix = K.")
    print("    Linearity holds: T(u+v) = K(u+v) = Ku + Kv = T(u)+T(v) and T(cu) = cKu = cT(u).")

    # (b) Pad to at least 24 chars and a multiple of 3, then encrypt block by block
    s = ''.join(ch for ch in w_sentence.value.upper() if ch.isalpha() or ch == ' ')
    s = s.ljust(max(24, -(-len(s) // 3) * 3), 'X')
    blocks = np.array([char_to_num(c) for c in s]).reshape(-1, 3)
    coded = blocks @ K.T % 27

    print(f"\n(b) Padded Sentence ({len(s)} chars): '{s}'")
    print("    Block Encryption Table:")
    for i, (b, cb) in enumerate(zip(blocks, coded), 1):
        print(f"    Block {i}: '{to_text(b)}' {b.tolist()} -> {cb.tolist()} '{to_text(cb)}'")
    print(f"    Full Coded Sentence: '{to_text(coded.flat)}'")

    # (c) Inverse (det K = 2 always)
    K_sym = sp.Matrix(K)
    K_inv_mod27 = np.array(K_sym.inv_mod(27), dtype=int)
    print("\n(c) Exact K^-1:\n", np.array(K_sym.inv(), dtype=float))
    print("    K^-1 (mod 27):\n", K_inv_mod27)

    # (d) Decryption
    decoded = to_text((coded @ K_inv_mod27.T % 27).flat)
    print(f"\n(d) Decrypted Sentence: '{decoded}' (Matches original: {decoded == s})")

    # (e) Additivity mod 27
    x1, x2 = blocks[0], blocks[1]
    lhs = K @ (x1 + x2) % 27
    rhs = (K @ x1 + K @ x2) % 27
    print(f"\n(e) T(x1 + x2) mod 27 = {lhs.tolist()} | (T(x1) + T(x2)) mod 27 = {rhs.tolist()} "
          f"-> Equal: {np.array_equal(lhs, rhs)}")


# --- Q2: Photo filters ---
def q2():
    print("\n--- Q2: PHOTO FILTERS ---")
    G = np.tile([0.25, 0.5, 0.25], (3, 1))
    c1 = np.array([w_c1_r.value, w_c1_g.value, w_c1_b.value], dtype=float)

    G_sym = sp.Matrix(G)
    rref_G, pivots = G_sym.rref()
    nul_G = [vec(v) for v in G_sym.nullspace()]
    col_G = [vec(v) for v in G_sym.columnspace()]
    rank, nullity = len(pivots), len(nul_G)
    print(f"(a) RREF(G):\n{np.array(rref_G, dtype=float)}")
    print(f"    Rank(G) = {rank}, dim(Col G) = {len(col_G)}, dim(Nul G) = {nullity} "
          f"(Rank + Nullity = {rank + nullity} = 3)")
    print(f"    Basis Col G: {[v.tolist() for v in col_G]}")
    print(f"    Basis Nul G: {[v.tolist() for v in nul_G]}")

    c2 = c1 + 4 * nul_G[0]
    print(f"\n(b) c1 = {c1.tolist()}, c2 = c1 + 4*v_null = {c2.tolist()}")
    print(f"    G*c1 = {(G @ c1).tolist()}, G*c2 = {(G @ c2).tolist()}")

    g = np.ones(3)
    proj_g = proj(c1, g)
    orth_g = c1 - proj_g
    print(f"\n(c) proj_g(c1) = {r4(proj_g)}, orth_g(c1) = {r4(orth_g)}")
    print(f"    Dot product = {np.round(proj_g @ orth_g, 4)}")

    # (d) Plane W: x + y + z = 0
    w1, w2 = np.array([-1.0, 1.0, 0.0]), np.array([-1.0, 0.0, 1.0])
    u2 = w2 - proj(w2, w1)
    print(f"\n(d) Basis for W: {w1.tolist()}, {w2.tolist()}")
    print(f"    Orthogonal Basis (Gram-Schmidt): u1 = {r4(w1)}, u2 = {r4(u2)}")

    dots = [round(float(g @ v), 4) for v in nul_G]
    verdict = 'orthogonal' if all(d == 0 for d in dots) else 'NOT orthogonal'
    print(f"\n(e) Dot products of g with Nul G basis vectors: {dots} -> Nul G is {verdict} to Col G.")


# --- Q3: Robot and drone ---
def q3(p, q):
    print("\n--- Q3: ROBOT AND DRONE ---")
    origin = np.array([0.0, 0.0, 1.0])
    elbow = R(w_th1.value) @ T(w_L1.value, 0)
    E = elbow @ origin
    H = elbow @ R(w_th2.value) @ T(w_L2.value, 0) @ origin
    print(f"(a) Elbow E = {xy(E)}, Hand H = {xy(H)}")

    s = np.array([w_sx.value, w_sy.value, 1.0])
    rot = w_rot.value
    move = T(w_dx.value, w_dy.value)
    M1 = R(rot) @ move
    posA, posB = M1 @ s, move @ R(rot) @ s
    print(f"\n(b) Plan A (M1*s) = {xy(posA)} | Plan B (M2*s) = {xy(posB)} -> Order matters!")

    M1_inv = np.linalg.inv(M1)
    print(f"\n(c) M1^-1:\n{np.round(M1_inv, 4)}\n    M1^-1 * posA = {xy(M1_inv @ posA)} (Returns to start)")

    pos_pivot = T(p, q) @ R(rot) @ T(-p, -q) @ s
    print(f"\n(d) Turn {rot} deg about ({p},{q}): New position = {xy(pos_pivot)}")
    print(f"\n(e) Translation S(0) = ({p}, {q}) != (0, 0), so S is affine, not linear in R^2; "
          "3x3 homogeneous coords make it linear.")
    return E, H, s, posA, posB, pos_pivot


# --- Q4: Recommendations ---
def parse(w):
    return np.array([float(v) for v in w.value.split(',')])

def q4():
    print("\n--- Q4: RECOMMENDATIONS ---")
    try:
        vecs = [parse(w) for w in (w_x1, w_x2, w_x3, w_x4)]
        z = parse(w_z)
        M = np.column_stack(vecs)
        rank = len(sp.Matrix(M).rref()[1])
        print(f"(a) Rating Matrix [x1 x2 x3 x4]:\n{M}")
        print(f"    dim(V) = {rank}, Linearly Independent: {rank == 4}")

        A = np.array([[1/3, 1/3, 1/3, 0, 0], [0, 0, 0, 0.5, 0.5]])
        nul_A = sp.Matrix(A).nullspace()
        y = vecs[0] + vec(nul_A[0])
        print(f"\n(b) rank(A) = 2, dim(Nul A) = {len(nul_A)} (2 + {len(nul_A)} = 5).")
        print(f"    y = x1 + v_null = {y.tolist()} -> A*x1 = {r4(A @ vecs[0])}, A*y = {r4(A @ y)}")

        centred = [v - v.mean() for v in vecs]
        pairs = sorted(
            ((centred[i] @ centred[j] / (np.linalg.norm(centred[i]) * np.linalg.norm(centred[j])),
              f"(x{i+1}, x{j+1})")
             for i in range(4) for j in range(i + 1, 4)),
            reverse=True)
        print("\n(c) Cosine Similarity Ranking (Most to Least Similar):")
        for k, (val, label) in enumerate(pairs, 1):
            print(f"    {k}. {label}: {val:.4f}")

        v1 = centred[0]
        v2 = centred[1] - proj(centred[1], v1)
        zc = z - z.mean()
        zc_proj = proj(zc, v1) + proj(zc, v2)
        z_pred = zc_proj + z.mean()
        print(f"\n(d) Projected Centred z: {r4(zc_proj)}")
        print(f"    Predicted Ratings: {r4(z_pred)} -> Recommend Item {np.argmax(z_pred) + 1}")

        w = zc - zc_proj
        print(f"\n(e) Orthogonal component w = {r4(w)}")
        print(f"    w.v1 = {w @ v1:.4f}, w.v2 = {w @ v2:.4f}, Distance ||w|| = {np.linalg.norm(w):.4f}")
    except Exception as e:
        print("Check Q4 comma-separated inputs:", e)


# --- Plots for Q3 ---
def plot_q3(p, q, E, H, s, posA, posB, pos_pivot):
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4.5))

    ax1.plot([0, E[0], H[0]], [0, E[1], H[1]], 'o-', lw=3, markersize=8, color='#1f77b4')
    ax1.text(0, 0, ' Base (0,0)', fontsize=9, verticalalignment='top')
    for name, P in (('E', E), ('H', H)):
        ax1.text(P[0], P[1], f' {name}({P[0]:.2f},{P[1]:.2f})', fontsize=9)
    ax1.set_title('Q3(a): Robot Arm Configuration')

    points = [
        (s, 'green', 'o', f'Start s({s[0]:.1f},{s[1]:.1f})'),
        (posA, 'red', 'o', f'Plan A ({posA[0]:.1f},{posA[1]:.1f})'),
        (posB, 'orange', 'o', f'Plan B ({posB[0]:.1f},{posB[1]:.1f})'),
        ((p, q), 'purple', 'x', f'Pivot ({p},{q})'),
        (pos_pivot, 'blue', 'o', f'Q3(d) Turn ({pos_pivot[0]:.1f},{pos_pivot[1]:.1f})'),
    ]
    for P, color, marker, label in points:
        ax2.scatter(P[0], P[1], color=color, marker=marker, s=90, label=label, zorder=5)
    ax2.annotate('', xy=tuple(pos_pivot[:2]), xytext=tuple(s[:2]),
                 arrowprops=dict(arrowstyle='->', color='blue', lw=1.5, ls='--'))
    ax2.set_title('Q3(b & d): Drone Routes & Turn')
    ax2.legend(fontsize=8, loc='best')

    for ax in (ax1, ax2):
        ax.axhline(0, color='gray', lw=0.8, ls='--')
        ax.axvline(0, color='gray', lw=0.8, ls='--')
        ax.set_aspect('equal', adjustable='datalim')
        ax.grid(True, alpha=0.4)

    plt.tight_layout()
    plt.show()


# --- Main ---
output = widgets.Output()
updating = False  # suppresses redraws while p/q/r push new defaults

def solve_all(*_):
    if updating:
        return
    with output:
        clear_output(wait=True)
        p, q, r = w_p.value, w_q.value, w_r.value
        print("=" * 75)
        print(f"GROUP PARAMETERS: p = {p}, q = {q}, r = {r}")
        print("=" * 75)
        q1(p, q, r)
        q2()
        q3_results = q3(p, q)
        q4()
        plot_q3(p, q, *q3_results)

def on_pqr_change(_):
    """Reset dependent inputs to the defaults derived from p, q, r."""
    global updating
    p, q, r = w_p.value, w_q.value, w_r.value
    updating = True
    try:
        w_c1_r.value, w_c1_g.value, w_c1_b.value = 10 * p, 10 * q, 10 * r
        w_L1.value, w_L2.value, w_th2.value = float(p), float(q), float(10 * r)
        w_sx.value, w_sy.value, w_dx.value = float(q), float(r), float(p)
        w_z.value = ', '.join(str(v % 5 + 1) for v in (p, q, r, p + q, q + r))
    finally:
        updating = False
    solve_all()

for w in (w_p, w_q, w_r):
    w.observe(on_pqr_change, names='value')

for w in (w_sentence, w_c1_r, w_c1_g, w_c1_b, w_L1, w_L2, w_th1, w_th2,
          w_sx, w_sy, w_dx, w_dy, w_rot, w_x1, w_x2, w_x3, w_x4, w_z):
    w.observe(solve_all, names='value')

display(widgets.VBox([
    widgets.HTML("<h3>Interactive Linear Algebra Project Solver</h3>"),
    widgets.HBox([w_p, w_q, w_r]),
    w_sentence,
    widgets.HBox([w_c1_r, w_c1_g, w_c1_b]),
    widgets.HBox([w_L1, w_L2, w_th1, w_th2]),
    widgets.HBox([w_sx, w_sy, w_dx, w_dy, w_rot]),
    widgets.HBox([w_x1, w_x2]),
    widgets.HBox([w_x3, w_x4, w_z]),
]), output)
solve_all()
