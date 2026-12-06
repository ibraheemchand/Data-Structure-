import numpy as np
import sympy as sp
import matplotlib.pyplot as plt
import ipywidgets as widgets
from IPython.display import display, clear_output

np.set_printoptions(precision=4, suppress=True)

# --- Helper Functions ---
def char_to_num(c):
    return 26 if c == ' ' else ord(c) - ord('A')

def num_to_char(n):
    n = int(round(n)) % 27
    return ' ' if n == 26 else chr(n + ord('A'))

def format_mat(M):
    return np.array2string(np.round(np.array(M, dtype=float), 4), precision=4, suppress_small=True)

# --- Interactive Widgets ---
style = {'description_width': 'initial'}

w_p = widgets.IntSlider(value=5, min=1, max=10, description='p:', style=style)
w_q = widgets.IntSlider(value=4, min=1, max=10, description='q:', style=style)
w_r = widgets.IntSlider(value=7, min=1, max=10, description='r:', style=style)

w_sentence = widgets.Text(
    value='LINEAR ALGEBRA IS VERY FUN',
    description='Q1 Sentence:',
    layout=widgets.Layout(width='500px'),
    style=style
)

w_c1_r = widgets.IntSlider(value=50, min=0, max=255, description='Q2 Red:', style=style)
w_c1_g = widgets.IntSlider(value=40, min=0, max=255, description='Q2 Green:', style=style)
w_c1_b = widgets.IntSlider(value=70, min=0, max=255, description='Q2 Blue:', style=style)

w_L1 = widgets.FloatSlider(value=5.0, min=1.0, max=15.0, step=0.5, description='Q3 L1:', style=style)
w_L2 = widgets.FloatSlider(value=4.0, min=1.0, max=15.0, step=0.5, description='Q3 L2:', style=style)
w_th1 = widgets.FloatSlider(value=30.0, min=-180.0, max=180.0, step=5.0, description='Q3 theta1 (deg):', style=style)
w_th2 = widgets.FloatSlider(value=70.0, min=-180.0, max=180.0, step=5.0, description='Q3 theta2 (deg):', style=style)
w_sx = widgets.FloatSlider(value=4.0, min=-10.0, max=15.0, step=0.5, description='Drone Start x:', style=style)
w_sy = widgets.FloatSlider(value=7.0, min=-10.0, max=15.0, step=0.5, description='Drone Start y:', style=style)
w_dx = widgets.FloatSlider(value=5.0, min=-10.0, max=15.0, step=0.5, description='Drone Move dx:', style=style)
w_dy = widgets.FloatSlider(value=0.0, min=-10.0, max=15.0, step=0.5, description='Drone Move dy:', style=style)
w_rot = widgets.FloatSlider(value=90.0, min=-180.0, max=180.0, step=15.0, description='Drone Turn (deg):', style=style)

w_x1 = widgets.Text(value='5, 4, 3, 2, 1', description='Q4 x1:', style=style)
w_x2 = widgets.Text(value='4, 5, 4, 1, 3', description='Q4 x2:', style=style)
w_x3 = widgets.Text(value='2, 1, 3, 5, 4', description='Q4 x3:', style=style)
w_x4 = widgets.Text(value='3, 2, 1, 4, 5', description='Q4 x4:', style=style)
w_z  = widgets.Text(value='1, 5, 3, 5, 2', description='Q4 New User z:', style=style)

# Link p, q, r updates automatically to dependent defaults
def on_pqr_change(change):
    p, q, r = w_p.value, w_q.value, w_r.value
    w_c1_r.value, w_c1_g.value, w_c1_b.value = 10*p, 10*q, 10*r
    w_L1.value, w_L2.value, w_th2.value = float(p), float(q), float(10*r)
    w_sx.value, w_sy.value, w_dx.value = float(q), float(r), float(p)
    z_vals = [(p % 5)+1, (q % 5)+1, (r % 5)+1, ((p+q) % 5)+1, ((q+r) % 5)+1]
    w_z.value = ', '.join(map(str, z_vals))

w_p.observe(on_pqr_change, names='value')
w_q.observe(on_pqr_change, names='value')
w_r.observe(on_pqr_change, names='value')

output = widgets.Output()

def solve_all(*args):
    with output:
        clear_output(wait=True)
        p, q, r = w_p.value, w_q.value, w_r.value
        
        print("="*75)
        print(f"GROUP PARAMETERS: p = {p}, q = {q}, r = {r}")
        print("="*75)

        # =====================================================================
        # QUESTION 1: SECURE CHAT (HILL CIPHER MOD 27)
        # =====================================================================
        print("\n--- Q1: SECURE CHAT ---")
        K = np.array([[1, p, q],
                      [1, p+1, q+r],
                      [1, p+1, q+r+2]], dtype=int)
        print("Key Matrix K:\n", K)
        
        # (a) Linearity & Standard Matrix
        e1, e2, e3 = np.eye(3, dtype=int)
        print(f"(a) T(e1)={K@e1}, T(e2)={K@e2}, T(e3)={K@e3} -> Standard Matrix = K.")
        print("    Linearity holds: T(u+v) = K(u+v) = Ku + Kv = T(u)+T(v) and T(cu) = cKu = cT(u).")

        # (b) Encryption
        raw_s = ''.join([ch for ch in w_sentence.value.upper() if ch.isalpha() or ch == ' '])
        while len(raw_s) < 24:
            raw_s += 'X'
        while len(raw_s) % 3 != 0:
            raw_s += 'X'
        
        nums = [char_to_num(c) for c in raw_s]
        blocks = [np.array(nums[i:i+3]) for i in range(0, len(nums), 3)]
        coded_blocks = [(K @ b) % 27 for b in blocks]
        coded_sentence = ''.join([num_to_char(n) for cb in coded_blocks for n in cb])
        
        print(f"\n(b) Padded Sentence ({len(raw_s)} chars): '{raw_s}'")
        print("    Block Encryption Table:")
        for idx, (b, cb) in enumerate(zip(blocks, coded_blocks)):
            orig_chars = ''.join(num_to_char(n) for n in b)
            code_chars = ''.join(num_to_char(n) for n in cb)
            print(f"    Block {idx+1}: '{orig_chars}' {b.tolist()} -> {cb.tolist()} '{code_chars}'")
        print(f"    Full Coded Sentence: '{coded_sentence}'")

        # (c) Inverse mod 27
        K_sym = sp.Matrix(K.tolist())
        K_inv_exact = K_sym.inv()
        # det(K) = 2, inv(2) mod 27 = 14
        K_inv_mod27 = np.array((K_sym.adjugate() * 14) % 27, dtype=int)
        print("\n(c) Exact K^-1:\n", np.array(K_inv_exact, dtype=float))
        print("    K^-1 (mod 27):\n", K_inv_mod27)

        # (d) Decryption
        decoded_blocks = [(K_inv_mod27 @ cb) % 27 for cb in coded_blocks]
        decoded_sentence = ''.join([num_to_char(n) for db in decoded_blocks for n in db])
        print(f"\n(d) Decrypted Sentence: '{decoded_sentence}' (Matches original: {decoded_sentence == raw_s})")

        # (e) Additivity check mod 27
        if len(blocks) >= 2:
            x1_b, x2_b = blocks[0], blocks[1]
            lhs = (K @ (x1_b + x2_b)) % 27
            rhs = ((K @ x1_b) % 27 + (K @ x2_b) % 27) % 27
            print(f"\n(e) T(x1 + x2) mod 27 = {lhs.tolist()} | (T(x1) + T(x2)) mod 27 = {rhs.tolist()} -> Equal: {np.array_equal(lhs, rhs)}")

        # =====================================================================
        # QUESTION 2: PHOTO FILTERS
        # =====================================================================
        print("\n--- Q2: PHOTO FILTERS ---")
        G = np.array([[0.25, 0.5, 0.25],
                      [0.25, 0.5, 0.25],
                      [0.25, 0.5, 0.25]])
        c1 = np.array([w_c1_r.value, w_c1_g.value, w_c1_b.value], dtype=float)
        
        G_sym = sp.Matrix(G)
        rref_G, pivots_G = G_sym.rref()
        nul_G = G_sym.nullspace()
        col_G = G_sym.columnspace()
        print(f"(a) RREF(G):\n{np.array(rref_G, dtype=float)}")
        print(f"    Rank(G) = {len(pivots_G)}, dim(Col G) = {len(col_G)}, dim(Nul G) = {len(nul_G)} (Rank + Nullity = {len(pivots_G)+len(nul_G)} = 3)")
        print(f"    Basis Col G: {[np.array(v, dtype=float).flatten().tolist() for v in col_G]}")
        print(f"    Basis Nul G: {[np.array(v, dtype=float).flatten().tolist() for v in nul_G]}")

        v_null = np.array(nul_G[0], dtype=float).flatten()
        c2 = c1 + 4 * v_null
        print(f"\n(b) c1 = {c1.tolist()}, c2 = c1 + 4*v_null = {c2.tolist()}")
        print(f"    G*c1 = {(G @ c1).tolist()}, G*c2 = {(G @ c2).tolist()}")

        g = np.array([1.0, 1.0, 1.0])
        proj_g = (np.dot(c1, g) / np.dot(g, g)) * g
        orth_g = c1 - proj_g
        print(f"\n(c) proj_g(c1) = {np.round(proj_g, 4).tolist()}, orth_g(c1) = {np.round(orth_g, 4).tolist()}")
        print(f"    Dot product = {np.round(np.dot(proj_g, orth_g), 4)}")

        # (d) Plane W: x + y + z = 0 -> basis {[-1, 1, 0], [-1, 0, 1]}
        w1 = np.array([-1.0, 1.0, 0.0])
        w2 = np.array([-1.0, 0.0, 1.0])
        u1_w = w1
        u2_w = w2 - (np.dot(w2, u1_w) / np.dot(u1_w, u1_w)) * u1_w
        print(f"\n(d) Basis for W: {w1.tolist()}, {w2.tolist()}")
        print(f"    Orthogonal Basis (Gram-Schmidt): u1 = {np.round(u1_w, 4).tolist()}, u2 = {np.round(u2_w, 4).tolist()}")

        dots_g_nul = [round(float(np.dot(g, np.array(v, dtype=float).flatten())), 4) for v in nul_G]
        print(f"\n(e) Dot products of g with Nul G basis vectors: {dots_g_nul} -> Nul G is {'orthogonal' if all(d==0 for d in dots_g_nul) else 'NOT orthogonal'} to Col G.")

        # =====================================================================
        # QUESTION 3: ROBOT AND DRONE
        # =====================================================================
        print("\n--- Q3: ROBOT AND DRONE ---")
        def R(deg):
            rad = np.radians(deg)
            return np.array([[np.cos(rad), -np.sin(rad), 0],
                             [np.sin(rad),  np.cos(rad), 0],
                             [0,            0,           1]])
        def T(h, k):
            return np.array([[1, 0, h],
                             [0, 1, k],
                             [0, 0, 1]])
        
        origin = np.array([0.0, 0.0, 1.0])
        L1, L2, th1, th2 = w_L1.value, w_L2.value, w_th1.value, w_th2.value
        E = R(th1) @ T(L1, 0) @ origin
        H = R(th1) @ T(L1, 0) @ R(th2) @ T(L2, 0) @ origin
        print(f"(a) Elbow E = ({E[0]:.4f}, {E[1]:.4f}), Hand H = ({H[0]:.4f}, {H[1]:.4f})")

        s = np.array([w_sx.value, w_sy.value, 1.0])
        dx, dy, rot_deg = w_dx.value, w_dy.value, w_rot.value
        M1 = R(rot_deg) @ T(dx, dy)
        M2 = T(dx, dy) @ R(rot_deg)
        posA = M1 @ s
        posB = M2 @ s
        print(f"\n(b) Plan A (M1*s) = ({posA[0]:.4f}, {posA[1]:.4f}) | Plan B (M2*s) = ({posB[0]:.4f}, {posB[1]:.4f}) -> Order matters!")

        M1_inv = np.linalg.inv(M1)
        back_s = M1_inv @ posA
        print(f"\n(c) M1^-1:\n{format_mat(M1_inv)}\n    M1^-1 * posA = ({back_s[0]:.4f}, {back_s[1]:.4f}) (Returns to start)")

        M_pivot = T(p, q) @ R(rot_deg) @ T(-p, -q)
        pos_pivot = M_pivot @ s
        print(f"\n(d) Turn {rot_deg} deg about ({p},{q}): New position = ({pos_pivot[0]:.4f}, {pos_pivot[1]:.4f})")
        print(f"\n(e) Translation S(0) = ({p}, {q}) != (0, 0), so S is affine, not linear in R^2; 3x3 homogeneous coords make it linear.")

        # =====================================================================
        # QUESTION 4: RECOMMENDATIONS
        # =====================================================================
        print("\n--- Q4: RECOMMENDATIONS ---")
        try:
            vecs = [np.array([float(val) for val in w.value.split(',')]) for w in [w_x1, w_x2, w_x3, w_x4]]
            z_vec = np.array([float(val) for val in w_z.value.split(',')])
            M_rat = np.column_stack(vecs)
            
            M_sym = sp.Matrix(M_rat)
            rref_M, piv_M = M_sym.rref()
            print(f"(a) Rating Matrix [x1 x2 x3 x4]:\n{M_rat}")
            print(f"    dim(V) = {len(piv_M)}, Linearly Independent: {len(piv_M) == 4}")

            A_mat = np.array([[1/3, 1/3, 1/3, 0, 0],
                              [0,   0,   0, 0.5, 0.5]])
            A_sym = sp.Matrix(A_mat)
            nul_A = A_sym.nullspace()
            v_nulA = np.array(nul_A[0], dtype=float).flatten()
            y_vec = vecs[0] + v_nulA
            print(f"\n(b) rank(A) = 2, dim(Nul A) = {len(nul_A)} (2 + {len(nul_A)} = 5).")
            print(f"    y = x1 + v_null = {y_vec.tolist()} -> A*x1 = {np.round(A_mat@vecs[0], 4).tolist()}, A*y = {np.round(A_mat@y_vec, 4).tolist()}")

            centred = [v - np.mean(v) for v in vecs]
            pairs = []
            names = ['x1', 'x2', 'x3', 'x4']
            for i in range(4):
                for j in range(i+1, 4):
                    cos_sim = np.dot(centred[i], centred[j]) / (np.linalg.norm(centred[i]) * np.linalg.norm(centred[j]))
                    pairs.append((cos_sim, f"({names[i]}, {names[j]})"))
            pairs.sort(reverse=True)
            print("\n(c) Cosine Similarity Ranking (Most to Least Similar):")
            for rank_i, (val, label) in enumerate(pairs, 1):
                print(f"    {rank_i}. {label}: {val:.4f}")

            v1_gs = centred[0]
            v2_gs = centred[1] - (np.dot(centred[1], v1_gs) / np.dot(v1_gs, v1_gs)) * v1_gs
            zc = z_vec - np.mean(z_vec)
            zc_proj = (np.dot(zc, v1_gs)/np.dot(v1_gs, v1_gs))*v1_gs + (np.dot(zc, v2_gs)/np.dot(v2_gs, v2_gs))*v2_gs
            z_pred = zc_proj + np.mean(z_vec)
            best_item = int(np.argmax(z_pred)) + 1
            print(f"\n(d) Projected Centred z: {np.round(zc_proj, 4).tolist()}")
            print(f"    Predicted Ratings: {np.round(z_pred, 4).tolist()} -> Recommend Item {best_item}")

            w_orth = zc - zc_proj
            print(f"\n(e) Orthogonal component w = {np.round(w_orth, 4).tolist()}")
            print(f"    w.v1 = {np.dot(w_orth, v1_gs):.4f}, w.v2 = {np.dot(w_orth, v2_gs):.4f}, Distance ||w|| = {np.linalg.norm(w_orth):.4f}")
        except Exception as e:
            print("Check Q4 comma-separated inputs:", e)

        # =====================================================================
        # PLOTS FOR Q3 (ROBOT ARM & DRONE ROUTES)
        # =====================================================================
        fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4.5))
        
        # Plot 1: Robot Arm
        ax1.plot([0, E[0], H[0]], [0, E[1], H[1]], 'o-', lw=3, markersize=8, color='#1f77b4')
        ax1.text(0, 0, ' Base (0,0)', fontsize=9, verticalalignment='top')
        ax1.text(E[0], E[1], f' E({E[0]:.2f},{E[1]:.2f})', fontsize=9)
        ax1.text(H[0], H[1], f' H({H[0]:.2f},{H[1]:.2f})', fontsize=9)
        ax1.axhline(0, color='gray', lw=0.8, ls='--')
        ax1.axvline(0, color='gray', lw=0.8, ls='--')
        ax1.set_title('Q3(a): Robot Arm Configuration')
        ax1.set_aspect('equal', adjustable='datalim')
        ax1.grid(True, alpha=0.4)

        # Plot 2: Drone Positions
        ax2.scatter([s[0]], [s[1]], color='green', s=90, label=f'Start s({s[0]:.1f},{s[1]:.1f})', zorder=5)
        ax2.scatter([posA[0]], [posA[1]], color='red', s=90, label=f'Plan A ({posA[0]:.1f},{posA[1]:.1f})', zorder=5)
        ax2.scatter([posB[0]], [posB[1]], color='orange', s=90, label=f'Plan B ({posB[0]:.1f},{posB[1]:.1f})', zorder=5)
        ax2.scatter([p], [q], color='purple', marker='x', s=90, label=f'Pivot ({p},{q})', zorder=5)
        ax2.scatter([pos_pivot[0]], [pos_pivot[1]], color='blue', s=90, label=f'Q3(d) Turn ({pos_pivot[0]:.1f},{pos_pivot[1]:.1f})', zorder=5)
        ax2.annotate('', xy=(pos_pivot[0], pos_pivot[1]), xytext=(s[0], s[1]),
                     arrowprops=dict(arrowstyle='->', color='blue', lw=1.5, ls='--'))
        ax2.axhline(0, color='gray', lw=0.8, ls='--')
        ax2.axvline(0, color='gray', lw=0.8, ls='--')
        ax2.set_title('Q3(b & d): Drone Routes & Turn')
        ax2.set_aspect('equal', adjustable='datalim')
        ax2.legend(fontsize=8, loc='best')
        ax2.grid(True, alpha=0.4)
        
        plt.tight_layout()
        plt.show()

# Attach live update observers to every widget
all_widgets = [w_p, w_q, w_r, w_sentence, w_c1_r, w_c1_g, w_c1_b,
               w_L1, w_L2, w_th1, w_th2, w_sx, w_sy, w_dx, w_dy, w_rot,
               w_x1, w_x2, w_x3, w_x4, w_z]
for w in all_widgets:
    w.observe(solve_all, names='value')

ui = widgets.VBox([
    widgets.HTML("<h3>Interactive Linear Algebra Project Solver</h3>"),
    widgets.HBox([w_p, w_q, w_r]),
    w_sentence,
    widgets.HBox([w_c1_r, w_c1_g, w_c1_b]),
    widgets.HBox([w_L1, w_L2, w_th1, w_th2]),
    widgets.HBox([w_sx, w_sy, w_dx, w_dy, w_rot]),
    widgets.HBox([w_x1, w_x2]),
    widgets.HBox([w_x3, w_x4, w_z])
])

display(ui, output)
solve_all()