import random, subprocess, sys, time, os
from concurrent.futures import ThreadPoolExecutor

N = int(sys.argv[1]) if len(sys.argv) > 1 else 5000
BIN = "./build/stobx_llvm"
TMP = "/tmp/final_intent"
os.makedirs(TMP, exist_ok=True)

S_HDR = """
do push64(edit v: List<i64>, x: i64) { v.push(x); }
do push32(edit v: List<i32>, x: i32) { v.push(x); }
do peek64(read v: List<i64>) -> i64 { if (v.len() == 0) { return 0; } return v[0]; }
do peek32(read v: List<i32>) -> i32 { if (v.len() == 0) { return 0; } return v[0]; }
do bump64(edit v: List<i64>, d: i64) { if (v.len() > 0) { v[0] = v[0] + d; } }
do deep_read(read v: List<i64>) -> i64 { return peek64(v) + 1; }
do deep_edit(edit v: List<i64>, d: i64) { bump64(v, d); bump64(v, deep_read(v) - peek64(v)); }
do chain_edit(edit v: List<i64>, d: i64) { deep_edit(v, d); }
do triple_r(read a: List<i64>, read b: List<i64>, read c: List<i64>) -> i64 { return peek64(a) + peek64(b) + peek64(c); }
do mix_err(edit a: List<i64>, read b: List<i64>, read c: List<i64>) -> i64 { bump64(a, 1); return peek64(b) + peek64(c); }
do mix_rre(read a: List<i64>, read b: List<i64>, edit c: List<i64>) -> i64 { bump64(c, 1); return peek64(a) + peek64(b); }
do take64(own v: List<i64>) -> i64 { return peek64(v); }
do take32(own v: List<i32>) -> i32 { return peek32(v); }
"""

R_HDR = """
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn push64(v: &mut Vec<i64>, x: i64) { v.push(x); }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn push32(v: &mut Vec<i32>, x: i32) { v.push(x); }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn peek64(v: &Vec<i64>) -> i64 { if v.len() == 0 { return 0; } v[0] }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn peek32(v: &Vec<i32>) -> i32 { if v.len() == 0 { return 0; } v[0] }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn bump64(v: &mut Vec<i64>, d: i64) { if v.len() > 0 { v[0] = v[0] + d; } }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn deep_read(v: &Vec<i64>) -> i64 { peek64(v) + 1 }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn deep_edit(v: &mut Vec<i64>, d: i64) { bump64(v, d); let t = deep_read(v) - peek64(v); bump64(v, t); }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn chain_edit(v: &mut Vec<i64>, d: i64) { deep_edit(v, d); }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn triple_r(a: &Vec<i64>, b: &Vec<i64>, c: &Vec<i64>) -> i64 { peek64(a) + peek64(b) + peek64(c) }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn mix_err(a: &mut Vec<i64>, b: &Vec<i64>, c: &Vec<i64>) -> i64 { bump64(a, 1); peek64(b) + peek64(c) }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn mix_rre(a: &Vec<i64>, b: &Vec<i64>, c: &mut Vec<i64>) -> i64 { bump64(c, 1); peek64(a) + peek64(b) }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn take64(v: Vec<i64>) -> i64 { peek64(&v) }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn take32(v: Vec<i32>) -> i32 { peek32(&v) }
"""

def gen_valid_deep(rng):
    k = rng.randint(1, 9)
    n_ops = rng.randint(6, 12)
    s_lines, r_lines = [], []
    w = 0
    for _ in range(n_ops):
        v = rng.choice(["a", "b", "c"])
        v2 = rng.choice(["a", "b", "c"])
        d = rng.randint(1, 5)
        op = rng.choice(["chain", "triple", "push", "mix32", "loop_chain", "if_reinit", "mix_disjoint"])
        if op == "chain":
            s_lines.append(f"  chain_edit({v}, {d});")
            r_lines.append(f"  chain_edit(&mut {v}, {d});")
        elif op == "triple":
            s_lines.append(f"  pri(triple_r({v}, {v2}, {v}));")
            r_lines.append(f"  println!(\"{{}}\", triple_r(&{v}, &{v2}, &{v}));")
        elif op == "push":
            s_lines.append(f"  push64({v}, {d});")
            r_lines.append(f"  push64(&mut {v}, {d});")
        elif op == "mix32":
            s_lines.append(f"  push32(l32, 2); pri(peek32(l32));")
            r_lines.append(f"  push32(&mut l32, 2); println!(\"{{}}\", peek32(&l32));")
        elif op == "loop_chain":
            w += 1
            s_lines.append(f"  let mut w{w}: i64 = 0; while (w{w} < 2) {{ chain_edit({v}, 1); pri(peek64({v})); w{w} = w{w} + 1; }}")
            r_lines.append(f"  let mut w{w}: i64 = 0; while w{w} < 2 {{ chain_edit(&mut {v}, 1); println!(\"{{}}\", peek64(&{v})); w{w} += 1; }}")
        elif op == "if_reinit":
            s_lines.append(f"  if (flag) {{ let t{d}: i64 = take64({v}); {v} = List::new(); push64({v}, t{d} + 1); }}")
            r_lines.append(f"  if flag {{ let t{d}: i64 = take64({v}); {v} = Vec::new(); push64(&mut {v}, t{d} + 1); }}")
        else:
            # Disjoint 3-arg call
            x, y, z = rng.sample(["a", "b", "c"], 3)
            if rng.random() < 0.5:
                s_lines.append(f"  pri(mix_err({x}, {y}, {z}));")
                r_lines.append(f"  println!(\"{{}}\", mix_err(&mut {x}, &{y}, &{z}));")
            else:
                s_lines.append(f"  pri(mix_rre({x}, {y}, {z}));")
                r_lines.append(f"  println!(\"{{}}\", mix_rre(&{x}, &{y}, &mut {z}));")
    sc = S_HDR + "\ndo main() -> i32 {\n  let flag: bool = true;\n  let mut a: List<i64> = List::new(); push64(a, " + str(k) + ");\n  let mut b: List<i64> = List::new(); push64(b, 3);\n  let mut c: List<i64> = List::new(); push64(c, 5);\n  let mut l32: List<i32> = List::new(); push32(l32, 1);\n" + "\n".join(s_lines) + "\n  pri(take32(l32));\n  return 0;\n}\n"
    rc = R_HDR + "\n#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]\nfn main() {\n  let flag: bool = true;\n  let mut a: Vec<i64> = Vec::new(); push64(&mut a, " + str(k) + ");\n  let mut b: Vec<i64> = Vec::new(); push64(&mut b, 3);\n  let mut c: Vec<i64> = Vec::new(); push64(&mut c, 5);\n  let mut l32: Vec<i32> = Vec::new(); push32(&mut l32, 1);\n" + "\n".join(r_lines) + "\n  println!(\"{}\", take32(l32));\n}\n"
    return sc, rc

def gen_tricky_bug(rng):
    v = rng.choice(["a", "b", "c"])
    other = "b" if v != "b" else "c"
    pat = rng.choice([
        "mix_err_alias1", "mix_err_alias2", "mix_rre_alias", "early_ret_ok",
        "break_move_bad", "cond_move_bad", "loop_move_bad", "own32_reuse",
        "if_else_move_one", "continue_move_bad", "nested_break_ok",
    ])
    if pat == "mix_err_alias1":
        sb, rb = f"  pri(mix_err({v}, {v}, {other}));", f"  println!(\"{{}}\", mix_err(&mut {v}, &{v}, &{other}));"
    elif pat == "mix_err_alias2":
        sb, rb = f"  pri(mix_err({v}, {other}, {v}));", f"  println!(\"{{}}\", mix_err(&mut {v}, &{other}, &{v}));"
    elif pat == "mix_rre_alias":
        sb, rb = f"  pri(mix_rre({other}, {v}, {v}));", f"  println!(\"{{}}\", mix_rre(&{other}, &{v}, &mut {v}));"
    elif pat == "early_ret_ok":
        sb = f"  if (flag) {{ pri(take64({v})); return 0; }}\n  pri(peek64({v}));"
        rb = f"  if flag {{ println!(\"{{}}\", take64({v})); return; }}\n  println!(\"{{}}\", peek64(&{v}));"
    elif pat == "break_move_bad":
        sb = f"  let mut i: i64 = 0;\n  while (i < 2) {{ if (flag) {{ pri(take64({v})); break; }} i = i + 1; }}\n  pri(peek64({v}));"
        rb = f"  let mut i: i64 = 0;\n  while i < 2 {{ if flag {{ println!(\"{{}}\", take64({v})); break; }} i += 1; }}\n  println!(\"{{}}\", peek64(&{v}));"
    elif pat == "continue_move_bad":
        sb = f"  let mut i: i64 = 0;\n  while (i < 2) {{ i = i + 1; if (flag) {{ pri(take64({v})); continue; }} pri(peek64({v})); }}"
        rb = f"  let mut i: i64 = 0;\n  while i < 2 {{ i += 1; if flag {{ println!(\"{{}}\", take64({v})); continue; }} println!(\"{{}}\", peek64(&{v})); }}"
    elif pat == "cond_move_bad":
        sb = f"  if (flagF) {{ pri(take64({v})); }}\n  chain_edit({v}, 2);"
        rb = f"  if flag_f {{ println!(\"{{}}\", take64({v})); }}\n  chain_edit(&mut {v}, 2);"
    elif pat == "loop_move_bad":
        sb = f"  let mut i: i64 = 0;\n  while (i < 2) {{ if (flag) {{ pri(take64({v})); }} i = i + 1; }}"
        rb = f"  let mut i: i64 = 0;\n  while i < 2 {{ if flag {{ println!(\"{{}}\", take64({v})); }} i += 1; }}"
    elif pat == "own32_reuse":
        sb = "  pri(take32(l32));\n  pri(peek32(l32));"
        rb = "  println!(\"{}\", take32(l32));\n  println!(\"{}\", peek32(&l32));"
    elif pat == "if_else_move_one":
        sb = f"  if (flag) {{ pri(take64({v})); }} else {{ push64({v}, 9); }}\n  pri(peek64({v}));"
        rb = f"  if flag {{ println!(\"{{}}\", take64({v})); }} else {{ push64(&mut {v}, 9); }}\n  println!(\"{{}}\", peek64(&{v}));"
    else:
        sb = f"  let mut i: i64 = 0;\n  while (i < 2) {{ if (flag) {{ pri(take64({v})); break; }} i = i + 1; }}"
        rb = f"  let mut i: i64 = 0;\n  while i < 2 {{ if flag {{ println!(\"{{}}\", take64({v})); break; }} i += 1; }}"
    sc = S_HDR + "\ndo main() -> i32 {\n  let flag: bool = true;\n  let flagF: bool = false;\n  let mut a: List<i64> = List::new(); push64(a, 1);\n  let mut b: List<i64> = List::new(); push64(b, 2);\n  let mut c: List<i64> = List::new(); push64(c, 3);\n  let mut l32: List<i32> = List::new(); push32(l32, 4);\n" + sb + "\n  return 0;\n}\n"
    rc = R_HDR + "\n#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]\nfn main() {\n  let flag: bool = true;\n  let flag_f: bool = false;\n  let mut a: Vec<i64> = Vec::new(); push64(&mut a, 1);\n  let mut b: Vec<i64> = Vec::new(); push64(&mut b, 2);\n  let mut c: Vec<i64> = Vec::new(); push64(&mut c, 3);\n  let mut l32: Vec<i32> = Vec::new(); push32(&mut l32, 4);\n" + rb + "\n}\n"
    return sc, rc

def gen_sneaky_i010(rng):
    atk = rng.choice([
        "do main() -> i32 { let mut a: List<i64> = List::new(); a.push(1); let r = &a[0]; return 0; }",
        "do main() -> i32 { let mut a: List<i64> = List::new(); a.push(1); let r = &mut a[0]; return 0; }",
        "do bad(a: i64, b: &i64) -> i64 { return a; }\ndo main() -> i32 { return 0; }",
        "do bad(a: i64, b: &mut List<i64>) {}\ndo main() -> i32 { return 0; }",
        "do bad() -> &mut i64 { let mut x: i64 = 1; return x; }\ndo main() -> i32 { return 0; }",
        "do main() -> i32 { while (false) { let x: i64 = 1; let r = &x; } return 0; }",
        "do main() -> i32 { let x: i64 = 1; if (*x == 1) { pri(1); } return 0; }",
        "do main() -> i32 { let a: List<i64> = List::new(); return &a; }",
    ])
    return atk + "\n"

def worker(idx):
    rng = random.Random(999000 + idx)
    sp = f"{TMP}/f{idx}.stobx"
    rp = f"{TMP}/f{idx}.rs"
    rb = f"{TMP}/f{idx}_rs"

    m = idx % 10
    if m == 0:
        code = gen_sneaky_i010(rng)
        open(sp, "w").write(code)
        r = subprocess.run([BIN, "--strict-intent", "--no-fix", sp], capture_output=True, text=True)
        if r.returncode != 0 and "I010" in (r.stdout + r.stderr):
            return ("I010_BLOCKED", None, None)
        return ("I010_LEAK", code, (r.stdout + r.stderr)[:200])

    if m in (1, 2, 3, 4):
        scode, rcode = gen_valid_deep(rng)
    else:
        scode, rcode = gen_tricky_bug(rng)

    open(sp, "w").write(scode)
    open(rp, "w").write(rcode)

    rc = subprocess.run(["rustc", "--edition", "2021", rp, "-o", rb], capture_output=True, text=True)
    r_ok = (rc.returncode == 0)
    sc = subprocess.run([BIN, "--strict-intent", "--no-fix", "--run", sp], capture_output=True, text=True)
    s_ok = (sc.returncode == 0)

    if not r_ok and not s_ok:
        return ("AGREE_REJECT", None, None)
    if r_ok and not s_ok:
        return ("FR", scode, (sc.stdout + sc.stderr).strip()[:240])
    if not r_ok and s_ok:
        return ("FA", scode, rc.stderr.strip()[:240])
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

print("\n===== FINAL 5000 SUMMARY =====")
for k in sorted(counts.keys()):
    print(f"  {k:14s}: {counts[k]}")
tot_diff = counts.get("AGREE_OK",0) + counts.get("AGREE_REJECT",0) + counts.get("FA",0) + counts.get("FR",0) + counts.get("OM",0)
agreed = counts.get("AGREE_OK",0) + counts.get("AGREE_REJECT",0)
if tot_diff:
    print(f"\n  AGREEMENT vs rustc 1.100.1: {agreed}/{tot_diff} ({100.0*agreed/tot_diff:.2f}%)")
for cat, (idx, code, info) in samples.items():
    print(f"\n--- FIRST {cat} (#{idx}) ---\n{info}\n{code[:650]}")
