import math
import random
import time
from itertools import zip_longest
from pathlib import Path
from textwrap import wrap


NUMBERS = (1, 2, 3)
P1_BOUND = 10 ** 9


def p_Pollard(n, c=1, func=lambda x: x ** 2 + 5, p_iters=None):
    if n < 4:
        raise ValueError("Требуется n >= 4")

    a = b = c % n
    i = 0
    while True:
        i += 1
        a = func(a) % n
        b = func(b) % n
        b = func(b) % n
        d = math.gcd(a - b, n)
        if p_iters is not None:
            p_iters.append((i, a, b, d))
            # Оставляем первые и последние пять итераций.
            if len(p_iters) > 10:
                del p_iters[5]
        if d != 1:
            return d


def p1_step(n, a, prime):
    if prime < 2:
        raise ValueError("Простые числа базы должны быть не меньше 2")
    l_i = int(math.log(n) / math.log(prime))
    power = prime ** l_i
    # Исправляем возможное округление логарифмов на границе целой степени.
    while power > n:
        power //= prime
        l_i -= 1
    while power * prime <= n:
        power *= prime
        l_i += 1
    return l_i, pow(a, power, n)


def p1_Pollard(n, primes, a=None, p1_iters=None):
    if n < 4:
        raise ValueError("Требуется n >= 4")
    if a is None:
        a = random.randint(2, n - 2)
    if not 2 <= a <= n - 2:
        raise ValueError("Основание a должно лежать в диапазоне от 2 до n - 2")

    d = math.gcd(a, n)
    if d > 1:
        return d

    for prime in primes:
        l_i, a = p1_step(n, a, prime)
        if p1_iters is not None:
            p1_iters.append((prime, l_i, a))
    return math.gcd(a - 1, n)


def good_print(n, d, elapsed, *, p_iters=None, reason=None):
    if p_iters is not None:
        print("\n  Первые и последние итерации")
        width = min(len(str(n)), 22)
        gcd_width = min(14, max(3, len(str(d))))
        print(f"  {'i':>11} | {'a':>{width}} | {'b':>{width}} | {'НОД':>{gcd_width}}")
        previous = 0
        for i, a, b, row_gcd in p_iters:
            if i > previous + 1:
                print(f"  {'...':>11} | {'':{width}} | {'':{width}} |")
            previous = i
            parts = zip_longest(wrap(str(a), width), wrap(str(b), width),
                                wrap(str(row_gcd), gcd_width), fillvalue="")
            index = str(i)
            for a_part, b_part, d_part in parts:
                print(f"  {index:>11} | {a_part:>{width}} | {b_part:>{width}} | {d_part:>{gcd_width}}")
                index = ""
        print(f"  Итерации     {previous:_}".replace("_", " "))

    if 1 < d < n:
        print(f"  Множители    {d} * {n // d}")
    else:
        if reason:
            print(f"  Остановка    {reason}")
        print(f"  Итог         делитель не найден (НОД = {'n' if d == n else d})")
    print(f"  Время        {elapsed:.6f} с")


# Функция чтобы прочитать базу один раз и вычислить НОД на заданных границах.
def scan_p1_base(n, prime_file, bounds, omit=None):
    a = 2
    d = math.gcd(a, n)
    if d > 1:
        return d, bounds[0], 0

    start = time.perf_counter()
    count = 0
    last_prime = 0
    ranges = {}
    with prime_file.open(encoding="ascii") as file:
        primes = map(int, file)
        prime = next(primes, None)
        for bound in bounds:
            while prime is not None and prime <= bound:
                if prime != omit:
                    l_i, a = p1_step(n, a, prime)
                    count += 1
                    last_prime = prime
                    if l_i not in ranges:
                        ranges[l_i] = [prime, prime]
                    ranges[l_i][1] = prime
                prime = next(primes, None)

            elapsed = time.perf_counter() - start
            d = math.gcd(a - 1, n)
            result = "n" if d == n else "1" if d == 1 else "делитель"
            print(f"  {bound:>10} | {count:>9} | {last_prime:>10} | "
                  f"{omit or '—':>8} | {result:>9} | {elapsed:>10.6f}")
            if d != 1:
                break

    if ranges:
        print(f"  Показатели l_i для обработанных простых до {last_prime}, исключён: {omit or '—'}")
        print(f"  {'l_i':>5} | {'от p_i':>10} | {'до p_i':>10}")
        for l_i, (first, last) in ranges.items():
            print(f"  {l_i:>5} | {first:>10} | {last:>10}")
    return d, bound, elapsed


def run_p1(n, prime_file, bounds):
    print("  Основание a = 2. Размер и время указаны накопительно для каждого прогона.")
    print(f"  {'B':>10} | {'Размер':>9} | {'Последний':>10} | {'Исключён':>8} | {'НОД':>9} | {'Время, с':>10}")
    d, bound, total_elapsed = scan_p1_base(n, prime_file, bounds)
    attempts = 1
    reason = f"достигнута граница базы B = {bound}"
    if d == n:
        print("  Полная база дала НОД = n. Повторяем прогон с исключением простого.")
        for omit in (2, 3):
            d, _, elapsed = scan_p1_base(n, prime_file, (bound,), omit)
            total_elapsed += elapsed
            attempts += 1
            if 1 < d < n:
                break
        if not 1 < d < n:
            reason = "полная база дала НОД = n, исключения не дали делитель"

    print(f"  Прогоны      {attempts}")
    good_print(n, d, total_elapsed, reason=reason)


def main():
    folder = Path(__file__).resolve().parent
    data = (folder / "2026_ivar18.txt").read_text(encoding="utf-8-sig")
    section = data.split("Задание №3", 1)[1].split("Задание №4", 1)[0]
    nums = [int(line.split(")", 1)[1].split()[0])
            for line in section.splitlines() if line.strip()]
    prime_file = folder / "p_list.txt"
    bounds = tuple(bound for bound in (10**3, 10**4, 10**5, 10**6, 10**7, 10**8) if bound < P1_BOUND)
    bounds += (P1_BOUND,)

    print("Лабораторная работа № 3. Вариант 18.")
    # Сначала выполняем p-1 для всех чисел, затем запускаем более долгий поиск ро-методом.
    for method in ("Метод Полларда (p-1)", "Ро-метод Полларда"):
        for number in NUMBERS:
            n = nums[number - 1]
            name = f"Число {number} - {method}"
            started = time.strftime("%d.%m.%Y %H:%M:%S")
            print(f"\n{'=' * 76}\n{name}\nn = {n}\n  Начало       {started}")
            if method == "Метод Полларда (p-1)":
                run_p1(n, prime_file, bounds)
                continue

            # При НОД = n пробуем другое начальное значение и отображение.
            for c, offset in ((1, 5), (2, 1)):
                start = time.perf_counter()
                print(f"  c = {c},  f(x) = (x^2 + {offset}) mod n")
                p_iters = []
                d = p_Pollard(n, c, lambda x: x ** 2 + offset, p_iters)
                elapsed = time.perf_counter() - start
                good_print(n, d, elapsed, p_iters=p_iters)
                if d != n:
                    break


if __name__ == "__main__":
    main()
