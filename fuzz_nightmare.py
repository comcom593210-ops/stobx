import os, re, sys, random, subprocess, collections
from concurrent.futures import ThreadPoolExecutor

N = int(sys.argv[1]) if len(sys.argv) > 1 else 5000
STOBX = ["./build/stobx_llvm", "--strict-intent", "--no-fix", "--run"]
D = "/tmp/fzn"; os.makedirs(D, exist_ok=True)
BORROW = {"E0382","E0499","E0502","E0503","E0505","E0506","E0507","E0597","E0716","E0515","E0381","E0384","E0594","E0596","E0373","E0713","E0521","E0621"}
BAD_RT = re.compile(r"double free|segmentation fault|core dumped|corrupted|AddressSanitizer|Aborted", re.I)

S_HEAD = """struct Holder<'a> { s: &'a i64; }
struct Pair { a: List<i64>; b: i64; }
own do take(a: List<i64>) -> u64 { return a.len(); }
own do consumePair(p: Pair) -> i64 { return p.b; }
read do pick3<'a, 'b, 'c>(a: &'a i64, b: &'b i64, c: &'c i64) -> &'b i64 { return b; }
read do pickBoth<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { return a; }
do main() -> i32 {
"""
R_HEAD = """#![allow(warnings)]
struct Holder<'a> { s: &'a i64 }
struct Pair { a: Vec<i64>, b: i64 }
fn take(a: Vec<i64>) -> u64 { a.len() as u64 }
fn consumePair(p: Pair) -> i64 { p.b }
fn pick3<'a, 'b, 'c>(a: &'a i64, b: &'b i64, c: &'c i64) -> &'b i64 { b }
fn pickBoth<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { a }
fn main() {
"""

def to_rust(l):
    l = re.sub(r"\bpri\((.*)\);", r'println!("{}", \1);', l)
    l = l.replace("List::new()", "Vec::new()").replace("List<i64>", "Vec<i64>")
    return re.sub(r"\b(if|while) \((.*)\) \{", r"\1 \2 {", l)

def build(rnd):
    L = ["let flag: bool = true;", "let mut x: i64 = 1;", "let mut y: i64 = 2;", "let mut z: i64 = 3;",
         "let mut v: List<i64> = List::new();", "v.push(1);"]
    k = 0
    def nk(): nonlocal k; k += 1; return k
    for _ in range(rnd.randint(4, 7)):
        op = rnd.choice([
            "triple_esc", "pick3_nest", "partial_move_ok", "partial_move_bad",
            "branch_reinit", "branch_asym", "chain_reassign", "field_borrow_mut",
            "while_if_borrow", "holder_chain", "move_then_borrow_elem"
        ])
        j = nk(); val = rnd.randint(1, 9); t = rnd.choice("xyz")
        if op == "triple_esc":
            L += [f"let mut r{j} = &x;", "if (flag) {", f"let mut i{j}: i64 = 0;",
                  f"while (i{j} < 1) {{", "if (flag) {", f"let loc{j}: i64 = {val};",
                  f"r{j} = &loc{j};" if rnd.random() < 0.7 else f"r{j} = &y;",
                  "}", f"i{j} = i{j} + 1;", "}", "}", f"pri(*r{j});"]
        elif op == "pick3_nest":
            L += [f"let mut r{j} = &x;", "if (flag) {", f"let loc{j}: i64 = {val};",
                  rnd.choice([
                      f"r{j} = pick3(&loc{j}, &y, &z);",
                      f"r{j} = pick3(&x, &loc{j}, &z);",
                      f"r{j} = pick3(&x, &y, &loc{j});",
                  ]), "}", f"pri(*r{j});"]
        elif op == "partial_move_ok":
            L += [f"let mut p{j}: Pair = Pair {{ a: v, b: {val} }};",
                  f"let mv{j} = p{j}.a;", f"pri(mv{j}.len());", f"pri(p{j}.b);",
                  "v = List::new();", "v.push(1);"]
        elif op == "partial_move_bad":
            L += [f"let mut p{j}: Pair = Pair {{ a: v, b: {val} }};",
                  f"let mv{j} = p{j}.a;", f"pri(mv{j}.len());",
                  f"pri(consumePair(p{j}));" if rnd.random() < 0.7 else f"pri(p{j}.a.len());",
                  "v = List::new();", "v.push(1);"]
        elif op == "branch_reinit":
            L += ["if (flag) {", "pri(take(v));", "v = List::new();", f"v.push({val});",
                  "} else {", f"v.push({val});", "}", "pri(v.len());"]
        elif op == "branch_asym":
            L += ["if (flag) {", "pri(take(v));", "} else {", "v = List::new();", f"v.push({val});",
                  "}", "pri(v.len());" if rnd.random() < 0.7 else f"v = List::new(); v.push({val});"]
        elif op == "chain_reassign":
            L += [f"let mut r{j} = &x;", "if (flag) {", f"r{j} = &y;", "}",
                  f"let m{j} = &mut {t};", f"*m{j} = {val};", f"pri(*r{j});"]
        elif op == "field_borrow_mut":
            L += [f"let mut tmp{j}: List<i64> = List::new();", f"tmp{j}.push(1);",
                  f"let mut p{j}: Pair = Pair {{ a: tmp{j}, b: {val} }};",
                  f"let fb{j} = &mut p{j}.b;",
                  f"p{j}.b = {val + 1};" if rnd.random() < 0.6 else f"*fb{j} = {val + 1};",
                  f"pri(*fb{j});"]
        elif op == "while_if_borrow":
            L += [f"let mut i{j}: i64 = 0;", f"while (i{j} < 2) {{",
                  f"let rb{j} = &v[0];", "if (flag) {",
                  f"v.push({val});" if rnd.random() < 0.6 else "pri(v.len());",
                  "}", f"pri(*rb{j});", f"i{j} = i{j} + 1;", "}"]
        elif op == "holder_chain":
            L += [f"let mut h{j}: Holder = Holder {{ s: &x }};",
                  f"let r{j} = pickBoth(&x, &y);",
                  f"{t} = {val};" if rnd.random() < 0.5 else f"pri({t} + 1);",
                  f"pri(*h{j}.s);", f"pri(*r{j});"]
        elif op == "move_then_borrow_elem":
            L += [f"pri(take(v));", f"let eb{j} = &v[0];" if rnd.random() < 0.7 else f"v = List::new(); v.push({val}); let eb{j} = &v[0];",
                  f"pri(*eb{j});", "v = List::new();", "v.push(1);"]
    return L + ["pri(x);", "pri(y);", "pri(z);"]

def nums(s): return [l.strip() for l in s.splitlines() if re.fullmatch(r"\s*-?\d+\s*", l)]

def run_one(i):
    body = build(random.Random(9999991 + i))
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
        if idx % 500 == 0:
            print(f"... {idx}/{N} OK={cats['AGREE_OK']} REJ={cats['AGREE_REJECT']} FA={cats['FALSE_ACCEPT']} FR={cats['FALSE_REJECT']} CR={cats['CRASH']}", flush=True)

print("\n===== NIGHTMARE SUMMARY =====")
for k, v in sorted(cats.items()): print(f"{k:16s} {v}")
print("\nrustc -> stobx:")
for (a, b), n in sorted(pairs.items()): print(f" {a:6s} -> {b} x{n}")
