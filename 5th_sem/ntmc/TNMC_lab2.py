import random
import time

'''
Обозначение на берегу:
True - число, вероятно, простое
False - число составное
'''

def fermat_test(n, a=None):
    if a is None: a = random.randint(2, n - 2)
    r = pow(a, n - 1, n)
    if r == 1: return True
    return False

def jacobi(a, n):
    g = 1
    while True:
        if a == 0: return 0
        if a == 1: return g
        k = 0
        while a % 2 == 0:
            a //= 2
            k += 1
        a1 = a
        if k % 2 == 0: s = 1
        else:
            if n % 8 in [1, 7]: s = 1
            elif n % 8 in [3, 5]: s = -1
        if a1 == 1: return g * s
        if n % 4 == 3 and a1 % 4 == 3: s = -1 * s
        a = n % a1
        n = a1
        g = g * s

def solovay_strassen_test(n, a=None):
    if a is None: a = random.randint(2, n - 2)
    r = pow(a, (n - 1) // 2, n)
    if r != 1 and r != n - 1: return False
    s = jacobi(a, n)
    if r != s % n: return False
    return True

def miller_rabin_test(n, a=None):
    s = 0
    n_tmp = n - 1
    while n_tmp % 2 == 0:
        n_tmp //= 2
        s += 1
    r = n_tmp
    if a is None: a = random.randint(2, n - 2)
    y = pow(a, r, n)
    if y != 1 and y != n - 1:
        j = 1
        while j <= s - 1 and y != n - 1:
            y = (y ** 2) % n
            if y == 1: return False
            j += 1
        if y != n - 1: return False
    return True

TESTS = {'Ферма': fermat_test, 'Соловэя-Штрассена': solovay_strassen_test, 'Миллера-Рабина': miller_rabin_test}

# задание варианта 18
NUMS = [27655990768210583413, 5162927138826209642358910847891463913369, 496510395675928552305549648674314976957,
        23589283601556201071634677597362424159745253571464807131631395224577776221134247]

# числа Кармайкла из OEIS A006931 (наименьшие числа Кармайкла с 18, 19 и 20 простыми множителями)
CARMICHAEL = [32809426840359564991177172754241, 2810864562635368426005268142616001,
              349407515342287435050603204719587201]


# t прогонов теста: True, если все прогоны дали "вероятно, простое"
def run(test, n, t):
    return all(test(n) for _ in range(t))


def factorize(n):
    f, d = [], 2
    while d * d <= n:
        while n % d == 0:
            f.append(d)
            n //= d
        d += 1
    if n > 1: f.append(n)
    return f


# промежуточные значения теста для основания a
def trace(name, n, a):
    if name == 'Ферма':
        return {'r': pow(a, n - 1, n)}
    if name == 'Соловэя-Штрассена':
        return {'r': pow(a, (n - 1) // 2, n), 'jacobi': jacobi(a, n)}
    s, r = 0, n - 1
    while r % 2 == 0:
        r //= 2
        s += 1
    ys = [pow(a, r, n)]
    while len(ys) < s and ys[-1] not in (1, n - 1):
        ys.append(ys[-1] ** 2 % n)
    return {'s': s, 'r': r, 'y': ys}


# count случайных различных оснований, при которых тест дает результат verdict
def bases(name, n, verdict, count):
    res = []
    while len(res) < count:
        a = random.randint(2, n - 2)
        if TESTS[name](n, a) == verdict and a not in res: res.append(a)
    return res


# у числа Кармайкла с многими множителями сильных лжесвидетелей почти нет, поэтому строим:
# a = b^(2^s) mod n, тогда a^r = b^(n-1) = 1 (mod n)
def strong_liar(n):
    k = n - 1
    while k % 2 == 0: k //= 2
    while True:
        a = pow(random.randint(2, n - 2), (n - 1) // k, n)
        if 1 < a < n - 1 and miller_rabin_test(n, a): return a


# число ошибок (составное признано простым) на runs запусков по t прогонов
def errors(test, n, t, runs=1000):
    return sum(run(test, n, t) for _ in range(runs))


# доля оснований 2 <= a <= n-2, при которых составное n проходит тест
def liar_share(test, n):
    return sum(test(n, a) for a in range(2, n - 1)) / (n - 3)


def main():
    R = {}

    print("=== Проверка работоспособности: нечётные 5 <= n < 100000, 20 прогонов ===")
    R['check'] = {}
    for name, test in TESTS.items():
        R['check'][name] = [n for n in range(5, 100000, 2) if run(test, n, 20) != (len(factorize(n)) == 1)]
        print(f"{name:20} расхождений с пробным делением: {R['check'][name]}")

    print("\n=== Примеры работы алгоритмов ===")
    R['examples'] = []
    for n, t in [(1093, 1), (NUMS[0], 20), (NUMS[1], 20), (NUMS[2], 1), (NUMS[3], 1), (4033, 1), (4033, 1), (4033, 10),
                 (2821, 1), (2821, 1), (2821, 10), (CARMICHAEL[0], 1), (CARMICHAEL[0], 10)]:
        res = {name: run(test, n, t) for name, test in TESTS.items()}
        R['examples'].append((n, t, res))
        print(f"n = {n}, t = {t}: " + ", ".join(f"{k} {'простое' if v else 'составное'}" for k, v in res.items()))

    print("\n=== Числа варианта (20 прогонов) ===")
    R['variant'] = []
    for n in NUMS:
        item = {'n': n, 'tests': {}}
        print(f"\nn = {n}")
        for name, test in TESTS.items():
            v = run(test, n, 20)
            item['tests'][name] = {'v': v, 'rows': [(a, trace(name, n, a)) for a in bases(name, n, v, 5 if v else 1)]}
            print(f"  {name:20} {'вероятно, простое' if v else 'составное'}")
            for a, tr in item['tests'][name]['rows']: print(f"    a = {a}: {tr}")
        R['variant'].append(item)

    print("\n=== Числа Кармайкла (OEIS A006931) ===")
    R['carm'] = []
    for n in CARMICHAEL:
        p = factorize(n)
        item = {'n': n, 'p': p, 'tests': {}}
        print(f"\nn = {n} ({len(str(n))} цифр) = {' * '.join(map(str, p))}")
        for name in TESTS:
            liar = strong_liar(n) if name == 'Миллера-Рабина' else bases(name, n, True, 1)[0]
            wit = bases(name, n, False, 1)[0]
            item['tests'][name] = {'liar': (liar, trace(name, n, liar)), 'wit': (wit, trace(name, n, wit))}
            print(f"  {name:20} 'простое' при a = {liar}: {trace(name, n, liar)}")
            print(f"  {name:20} составное при a = {wit}: {trace(name, n, wit)}")
        R['carm'].append(item)

    print("\n=== Число ошибок на 1000 запусков ===")
    R['stat'] = {}
    for n, tmax in [(4033, 6), (2821, 8), (1891, 4), (3281, 4), (1365, 4)]:
        R['stat'][n] = {'p': factorize(n), 'share': {k: liar_share(f, n) for k, f in TESTS.items()},
                        'err': [{k: errors(f, n, t) for k, f in TESTS.items()} for t in range(1, tmax + 1)]}
        print(f"\nn = {n} = {' * '.join(map(str, R['stat'][n]['p']))}, доля лжесвидетелей: {R['stat'][n]['share']}")
        for t, e in enumerate(R['stat'][n]['err'], 1): print(f"  t = {t}: {e}")

    print("\n=== Основания, по которым 91 псевдопростое / эйлерово / сильно псевдопростое ===")
    R['q4'] = {k: [a for a in range(1, 91) if f(91, a)] for k, f in TESTS.items()}
    for k, v in R['q4'].items(): print(f"  {k:20} {v}")

    print("\n=== Время 1000 повторов теста, мс ===")
    R['time'] = []
    for n in [1093, NUMS[0], NUMS[1], 2 ** 127 - 1, 2 ** 521 - 1, 2 ** 1279 - 1, NUMS[2], NUMS[3]]:
        times = {}
        for name, test in TESTS.items():
            start = time.perf_counter()
            for _ in range(1000): test(n)
            times[name] = (time.perf_counter() - start) * 1000
        R['time'].append((n, times))
        print(f"{len(str(n)):4} цифр: " + ", ".join(f"{k} {v:.1f}" for k, v in times.items()))
    return R


if __name__ == '__main__':
    main()
