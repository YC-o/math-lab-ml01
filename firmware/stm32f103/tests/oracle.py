"""Cross-check target C with expanded polynomials and Python big integers."""
import random
import subprocess
import sys
from itertools import combinations_with_replacement, product

rng = random.Random(20261223)


def poly(p):
    kind, a, h, k = p
    if kind == 0:
        return 0, 100*a, 10000*h
    return a, -2*a*h, a*h*h + 10000*k


def expected(p, q):
    if p[0] == 2:
        return 4 if p[1] == q[1] else 0
    if q[0] == 2:
        coeff = [*poly(p), -1000000*q[1]]
    else:
        coeff = [x-y for x, y in zip(poly(p), poly(q))]
    while coeff and not coeff[0]:
        coeff.pop(0)
    if not coeff:
        return 5 if q[0] == 2 else 4
    while q[0] == 2 and coeff[-1] == 0:
        coeff.pop()
    if len(coeff) <= 2:
        return len(coeff)-1
    if len(coeff) == 3:
        a,b,c = coeff
        d = b*b-4*a*c
        return (d >= 0)+(d > 0)
    a,b,c,d = coeff
    disc = 18*a*b*c*d - 4*b**3*d + b*b*c*c - 4*a*c**3 - 27*a*a*d*d
    if disc:
        return 3 if disc > 0 else 1
    return 1 if b*b == 3*a*c else 2


def vectors():
    edge = (-999,-998,-1,0,1,998,999)
    for t,u in combinations_with_replacement(range(3), 2):
        for i in range(10000):
            v = [rng.randrange(-999,1000) if i%2 else rng.choice(edge) for _ in range(6)]
            yield (t,*v[:3]), (u,*v[3:])
    for a,h,k,c in product(edge, repeat=4):
        yield (1,a,h,k), (2,c,0,0)
    # x*(a(x-h)^2+k)-c = a*(x-r)^2*(x-s), also test c +/- .01
    for a,r,s in product(range(-999,1000,7), range(-4,5), range(-4,5)):
        h = 100*r+50*s
        k4 = a*(4*r*s-s*s)
        if not a*r*s or k4%4 or abs(k4) > 3996:
            continue
        for c in range(a*r*r*s-1, a*r*r*s+2):
            if abs(c) <= 999:
                yield (1,a,h,k4//4), (2,c,0,0)


rows = [" ".join(map(str, (*p,*q,expected(p,q)))) for p,q in vectors()]
run = subprocess.run([sys.argv[1],"oracle"], input="\n".join(rows)+"\n",
                     text=True, stdout=subprocess.PIPE, check=True)
assert int(run.stdout) == len(rows)
print(len(rows), "big-integer reference cases, both orders: OK")
