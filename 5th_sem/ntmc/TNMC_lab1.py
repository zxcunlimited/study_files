import time

num1 = 39955055534759319103
num2 = 26041025902108613909

num3 = 115563323588589214661761656947015537401
num4 = 180294301537969778020773777478467386929

num5 = 39197556854107220741483155296558061086069326267494063632001633755830455808903783
num6 = 42421278094020680188199729370318454204131999673850339605587942323116299605748677


# доп функция для красивого вывода последовательностей
def print_sequences(name, r_seq, x_seq, y_seq):
    print(f"\n--- {name} ---")
    n = len(r_seq)
    print(f"Всего итераций: {n}")

    # вычисляем максимальную ширину для каждой колонки на основе длины самих чисел
    w_i = max(len(str(n)), 2)  # ширина для индекса i
    w_r = max([len(str(r)) for r in r_seq] + [len("r_i (остаток)")]) + 2
    w_x = max([len(str(x)) for x in x_seq] + [len("x_i")]) + 2
    w_y = max([len(str(y)) for y in y_seq] + [len("y_i")]) + 2

    total_len = w_i + w_r + w_x + w_y + 11

    print("-" * total_len)

    print(f" {'i':^{w_i}} | {'r_i (остаток)':>{w_r - 2}}   | {'x_i':>{w_x - 2}}   | {'y_i':>{w_y - 2}}  ")
    print("-" * total_len)

    def print_row(idx, r_val, x_val, y_val):
        print(f" {idx:{w_i}} | {r_val:{w_r}} | {x_val:{w_x}} | {y_val:{w_y}}")

    if n <= 20:
        for i in range(n):
            print_row(i, r_seq[i], x_seq[i], y_seq[i])
    else:
        for i in range(5):
            print_row(i, r_seq[i], x_seq[i], y_seq[i])

        print(f" {'...':^{w_i}} | {'...':>{w_r}} | {'...':>{w_x}} | {'...':>{w_y}}")

        for i in range(n - 5, n):
            print_row(i, r_seq[i], x_seq[i], y_seq[i])

    print("-" * total_len)


def extended_euclid(a, b):
    r_seq, x_seq, y_seq = [a, b], [1, 0], [0, 1]
    r_prev, r_curr = a, b
    x_prev, x_curr = 1, 0
    y_prev, y_curr = 0, 1

    while True:
        q = r_prev // r_curr
        r_next = r_prev % r_curr

        if r_next == 0:
            r_seq.append(0)
            x_seq.append(x_prev - q * x_curr)
            y_seq.append(y_prev - q * y_curr)
            return r_curr, x_curr, y_curr, r_seq, x_seq, y_seq

        x_next = x_prev - q * x_curr
        y_next = y_prev - q * y_curr

        r_seq.append(r_next)
        x_seq.append(x_next)
        y_seq.append(y_next)

        r_prev, r_curr = r_curr, r_next
        x_prev, x_curr = x_curr, x_next
        y_prev, y_curr = y_curr, y_next


def extended_binary_euclid(a, b):
    r_seq, x_seq, y_seq = [], [], []

    g = 1
    while a % 2 == 0 and b % 2 == 0:
        a //= 2
        b //= 2
        g *= 2

    u, v = a, b
    A, B = 1, 0
    C, D = 0, 1

    r_seq.append(v)
    x_seq.append(C)
    y_seq.append(D)

    while u != 0:
        while u % 2 == 0:
            u //= 2
            if A % 2 == 0 and B % 2 == 0:
                A, B = A // 2, B // 2
            else:
                A, B = (A + b) // 2, (B - a) // 2

        while v % 2 == 0:
            v //= 2
            if C % 2 == 0 and D % 2 == 0:
                C, D = C // 2, D // 2
            else:
                C, D = (C + b) // 2, (D - a) // 2

        if u >= v:
            u, A, B = u - v, A - C, B - D
        else:
            v, C, D = v - u, C - A, D - B

        r_seq.append(v)
        x_seq.append(C)
        y_seq.append(D)

    return g * v, C, D, r_seq, x_seq, y_seq


def extended_euclid_truncated(a, b):
    r_seq, x_seq, y_seq = [a, b], [1, 0], [0, 1]
    r_prev, r_curr = a, b
    x_prev, x_curr = 1, 0
    y_prev, y_curr = 0, 1

    while True:
        q = r_prev // r_curr
        r_next = r_prev % r_curr

        if r_next == 0:
            r_seq.append(0)
            x_seq.append(x_prev - q * x_curr)
            y_seq.append(y_prev - q * y_curr)
            return r_curr, x_curr, y_curr, r_seq, x_seq, y_seq

        if r_next > r_curr / 2:
            r_next_mod = r_curr - r_next
            x_next_mod = (q + 1) * x_curr - x_prev
            y_next_mod = (q + 1) * y_curr - y_prev

            r_seq.append(r_next_mod)
            x_seq.append(x_next_mod)
            y_seq.append(y_next_mod)

            r_prev, r_curr = r_curr, r_next_mod
            x_prev, x_curr = x_curr, x_next_mod
            y_prev, y_curr = y_curr, y_next_mod
        else:
            x_next = x_prev - q * x_curr
            y_next = y_prev - q * y_curr

            r_seq.append(r_next)
            x_seq.append(x_next)
            y_seq.append(y_next)

            r_prev, r_curr = r_curr, r_next
            x_prev, x_curr = x_curr, x_next
            y_prev, y_curr = y_curr, y_next


pairs = [
    (num1, num2),
    (num3, num4),
    (num5, num6)
]

# цикл по каждой паре
for idx, (a, b) in enumerate(pairs, 1):
    # по условию a должно быть >= b, если нет - меняем местами для корректности
    if a < b:
        a, b = b, a

    print("\n" + "=" * 90)
    print(f"=== ТЕСТИРОВАНИЕ ПАРЫ №{idx} ===")
    print(f"a = {a}")
    print(f"b = {b}")
    print("=" * 90)

    # 1 расширенный Евклид
    start_time = time.perf_counter()
    gcd1, x1, y1, r_seq1, x_seq1, y_seq1 = extended_euclid(a, b)
    time1 = time.perf_counter() - start_time
    print_sequences("1. Расширенный алгоритм Евклида", r_seq1, x_seq1, y_seq1)
    print(f"Результат: НОД = {gcd1}")
    print(f"Коэффициенты: x = {x1}, y = {y1}")
    print(f"Проверка (a*x + b*y = НОД): {a * x1 + b * y1 == gcd1} ({a * x1 + b * y1})")
    print(f"Время выполнения: {time1:.6f} сек")

    # 2 бинарный расширенный Евклид
    start_time = time.perf_counter()
    gcd2, x2, y2, r_seq2, x_seq2, y_seq2 = extended_binary_euclid(a, b)
    time2 = time.perf_counter() - start_time
    print_sequences("2. Расширенный бинарный алгоритм Евклида", r_seq2, x_seq2, y_seq2)
    print(f"Результат: НОД = {gcd2}")
    print(f"Коэффициенты: x = {x2}, y = {y2}")
    print(f"Проверка (a*x + b*y = НОД): {a * x2 + b * y2 == gcd2} ({a * x2 + b * y2})")
    print(f"Время выполнения: {time2:.6f} сек")

    # 3 расширенный Евклид с усеченными остатками
    start_time = time.perf_counter()
    gcd3, x3, y3, r_seq3, x_seq3, y_seq3 = extended_euclid_truncated(a, b)
    time3 = time.perf_counter() - start_time
    print_sequences("3. Евклид с усеченными остатками", r_seq3, x_seq3, y_seq3)
    print(f"Результат: НОД = {gcd3}")
    print(f"Коэффициенты: x = {x3}, y = {y3}")
    print(f"Проверка (a*x + b*y = НОД): {a * x3 + b * y3 == gcd3} ({a * x3 + b * y3})")
    print(f"Время выполнения: {time3:.6f} сек")