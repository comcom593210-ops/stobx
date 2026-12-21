import os, re, sys, random, subprocess, collections
from concurrent.futures import ThreadPoolExecutor

N = int(sys.argv[1]) if len(sys.argv) > 1 else 1000
STOBX = ["./build/stobx_llvm", "--strict-intent", "--no-fix", "--run"]
D = "/tmp/fzh"; os.makedirs(D, exist_ok=True)
BORROW = {"E0382","E0499","E0502","E0503","E0505","E0506","E0507","E0597","E0716","E0515","E0381","E0384","E0594","E0596","E0373","E0713","E0521","E0621"}
BAD_RT = re.compile(r"double free|segmentation fault|core dumped|corrupted|AddressSanitizer|Aborted", re.I)

S_HEAD = """struct Holder<'a> { s: &'a i64; }
struct Pair { a: List<i64>; b: i64; }
own do take(a: List<i64>) -> u64 { return a.len(); }
own do consumePair(p: Pair) -> i64 { return p.b; }
read do pick<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { return a; }
read do pick2<'a, 'b>(a: &'a i64, b: &'b i64) -> &'b i64 { return b; }
do main() -> i32 {
"""
R_HEAD = """#![allow(warnings)]
struct Holder<'a> { s: &'a i64 }
struct Pair { a: Vec<i64>, b: i64 }
fn take(a: Vec<i64>) -> u64 { a.len() as u64 }
fn consumePair(p: Pair) -> i64 { p.b }
fn pick<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { a }
fn pick2<'a, 'b>(a: &'a i64, b: &'b i64) -> &'b i64 { b }
fn main() {
"""

def to_rust(l):
    l = re.sub(r"\bpri\((.*)\);", r'println!("{}", \1);', l)
    l = l.replace("List::new()", "Vec::new()").replace("List<i64>", "Vec<i64>")
    l = l.replace("Pair { a: v, b: ", "Pair { a: v, b: ")
    return re.sub(r"\b(if|while) \((.*)\) \{", r"\1 \2 {", l)

def build(rnd):
    L = ["let flag: bool = true;", "let mut x: i64 = 1;", "let mut y: i64 = 2;", "let mut v: List<i64> = List::new();", "v.push(1);"]
    k = 0
    def nk(): nonlocal k; k += 1; return k
    for _ in range(rnd.randint(4, 7)):
        op = rnd.choice([
            "nested_esc", "nested_pick2", "while_if_move", "reborrow_chain",
            "holder_mutate", "elem_branch_push", "pair_move", "double_holder",
            "reinit_while", "pick_nested_shadow"
        ])
        j = nk(); t = rnd.choice("xy"); val = rnd.randint(1, 9)
        if op == "nested_esc":
            L += [f"let mut r{j} = &x;", "if (flag) {", "if (flag) {", f"let z{j}: i64 = {val};", f"r{j} = &z{j};" if rnd.random() < 0.7 else f"r{j} = &y;", "}", "}", f"pri(*r{j});"]
        elif op == "nested_pick2":
            L += [f"let mut r{j} = &x;", "if (flag) {", f"let z{j}: i64 = {val};", f"r{j} = pick2(&z{j}, &{t});" if rnd.random() < 0.5 else f"r{j} = pick2(&{t}, &z{j});", "}", f"pri(*r{j});"]
        elif op == "while_if_move":
            L += [f"let mut i{j}: i64 = 0;", f"while (i{j} < 2) {{", "if (flag) {", "pri(take(v));" if rnd.random() < 0.6 else f"v.push({val});", "}", f"v = List::new();" if rnd.random() < 0.5 else f"v.push({val});", f"i{j} = i{j} + 1;", "}"]
        elif op == "reborrow_chain":
            L += [f"let a{j} = &mut {t};", f"*a{j} = {val};", f"let b{j} = &{t};", f"pri(*b{j});" if rnd.random() < 0.7 else f"pri(*a{j});"]
        elif op == "holder_mutate":
            L += [f"let h{j}: Holder = Holder {{ s: &{t} }};", f"{t} = {val};" if rnd.random() < 0.5 else f"pri({t} + 1);", f"pri(*h{j}.s);"]
        elif op == "elem_branch_push":
            L += [f"let e{j} = &v[0];", "if (flag) {", f"v.push({val});" if rnd.random() < 0.6 else "pri(v.len());", "}", f"pri(*e{j});"]
        elif op == "pair_move":
            L += [f"let p{j}: Pair = Pair {{ a: v, b: {val} }};", f"pri(consumePair(p{j}));", "v = List::new(); v.push(1);" if rnd.random() < 0.6 else "pri(v.len());"]
        elif op == "double_holder":
            L += [f"let h1_{j}: Holder = Holder {{ s: &x }};", f"let h2_{j}: Holder = Holder {{ s: &y }};", f"x = {val};" if rnd.random() < 0.4 else f"pri(*h1_{j}.s);", f"pri(*h2_{j}.s);"]
        elif op == "reinit_while":
            L += [f"v = List::new();", f"v.push({val});", f"let mut w{j}: i64 = 0;", f"while (w{j} < 2) {{", f"v.push(w{j});", f"w{j} = w{j} + 1;", "}", "pri(v.len());"]
        elif op == "pick_nested_shadow":
            L += [f"let r{j} = pick(&x, &y);", f"let m{j} = &mut {t};", f"*m{j} = {val};" if rnd.random() < 0.6 else f"pri(*m{j});", f"pri(*r{j});"]
    return L + ["pri(x);", "pri(y);"]

def nums(s): return [l.strip() for l in s.splitlines() if re.fullmatch(r"\s*-?\d+\s*", l)]

def run_one(i):
    body = build(random.Random(20261220 + i))
    sp, rp, rm, bn = f"{D}/p{i}.stobx", f"{D}/p{i}.rs", f"{D}/p{i}.rmeta", f"{D}/p{i}.bin"
    sc = S_HEAD + "".join(f" {l}\n" for l in body) + " return 0;\n}\n"
    rc_src = R_HEAD + "".join(f" {to_rust(l)}\n" for l in body) + "}\n"
    open(sp, "w").write(sc); open(rp, "w").write(rc_src)
    try:
        rc = subprocess.run(["rustc", "--edition", "2021", "--emit=metadata", "-o", rm, rp], capture_output=True, text=True, timeout=60)
        rust_ok = rc.returncode == 0
        rcodes = re.findall(r"error\[(E\d+)\]", rc.stderr)
        if not rust_ok and (not rcodes or not (set(rcodes) & BORROW)): return ("GEN_BUG", None, rc.stderr[:180], sc)
        sr = subprocess.run(STOBX + [sp], capture_output=True, text=True, timeout=20)
        out = sr.stdout + sr.stderr
        scodes = re.findall(r"\[([OIAC]\d{3})\]", out)
        if sr.returncode < 0 or sr.returncode >= 128 or BAD_RT.search(out): return ("CRASH", None, out[:200], sc)
        if sr.returncode == 0:
            if not rust_ok: return ("FALSE_ACCEPT", None, f"RUSTC: {rc.stderr.splitlines()[0]}\nSTOBX: {out[:160]}", sc)
            subprocess.run(["rustc", "--edition", "2021", "-o", bn, rp], capture_output=True, text=True, timeout=60)
            rr = subprocess.run([bn], capture_output=True, text=True, timeout=10)
            return ("AGREE_OK" if nums(rr.stdout) == nums(sr.stdout) else "OUT_MISMATCH", None, "", sc)
        if scodes:
            return ("FALSE_REJECT" if rust_ok else "AGREE_REJECT", None if rust_ok else (rcodes[0], scodes[0]), out[:160], sc)
        return ("OTHER_OK" if rust_ok else "OTHER_BAD", None, out[:160], sc)
    except subprocess.TimeoutExpired:
        return ("TIMEOUT", None, "", sc)
    finally:
        for p in (sp, rp, rm, bn):
            try: os.remove(p)
            except OSError: pass

cats, pairs, shown = collections.Counter(), collections.Counter(), collections.Counter()
with ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as ex:
    for idx, (c, pr, msg, sc) in enumerate(ex.map(run_one, range(N)), 1):
        cats[c] += 1
        if pr: pairs[pr] += 1
        if c in ("FALSE_ACCEPT", "CRASH", "OUT_MISMATCH", "FALSE_REJECT", "GEN_BUG") and shown[c] < 3:
            shown[c] += 1
            print(f"\n### {c} (#{idx})\n{msg}\n{sc}", flush=True)
        if idx % 200 == 0:
            print(f"... {idx}/{N} OK={cats['AGREE_OK']} REJ={cats['AGREE_REJECT']} FA={cats['FALSE_ACCEPT']} FR={cats['FALSE_REJECT']}", flush=True)

print("\n===== HARD FUZZ SUMMARY =====")
for k, v in sorted(cats.items()): print(f"{k:16s} {v}")
print("\nrustc -> stobx:")
for (a, b), n in sorted(pairs.items()): print(f" {a:6s} -> {b} x{n}")
