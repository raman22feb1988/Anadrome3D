import math
import matplotlib.pyplot as plt

N = 20
xs = list(range(1, N + 1))

# Compute representative curves on a log10 scale
fib = [0, 1]
jac = [0, 1]
pell = [0, 1]
motz = [1, 1]
schrod = [1, 2]
for k in range(2, N + 1):
    fib.append(fib[-1] + fib[-2])
    jac.append(jac[-1] + 2 * jac[-2])
    pell.append(2 * pell[-1] + pell[-2])
    motz.append(((2 * k + 1) * motz[-1] + (3 * k - 3) * motz[-2]) // (k + 2))
    schrod.append(((6 * k - 3) * schrod[-1] - (k - 2) * schrod[-2]) // (k + 1))

curves = {
    "Fibonacci": [fib[k] for k in xs],
    "Jacobsthal": [jac[k] for k in xs],
    "Pell": [pell[k] for k in xs],
    "Motzkin": [motz[k] for k in xs],
    "Catalan": [math.comb(2 * k, k) // (k + 1) for k in xs],
    "Schroder": [schrod[k] for k in xs],
    "Factorial": [math.factorial(k) for k in xs],
}

plt.figure(figsize=(10, 6))
for label, ys in curves.items():
    plt.semilogy(xs, ys, marker="o", markersize=4, label=label)

plt.title("Single-Argument Sequence Growth (Log Scale, n = 1..20)")
plt.xlabel("Tile Value (n)")
plt.ylabel("Result Score (log scale)")
plt.grid(True, which="both", linestyle="--", alpha=0.5)
plt.legend()
plt.tight_layout()
plt.show()