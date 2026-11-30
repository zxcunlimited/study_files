import json
from math import exp, isqrt, log, sqrt
import os
import random
import sys
from time import perf_counter


DIRECTORY = os.path.dirname(os.path.abspath(__file__))


def start_stage(data, stage):
    now = perf_counter()
    times = data.setdefault("stage_seconds", {})
    if "stage" in data:
        previous = data["stage"]
        times[previous] = times.get(previous, 0) + now - data["_stage_started"]
    data["stage"] = stage
    data["_stage_started"] = now


def check_deadline(deadline):
    if perf_counter() >= deadline:
        raise TimeoutError("Достигнут лимит времени")


def keep_edges(first, last, row):
    if len(first) < 5:
        first.append(row)
    last.append(row)
    if len(last) > 5:
        del last[0]

def func(a, b, x, p, u, v):
    if 2 * x < p:
        x = a * x
        u += 1
    else:
        x = b * x
        v += 1
    return (x % p, u, v)

def p_method(p, a, q, b, *, data=None, deadline=float("inf")):
    data = {} if data is None else data
    u_c = random.randint(0, q)
    v_c = random.randint(0, q)
    u_d = u_c
    v_d = v_c
    c = (pow(a, u_c, p) * pow(b, v_c, p)) % p
    d = c
    first, last = [], []
    data.update(
        mapping="a*z mod p при 2*z < p, иначе b*z mod p",
        start={"u": u_c, "v": v_c, "c": c, "d": d},
        iterations=0, first_rows=first, last_rows=last,
    )
    start_stage(data, "walk")

    while True:
        check_deadline(deadline)
        c, u_c, v_c = func(a, b, c, p, u_c, v_c)
        d, u_d, v_d = func(a, b, d, p, u_d, v_d)
        d, u_d, v_d = func(a, b, d, p, u_d, v_d)
        data["iterations"] += 1
        keep_edges(first, last, {
            "iteration": data["iterations"], "c": c, "d": d,
            "log_a_c": [u_c % q, v_c % q], "log_a_d": [u_d % q, v_d % q],
        })

        if c == d:  # Решаем A*x ≡ B (mod q).
            A = (v_c - v_d) % q
            B = (u_d - u_c) % q
            data["congruence"] = {"coefficient": A, "right": B, "modulus": q}
            if A == 0:
                data["reason"] = "Совпадение не определяет x"
                return False

            inverse = pow(A, -1, q)
            x = (B * inverse) % q
            if 1 < x < q and pow(a, x, p) == b:
                return x
            data["reason"] = "Найденный x не удовлетворяет условию задачи"
            return False

def gelfond(p, a, q, b, *, data=None, deadline=float("inf"), block_size=100_000):
    data = {} if data is None else data
    # 1 шаг - получить s
    s = isqrt(q) + 1
    first, last = [], []
    data.update(
        s=s, block_size=block_size, pairs_built=0, checked_t=0,
        planned_t_checks=((s + block_size - 1) // block_size) * s,
        first_pairs=first, last_pairs=last, last_t=None,
    )

    # Расширенный алгоритм Евклида. Нужен только коэффициент при a^s.
    r_prev, r_curr = pow(a, s, p), p
    x_prev, x_curr = 1, 0
    while r_curr:
        quotient, remainder = divmod(r_prev, r_curr)
        r_prev, r_curr = r_curr, remainder
        x_prev, x_curr = x_curr, x_prev - quotient * x_curr

    factor = x_prev % p

    # Двоичный поиск числа
    def find_beta(table, value):
        left = 0
        right = len(table) - 1

        while left <= right:
            middle = (left + right) // 2
            remainder, beta = table[middle]

            if remainder == value:
                return beta
            if remainder < value:
                left = middle + 1
            else:
                right = middle - 1

        return None

    second_value = b
    for start in range(0, s, block_size):
        stop = min(start + block_size, s)
        k_range = [start, stop - 1]
        start_stage(data, "table")
        table = []
        for beta in range(start, stop):
            check_deadline(deadline)
            table.append((second_value, beta))
            keep_edges(first, last, [beta, second_value])
            data["pairs_built"] += 1
            second_value = second_value * factor % p
        check_deadline(deadline)
        start_stage(data, "sort")
        table.sort()

        start_stage(data, "search")
        value = 1  # a^0 mod p
        for alpha in range(s):
            check_deadline(deadline)
            beta = find_beta(table, value)
            data["last_t"] = alpha
            data["last_t_k_range"] = k_range
            data["checked_t"] += 1
            if beta is not None:
                x = (alpha + beta * s) % q
                data["match"] = {"k": beta, "t": alpha, "remainder": value}
                data["congruence"] = {"coefficient": 1, "right": alpha + beta * s, "modulus": q}
                if 1 < x < q and pow(a, x, p) == b:
                    return x
                return "Найденный x не удовлетворяет условию задачи"
            value = value * a % p

    data["full_range_checked"] = True
    return "Совпадение не найдено после полной проверки"


def base_method(p, a, q, b, *, data=None, deadline=float("inf"), max_attempts=None):
    data = {} if data is None else data
    data.update(
        a_tested=0, b_tested=0, relations_found=0,
        smooth_examples=[], b_relation=None,
    )

    # 1 шаг - сделать базу разложения
    start_stage(data, "base")
    estimated_limit = exp(sqrt(log(p) * log(log(p))))
    limit = min(estimated_limit, 10_000)
    base = [-1]
    base_complete = False
    try:
        with open(os.path.join(DIRECTORY, "p_list.txt"), encoding="ascii") as f:
            for line in f:
                check_deadline(deadline)
                prime = int(line)
                if prime > limit:
                    break
                base.append(prime)
        base_complete = True
    finally:
        data["base"] = {
            "limit": limit, "size": len(base), "last": base[-1], "complete": base_complete,
            "estimated_limit": estimated_limit,
        }
        if len(base) <= 20:
            data["base"]["elements"] = base

    target_relations = len(base) + len(base) // 4
    data["estimated_target_relations"] = target_relations
    if max_attempts is None:
        max_attempts = len(base)
    data["max_attempts_per_search"] = max_attempts
    primes = base[1:]
    prime_set = set(primes)

    # 2 шаг - собрать множество B-гладких чисел
    def decomposition(value, sign):
        vector = {-1: 1} if sign else {}
        for prime in primes:
            if value == 1:
                break
            if prime * prime > value:
                # Все меньшие делители уже проверены, остаток — простой.
                if value not in prime_set:
                    return None
                vector[value] = 1
                return vector
            while value % prime == 0:
                vector[prime] = vector.get(prime, 0) + 1
                value //= prime
        return vector if value == 1 else None

    def describe_relation(power, value, vector):
        return {
            "power": power, "remainder": value,
            "exponents_by_base_element": vector,
        }

    set_u = set()
    relations = []

    start_stage(data, "smooth_a")
    for _ in range(max_attempts):
        check_deadline(deadline)
        u = random.randint(1, q - 1)
        if u in set_u:
            continue
        set_u.add(u)
        value = pow(a, u, p)
        vector = decomposition(value, False)
        if vector is None:
            vector = decomposition(p - value, True)
        data["a_tested"] = len(set_u)
        if vector is not None:
            relations.append((u, value, vector))
            data["relations_found"] = len(relations)
            if len(data["smooth_examples"]) < 5:
                data["smooth_examples"].append(describe_relation(u, value, vector))
            if len(relations) >= target_relations:
                break

    # 3 шаг - подобрать v такое чтоб b^v раскладывалось, по сути повторение шага 2 до первого найденного
    set_v = set()
    b_relation = None
    start_stage(data, "smooth_b")
    for _ in range(max_attempts):
        check_deadline(deadline)
        v = random.randint(1, q - 1)
        if v in set_v:
            continue
        set_v.add(v)
        value = pow(b, v, p)
        vector = decomposition(value, False)
        if vector is None:
            vector = decomposition(p - value, True)
        data["b_tested"] = len(set_v)
        if vector is not None:
            b_relation = (v, value, vector)
            data["b_relation"] = describe_relation(v, value, vector)
            break
    if b_relation is None:
        return "Не удалось найти B-гладкое b^v"

    # Шаги 4 и 5. Выразить вектор для b^v через векторы для a^u.
    def step5(relations, b_relation, q):
        v, _, beta = b_relation

        # Одно уравнение на элемент базы, включая -1. Неизвестные — d_i.
        equations = {prime: {} for prime in beta}
        for i, (_, _, vector) in enumerate(relations):
            check_deadline(deadline)
            for prime, alpha_ij in vector.items():
                coefficient = alpha_ij % q
                if coefficient:
                    equations.setdefault(prime, {})[i] = coefficient

        pivots = {}
        for prime in sorted(equations, key=lambda prime: len(equations[prime])):
            check_deadline(deadline)
            row = equations.pop(prime)
            rhs = beta.get(prime, 0) % q
            while row:
                check_deadline(deadline)
                i = min(row)

                if i not in pivots:
                    inverse = pow(row[i], -1, q)
                    row = {k: alpha * inverse % q for k, alpha in row.items()}
                    pivots[i] = (row, rhs * inverse % q)
                    break

                pivot_row, pivot_rhs = pivots[i]
                factor = row[i]

                for k, alpha in pivot_row.items():
                    coefficient = (row.get(k, 0) - factor * alpha) % q
                    if coefficient:
                        row[k] = coefficient
                    else:
                        row.pop(k, None)

                rhs = (rhs - factor * pivot_rhs) % q

            if not row and rhs:
                return None  # Получили 0 ≡ ненулевое число (mod q).

        # Обратная подстановка. Свободные d_i оставляем равными нулю.
        d = [0] * len(relations)
        for i in sorted(pivots, reverse=True):
            check_deadline(deadline)
            row, rhs = pivots[i]
            known_sum = sum(alpha * d[k] for k, alpha in row.items() if k != i)
            d[i] = (rhs - known_sum) % q

        rhs = sum(d_i * u for d_i, (u, _, _) in zip(d, relations)) % q
        return v, rhs

    start_stage(data, "elimination")
    data["elimination_method"] = "Метод Гаусса по модулю q, сначала строки с меньшим числом коэффициентов"
    result = step5(relations, b_relation, q)
    if result is None:
        return "Собранные векторы не выражают вектор для b^v"

    v, rhs = result
    # Шаг 6. Решаем v * x ≡ rhs (mod q).
    start_stage(data, "solve")
    data["congruence"] = {"coefficient": v, "right": rhs, "modulus": q}
    data["solution_method"] = "Умножение на обратный элемент v по модулю q"
    x = (rhs * pow(v, -1, q)) % q

    if not (1 < x < q and pow(a, x, p) == b):
        return "Найденный x не удовлетворяет условию задачи"

    return x

def estimate_remaining(method, data, q):
    times = data["stage_seconds"]
    if method == "pollard":
        # Из методички 2.82*sqrt(q) вычислений f, в каждой итерации три.
        expected = 2.82 * sqrt(q) / 3
        iterations = data.get("iterations", 0)
        if 0 < iterations < expected:
            return (expected - iterations) * times["walk"] / iterations
    elif method == "gelfond" and "s" in data:
        remaining_pairs = data["s"] - data["pairs_built"]
        remaining_checks = data["planned_t_checks"] - data["checked_t"]
        if data["pairs_built"] and data["checked_t"]:
            return (
                remaining_pairs * (times["table"] + times.get("sort", 0)) / data["pairs_built"]
                + remaining_checks * times["search"] / data["checked_t"]
            )
    elif method == "base" and "estimated_target_relations" in data:
        found = data["relations_found"]
        remaining = max(0, data["estimated_target_relations"] - found)
        if found and remaining:
            return remaining * times["smooth_a"] / found
    return None


def run_method(name, method, p, a, q, b, seconds, **options):
    data = {}
    start_stage(data, "initialization")
    started = data["_stage_started"]
    data.update(method=name, p=p, a=a, q=q, b=b, time_limit_seconds=seconds)
    deadline = float("inf") if seconds is None else started + seconds
    try:
        result = method(p, a, q, b, data=data, deadline=deadline, **options)
    except TimeoutError as error:
        data.update(status="time_limit", reason=str(error))
    except KeyboardInterrupt:
        data.update(status="interrupted", reason="Остановлено пользователем")
    else:
        if type(result) is int:
            data.update(status="found", x=result, verification=pow(a, result, p))
        elif data.get("full_range_checked"):
            data.update(status="no_solution", reason=result)
        else:
            data["status"] = "incomplete"
            if isinstance(result, str):
                data["reason"] = result

    start_stage(data, data["stage"])
    data["elapsed_seconds"] = data.pop("_stage_started") - started
    if data["status"] in {"time_limit", "interrupted", "incomplete"}:
        data["remaining_seconds_estimate"] = estimate_remaining(name, data, q)
    return data


def compact_report(data):
    common = (
        "method", "p", "a", "q", "b", "status", "reason", "x", "verification",
        "congruence", "elapsed_seconds", "time_limit_seconds", "remaining_seconds_estimate",
    )
    fields = {
        "pollard": ("mapping", "start", "iterations", "first_rows", "last_rows"),
        "gelfond": (
            "s", "block_size", "pairs_built", "first_pairs", "last_pairs",
            "checked_t", "last_t", "last_t_k_range", "match",
        ),
        "base": (
            "base", "a_tested", "relations_found", "estimated_target_relations",
            "smooth_examples", "b_relation", "elimination_method", "solution_method",
        ),
    }
    method = data["method"]
    report = {key: data[key] for key in common + fields[method] if data.get(key) is not None}

    # Время этих этапов используется для отчёта и оценки длительных прогонов.
    stages = {"pollard": (), "gelfond": ("table", "sort", "search"),
              "base": ("smooth_a", "elimination")}
    times = data.get("stage_seconds", {})
    report_times = {stage: times[stage] for stage in stages[method] if stage in times}
    if report_times:
        report["stage_seconds"] = report_times
    if "base" in report and report["base"].get("complete"):
        report["base"] = {key: value for key, value in report["base"].items() if key != "complete"}
    return report


def main():
    arguments = sys.argv[1:]
    if arguments[:1] == ["--method"]:
        arguments = arguments[1:]
    selected_method = arguments[0] if arguments else "all"
    p, a, q, b = 566911787706883055639, 3, 283455893853441527819, 7
    methods = {
        "pollard": (p_method, 60, {}),
        "gelfond": (gelfond, 60, {}),
        "base": (base_method, None, {"max_attempts": 5_000_000}),
    }
    output = os.path.join(DIRECTORY, "lab4_results.json")
    reports = []
    if os.path.exists(output):
        with open(output, encoding="utf-8") as file:
            reports = [compact_report(record) for record in json.load(file)]

    print(f"Файл результатов: {output}", flush=True)
    selected = methods if selected_method == "all" else (selected_method,)
    for name in selected:
        method, seconds, options = methods[name]
        limit_message = "без лимита по времени" if seconds is None else f"лимит {seconds:g} с"
        print(f"{name}: запуск, {limit_message}", flush=True)
        result = run_method(name, method, p, a, q, b, seconds, **options)
        reports.append(compact_report(result))
        temporary = output + ".tmp"
        with open(temporary, "w", encoding="utf-8") as file:
            json.dump(reports, file, ensure_ascii=False, indent=2)
        os.replace(temporary, output)
        if result["status"] == "found":
            summary = f"x = {result['x']}"
        elif result["status"] == "time_limit":
            summary = "лимит времени, прогресс сохранён"
        else:
            summary = result["reason"]
        print(f"{name}: {summary} ({result['elapsed_seconds']:.2f} с)", flush=True)
        if result["status"] == "interrupted":
            break

if __name__ == "__main__":
    main()
