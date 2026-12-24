import random, subprocess, sys, time, os
from concurrent.futures import ThreadPoolExecutor

N = int(sys.argv[1]) if len(sys.argv) > 1 else 5000
BIN = "./build/stobx_llvm"
TMP = "/tmp/omega"
os.makedirs(TMP, exist_ok=True)

S_HDR = """
do push_v(edit v: List<i64>, x: i64) { v.push(x); }
do bump0(edit v: List<i64>, d: i64) { v[0] = v[0] + d; }
do peek0(read v: List<i64>) -> i64 { if (v.len() == 0) { return 0; } return v[0]; }
do sum2(read a: List<i64>, read b: List<i64>) -> i64 { return peek0(a) + peek0(b); }
do clash_er(edit a: List<i64>, read b: List<i64>) -> i64 { if (a.len() > 0) { a[0] = a[0] + 1; } return peek0(b); }
do clash_ee(edit a: List<i64>, edit b: List<i64>) { if (a.len() > 0) { a[0] = a[0] + 1; } if (b.len() > 0) { b[0] = b[0] + 2; } }
do take_v(own v: List<i64>) -> i64 { return peek0(v); }
do mul_a(auto a: i64, auto b: i64) -> i64 { return a * b; }
do add_t(task a: i64, task b: i64) -> i64 { return a + b; }
"""

R_HDR = """
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn push_v(v: &mut Vec<i64>, x: i64) { v.push(x); }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn bump0(v: &mut Vec<i64>, d: i64) { v[0] = v[0] + d; }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn peek0(v: &Vec<i64>) -> i64 { if v.len() == 0 { return 0; } v[0] }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn sum2(a: &Vec<i64>, b: &Vec<i64>) -> i64 { peek0(a) + peek0(b) }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn clash_er(a: &mut Vec<i64>, b: &Vec<i64>) -> i64 { if a.len() > 0 { a[0] = a[0] + 1; } peek0(b) }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn clash_ee(a: &mut Vec<i64>, b: &mut Vec<i64>) { if a.len() > 0 { a[0] = a[0] + 1; } if b.len() > 0 { b[0] = b[0] + 2; } }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn take_v(v: Vec<i64>) -> i64 { peek0(&v) }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn mul_a(a: i64, b: i64) -> i64 { a * b }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn add_t(a: i64, b: i64) -> i64 { a + b }
"""

def gen_stmt(rng, depth, vars_l, imm_l, w_ctr):
    ops = ["push", "bump", "peek", "sum2", "take", "reinit", "clash_er", "clash_ee", "edit_imm", "math", "print"]
    if depth < 2:
        ops += ["if", "while", "if", "while"]
    op = rng.choice(ops)
    v = rng.choice(vars_l)
    v2 = rng.choice(vars_l)
    k = rng.randint(1, 9)
    ind = "  " * (depth + 1)

    if op == "push":
        return (f"{ind}push_v({v}, {k});", f"{ind}push_v(&mut {v}, {k});")
    if op == "bump":
        return (f"{ind}if ({v}.len() > 0) {{ bump0({v}, {k}); }}", f"{ind}if {v}.len() > 0 {{ bump0(&mut {v}, {k}); }}")
    if op == "peek":
        return (f"{ind}pri(peek0({v}));", f"{ind}println!(\"{{}}\", peek0(&{v}));")
    if op == "sum2":
        return (f"{ind}pri(sum2({v}, {v2}));", f"{ind}println!(\"{{}}\", sum2(&{v}, &{v2}));")
    if op == "take":
        return (f"{ind}pri(take_v({v}));", f"{ind}println!(\"{{}}\", take_v({v}));")
    if op == "reinit":
        return (f"{ind}{v} = List::new(); push_v({v}, {k});", f"{ind}{v} = Vec::new(); push_v(&mut {v}, {k});")
    if op == "clash_er":
        return (f"{ind}pri(clash_er({v}, {v2}));", f"{ind}println!(\"{{}}\", clash_er(&mut {v}, &{v2}));")
    if op == "clash_ee":
        return (f"{ind}clash_ee({v}, {v2});", f"{ind}clash_ee(&mut {v}, &mut {v2});")
    if op == "edit_imm":
        iv = rng.choice(imm_l)
        return (f"{ind}push_v({iv}, {k});", f"{ind}push_v(&mut {iv}, {k});")
    if op == "math":
        return (f"{ind}pri(add_t(mul_a({k}, 2), peek0({v})));", f"{ind}println!(\"{{}}\", add_t(mul_a({k}, 2), peek0(&{v})));")
    if op == "print":
        return (f"{ind}pri(mul_a({k}, 3));", f"{ind}println!(\"{{}}\", mul_a({k}, 3));")
    if op == "if":
        cond = rng.choice(["flag", "flagF", f"{k} > 4"])
        n1 = rng.randint(1, 3)
        n2 = rng.randint(1, 3)
        t = [gen_stmt(rng, depth + 1, vars_l, imm_l, w_ctr) for _ in range(n1)]
        e = [gen_stmt(rng, depth + 1, vars_l, imm_l, w_ctr) for _ in range(n2)]
        st = f"{ind}if ({cond}) {{\n" + "\n".join(x[0] for x in t) + f"\n{ind}}} else {{\n" + "\n".join(x[0] for x in e) + f"\n{ind}}}"
        rt = f"{ind}if {cond.replace('flagF','flag_f')} {{\n" + "\n".join(x[1] for x in t) + f"\n{ind}}} else {{\n" + "\n".join(x[1] for x in e) + f"\n{ind}}}"
        return (st, rt)
    # while
    w_ctr[0] += 1
    wn = f"w{w_ctr[0]}"
    lim = rng.randint(1, 2)
    nb = rng.randint(1, 3)
    b = [gen_stmt(rng, depth + 1, vars_l, imm_l, w_ctr) for _ in range(nb)]
    st = f"{ind}let mut {wn}: i64 = 0;\n{ind}while ({wn} < {lim}) {{\n" + "\n".join(x[0] for x in b) + f"\n{ind}  {wn} = {wn} + 1;\n{ind}}}"
    rt = f"{ind}let mut {wn}: i64 = 0;\n{ind}while {wn} < {lim} {{\n" + "\n".join(x[1] for x in b) + f"\n{ind}  {wn} += 1;\n{ind}}}"
    return (st, rt)

def gen_legacy_deep(rng):
    atk = rng.choice([
        "let r = &a;",
        "let r = &mut a;",
        "push_v(&mut a, 1);",
        "pri(peek0(&a));",
        "pri(*a);",
        "do bad(v: &mut List<i64>) { v.push(1); }",
        "do bad(v: &'a List<i64>) -> i64 { return 0; }",
        "do bad(x: i64) -> &i64 { return x; }",
    ])
    if atk.startswith("do "):
        return f"{atk}\ndo main() -> i32 {{ return 0; }}\n"
    return S_HDR + f"""
do main() -> i32 {{
  let mut a: List<i64> = List::new();
  a.push(1);
  let mut i: i64 = 0;
  while (i < 2) {{
    if (i == 0) {{
      {atk}
    }}
    i = i + 1;
  }}
  return 0;
}}
"""

def worker(idx):
    rng = random.Random(777000 + idx)
    sp = f"{TMP}/p{idx}.stobx"
    rp = f"{TMP}/p{idx}.rs"
    rb = f"{TMP}/p{idx}_rs"

    # 10% deep legacy I010 sneak attacks
    if idx % 10 == 0:
        code = gen_legacy_deep(rng)
        open(sp, "w").write(code)
        r = subprocess.run([BIN, "--strict-intent", "--no-fix", sp], capture_output=True, text=True)
        out = r.stdout + r.stderr
        if r.returncode != 0 and "I010" in out:
            return ("I010_BLOCKED", None, None)
        return ("I010_LEAK", code, out[:200])

    # 90% full differential programs vs rustc 1.100.1
    vars_l = ["a", "b", "c"]
    imm_l = ["im1"]
    w_ctr = [0]
    n_stmts = rng.randint(5, 11)
    stmts = [gen_stmt(rng, 0, vars_l, imm_l, w_ctr) for _ in range(n_stmts)]
    scode = S_HDR + """
do main() -> i32 {
  let flag: bool = true;
  let flagF: bool = false;
  let mut a: List<i64> = List::new();
  let mut b: List<i64> = List::new();
  let mut c: List<i64> = List::new();
  let im1: List<i64> = List::new();
  push_v(a, 3);
  push_v(b, 5);
  push_v(c, 7);
""" + "\n".join(x[0] for x in stmts) + "\n  return 0;\n}\n"

    rcode = R_HDR + """
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn main() {
  let flag: bool = true;
  let flag_f: bool = false;
  let mut a: Vec<i64> = Vec::new();
  let mut b: Vec<i64> = Vec::new();
  let mut c: Vec<i64> = Vec::new();
  let im1: Vec<i64> = Vec::new();
  push_v(&mut a, 3);
  push_v(&mut b, 5);
  push_v(&mut c, 7);
""" + "\n".join(x[1] for x in stmts) + "\n}\n"

    open(sp, "w").write(scode)
    open(rp, "w").write(rcode)

    rc = subprocess.run(["rustc", "--edition", "2021", rp, "-o", rb], capture_output=True, text=True)
    r_ok = (rc.returncode == 0)
    sc = subprocess.run([BIN, "--strict-intent", "--no-fix", "--run", sp], capture_output=True, text=True)
    s_ok = (sc.returncode == 0)

    if not r_ok and not s_ok:
        return ("AGREE_REJECT", None, None)
    if r_ok and not s_ok:
        return ("FR", scode, (sc.stdout + sc.stderr).strip()[:200])
    if not r_ok and s_ok:
        return ("FA", scode, rc.stderr.strip()[:200])
    # Both accepted -> compare stdout
    rr = subprocess.run([rb], capture_output=True, text=True)
    try: os.remove(rb)
    except OSError: pass
    if rr.stdout == sc.stdout:
        return ("AGREE_OK", None, None)
    return ("OM", scode, f"rs={rr.stdout!r} st={sc.stdout!r}")

t0 = time.time()
counts = {}
samples = {}
with ThreadPoolExecutor(max_workers=2) as ex:
    for done, (cat, code, info) in enumerate(ex.map(worker, range(N)), 1):
        counts[cat] = counts.get(cat, 0) + 1
        if cat in ("FA", "FR", "OM", "I010_LEAK") and cat not in samples:
            samples[cat] = (done, code, info)
        if done % 500 == 0 or done == N:
            print(f"... {done}/{N}  OK={counts.get('AGREE_OK',0)} REJ={counts.get('AGREE_REJECT',0)} I010={counts.get('I010_BLOCKED',0)} FA={counts.get('FA',0)} FR={counts.get('FR',0)} OM={counts.get('OM',0)} LEAK={counts.get('I010_LEAK',0)}  ({time.time()-t0:.1f}s)")

print("\n===== OMEGA 5000 SUMMARY =====")
for k in sorted(counts.keys()):
    print(f"  {k:14s}: {counts[k]}")
tot_diff = counts.get("AGREE_OK",0) + counts.get("AGREE_REJECT",0) + counts.get("FA",0) + counts.get("FR",0) + counts.get("OM",0)
agreed = counts.get("AGREE_OK",0) + counts.get("AGREE_REJECT",0)
if tot_diff:
    print(f"\n  AGREEMENT vs rustc 1.100.1: {agreed}/{tot_diff} ({100.0*agreed/tot_diff:.2f}%)")
for cat, (idx, code, info) in samples.items():
    print(f"\n--- FIRST {cat} (#{idx}) ---\n{info}\n{code[:600]}")
