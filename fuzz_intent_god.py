import random, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor

rng = random.Random(202612)
N = int(sys.argv[1]) if len(sys.argv) > 1 else 600
BIN = "./build/stobx_llvm"

HEADER = """
do push_v(edit v: List<i64>, x: i64) { v.push(x); }
do bump0(edit v: List<i64>, d: i64) { v[0] = v[0] + d; }
do peek0(read v: List<i64>) -> i64 { return v[0]; }
do sum2(read a: List<i64>, read b: List<i64>) -> i64 { return a[0] + b[0]; }
do clash_er(edit a: List<i64>, read b: List<i64>) -> i64 { a[0] = a[0] + 1; return b[0]; }
do clash_ee(edit a: List<i64>, edit b: List<i64>) { a[0] = a[0] + 1; b[0] = b[0] + 2; }
do take_v(own v: List<i64>) -> i64 { return v[0]; }
do mul_auto(auto a: i64, auto b: i64) -> i64 { return a * b; }
do task_add(task a: i64, task b: i64) -> i64 { return a + b; }
do raw_sub(raw a: i64, raw b: i64) -> i64 { return a - b; }
"""

def gen_valid(i):
    k = rng.randint(1, 15)
    m = rng.randint(2, 5)
    kind = rng.choice(["pipe", "dbl_read", "loop_edit", "loop_own_reinit", "chain_own", "str_trap", "if_reinit", "nested_math"])
    if kind == "pipe":
        body = f"""let mut a: List<i64> = List::new();
    push_v(a, {k});
    bump0(a, {m});
    pri(peek0(a));"""
        exp = str(k + m)
    elif kind == "dbl_read":
        body = f"""let mut a: List<i64> = List::new();
    push_v(a, {k});
    pri(sum2(a, a));"""
        exp = str(k * 2)
    elif kind == "loop_edit":
        body = f"""let mut a: List<i64> = List::new();
    push_v(a, {k});
    let mut i: i64 = 0;
    while (i < {m}) {{ bump0(a, 1); i = i + 1; }}
    pri(peek0(a));"""
        exp = str(k + m)
    elif kind == "loop_own_reinit":
        body = f"""let mut a: List<i64> = List::new();
    push_v(a, {k});
    let mut i: i64 = 0;
    while (i < {m}) {{
        let t: i64 = take_v(a);
        a = List::new();
        push_v(a, t + 1);
        i = i + 1;
    }}
    pri(peek0(a));"""
        exp = str(k + m)
    elif kind == "chain_own":
        body = f"""let mut a: List<i64> = List::new();
    push_v(a, {k});
    bump0(a, {m});
    let x: i64 = peek0(a);
    let y: i64 = take_v(a);
    pri(x + y);"""
        exp = str((k + m) * 2)
    elif kind == "str_trap":
        body = f"""let s: string = "&mut x * r -> &'a T";
    let p: i64 = mul_auto({k}, {m});
    let q: i64 = task_add(p, {k});
    pri(raw_sub(q, {k}));"""
        exp = str(k * m)
    elif kind == "if_reinit":
        body = f"""let mut a: List<i64> = List::new();
    push_v(a, {k});
    if ({m} > 1) {{
        let _t: i64 = take_v(a);
        a = List::new();
        push_v(a, _t + {m});
    }}
    pri(peek0(a));"""
        exp = str(k + m)
    else:
        body = f"""let mut a: List<i64> = List::new();
    let mut b: List<i64> = List::new();
    push_v(a, {k});
    push_v(b, {m});
    bump0(a, peek0(b));
    pri(mul_auto(peek0(a), peek0(b)));"""
        exp = str((k + m) * m)
    return ("VALID", kind, True, exp, False, HEADER + f"\ndo main() -> i32 {{\n    {body}\n    return 0;\n}}\n")

def gen_mem_bug(i):
    kind = rng.choice(["edit_imm", "dbl_edit", "edit_read", "read_after_own", "edit_after_own", "own_after_own", "own_in_loop", "cond_own_read", "cond_own_edit", "nested_edit_read"])
    if kind == "edit_imm":
        body = "let a: List<i64> = List::new(); push_v(a, 1);"
    elif kind == "dbl_edit":
        body = "let mut a: List<i64> = List::new(); push_v(a, 1); clash_ee(a, a);"
    elif kind == "edit_read":
        body = "let mut a: List<i64> = List::new(); push_v(a, 1); pri(clash_er(a, a));"
    elif kind == "read_after_own":
        body = "let mut a: List<i64> = List::new(); push_v(a, 1); pri(take_v(a)); pri(peek0(a));"
    elif kind == "edit_after_own":
        body = "let mut a: List<i64> = List::new(); push_v(a, 1); pri(take_v(a)); bump0(a, 1);"
    elif kind == "own_after_own":
        body = "let mut a: List<i64> = List::new(); push_v(a, 1); pri(take_v(a)); pri(take_v(a));"
    elif kind == "own_in_loop":
        body = "let mut a: List<i64> = List::new(); push_v(a, 1); let mut i: i64 = 0; while (i < 2) { pri(take_v(a)); i = i + 1; }"
    elif kind == "cond_own_read":
        body = "let mut a: List<i64> = List::new(); push_v(a, 1); if (a.len() > 0) { pri(take_v(a)); } pri(peek0(a));"
    elif kind == "cond_own_edit":
        body = "let mut a: List<i64> = List::new(); push_v(a, 1); if (a.len() > 0) { pri(take_v(a)); } bump0(a, 1);"
    else:
        body = "let mut a: List<i64> = List::new(); push_v(a, 1); pri(clash_er(a, a)); bump0(a, 2);"
    return ("MEM_BUG", kind, False, None, False, HEADER + f"\ndo main() -> i32 {{\n    {body}\n    return 0;\n}}\n")

def gen_legacy(i):
    kind = rng.choice(["param_mut", "param_ref", "param_lt", "ret_ref", "ret_mut", "local_ref", "local_mut", "local_idx_ref", "call_mut", "call_ref", "deref", "ret_local_ref"])
    cases = {
        "param_mut": "do f(v: &mut List<i64>) { v.push(1); }\ndo main() -> i32 { return 0; }",
        "param_ref": "do f(v: &List<i64>) -> i64 { return v[0]; }\ndo main() -> i32 { return 0; }",
        "param_lt": "do f(v: &'a List<i64>) -> i64 { return v[0]; }\ndo main() -> i32 { return 0; }",
        "ret_ref": "do f(x: i64) -> &i64 { return x; }\ndo main() -> i32 { return 0; }",
        "ret_mut": "do f(x: i64) -> &mut i64 { return x; }\ndo main() -> i32 { return 0; }",
        "local_ref": "do main() -> i32 { let x: i64 = 5; let r = &x; return 0; }",
        "local_mut": "do main() -> i32 { let mut x: i64 = 5; let r = &mut x; return 0; }",
        "local_idx_ref": "do main() -> i32 { let mut v: List<i64> = List::new(); v.push(1); let r = &v[0]; return 0; }",
        "call_mut": HEADER + "\ndo main() -> i32 { let mut v: List<i64> = List::new(); push_v(&mut v, 1); return 0; }",
        "call_ref": HEADER + "\ndo main() -> i32 { let mut v: List<i64> = List::new(); push_v(v, 1); pri(peek0(&v)); return 0; }",
        "deref": "do main() -> i32 { let x: i64 = 5; pri(*x); return 0; }",
        "ret_local_ref": "do f() -> i64 { let x: i64 = 5; return &x; }\ndo main() -> i32 { return 0; }",
    }
    return ("LEGACY_I010", kind, False, None, True, cases[kind] + "\n")

jobs = []
for i in range(N):
    r = i % 3
    jobs.append((i, gen_valid(i) if r == 0 else (gen_mem_bug(i) if r == 1 else gen_legacy(i))))

def run_one(item):
    idx, (cat, kind, should_pass, exp_out, must_i010, code) = item
    p = f"/tmp/god_{idx}.stobx"
    open(p, "w").write(code)
    cmd = [BIN, "--strict-intent", "--no-fix"] + (["--run"] if should_pass else []) + [p]
    r = subprocess.run(cmd, capture_output=True, text=True)
    out = (r.stdout + r.stderr)
    ok = True
    reason = ""
    if should_pass:
        if r.returncode != 0:
            ok, reason = False, f"REJECTED valid ({out.strip().splitlines()[-1][:80]})"
        elif exp_out is not None and exp_out not in r.stdout.splitlines():
            ok, reason = False, f"WRONG OUTPUT exp={exp_out} got={r.stdout.strip()!r}"
    else:
        if r.returncode == 0:
            ok, reason = False, "FALSE_ACCEPT!"
        elif must_i010 and "I010" not in out:
            ok, reason = False, f"BLOCKED WITHOUT I010 ({out.strip().splitlines()[0][:70]})"
    return (cat, kind, ok, reason, code)

t0 = time.time()
stats = {}
fails = []
with ThreadPoolExecutor(max_workers=2) as ex:
    for done, res in enumerate(ex.map(run_one, jobs), 1):
        cat, kind, ok, reason, code = res
        stats.setdefault(cat, [0, 0])
        stats[cat][0] += 1 if ok else 0
        stats[cat][1] += 1
        if not ok:
            fails.append((cat, kind, reason, code))
        if done % 150 == 0 or done == N:
            print(f"... {done}/{N}  fails={len(fails)}  elapsed={time.time()-t0:.1f}s")

print("\n===== GOD SUITE SUMMARY =====")
total_ok = sum(v[0] for v in stats.values())
for cat, (g, tot) in stats.items():
    print(f"  {cat:14s}: {g:4d} / {tot:4d}  ({100.0*g/tot:.2f}%)")
print(f"  TOTAL         : {total_ok:4d} / {N:4d}  ({100.0*total_ok/N:.2f}%)")
if fails:
    print(f"\nFIRST {min(3, len(fails))} FAILURE(S):")
    for cat, kind, reason, code in fails[:3]:
        print(f"--- [{cat}:{kind}] {reason}\n{code}")
else:
    print("\nVERDICT: UNDEFEATED GOD MODE CLEAN!")
