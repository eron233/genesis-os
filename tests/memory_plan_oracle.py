"""Host-only deterministic oracle; pass the path to a built memory_plan shared library."""
import ctypes as c
import random
import sys

class R(c.Structure):
    _fields_ = [('begin', c.c_uint64), ('end', c.c_uint64)]

class P(c.Structure):
    _fields_ = [('base', c.c_uint64), ('pages', c.c_size_t),
                ('available', c.c_size_t), ('bitmap', c.c_uint64 * 256)]

def main(path):
    lib = c.CDLL(path)
    lib.genesis_memory_plan_build.argtypes = [c.POINTER(P), R, c.POINTER(R), c.c_size_t, c.POINTER(R), c.c_size_t]
    lib.genesis_memory_plan_build.restype = c.c_bool
    lib.genesis_memory_plan_contains.argtypes = [c.POINTER(P), c.c_uint64]
    lib.genesis_memory_plan_contains.restype = c.c_bool
    rng = random.Random(20261219)
    for _ in range(2000):
        n = rng.randrange(1, 129)
        b = 4096
        e = b + n * 4096
        def ranges():
            return [sorted(rng.sample(range(e + 4096), 2)) for i in range(rng.randrange(20))]
        u, r = ranges(), ranges()
        ua = (R * len(u))(*(R(*x) for x in u))
        ra = (R * len(r))(*(R(*x) for x in r))
        p = P()
        assert lib.genesis_memory_plan_build(c.byref(p), R(b, e), ua, len(u), ra, len(r))
        expected = [any(a <= x and x + 4096 <= z for a, z in u)
                    and not any(a < x + 4096 and x < z for a, z in r)
                    for x in range(b, e, 4096)]
        assert p.available == sum(expected)
        assert [lib.genesis_memory_plan_contains(c.byref(p), x) for x in range(b, e, 4096)] == expected
    print('2000 deterministic oracle cases passed')

if __name__ == '__main__':
    main(sys.argv[1])
