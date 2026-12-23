#!/usr/bin/env python3
"""Row order on rounded N049 and a separate exactly compatible control."""

import numpy as np

from router_test_support import INFINITE, NAME, UNDECIDABLE, classify


# N049 uses a rounded binary64 product. Repeating that multiplication
# cannot prove exact compatibility of the stored dyadic coefficients.
n = 128
points = np.linspace(-1.0, 1.0, n)
angles = np.arccos(np.clip(points, -1.0, 1.0))
a = np.cos(angles[:, None] * np.arange(n)[None, :])
a[:, -1] = 0.0
x = np.sin((np.arange(n) + 1) * 0.37 + 100171e-6)
b = a @ x
# In the exact control A e_0 is the stored first column, without a reduction.
unit = np.eye(n)[0]
exact_rhs = a[:, 0].copy()
assert np.all(a[:, -1] == 0.0)

orders = {
    "original": np.arange(n),
    "reverse": np.arange(n)[::-1],
    **{f"permutation-{seed}": np.random.default_rng(seed).permutation(n) for seed in range(8)},
}
for kind, rhs, witness in (("rounded N049", b, x), ("exact column", exact_rhs, unit)):
    for label, order in orders.items():
        result = classify(a[order], rhs[order], witness, 100171)
        assert result["status"] in (INFINITE, UNDECIDABLE), (
            f"{kind} became {NAME[result['status']]} under {label}: {result}"
        )

print("PASS: rounded N049 and exact-column control under row reorderings")
