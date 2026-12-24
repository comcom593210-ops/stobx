import random, subprocess, sys, time, os
from concurrent.futures import ThreadPoolExecutor

N = int(sys.argv[1]) if len(sys.argv) > 1 else 5000
BIN = "./build/stobx_llvm"
TMP = "/tmp/billion_intent"
os.makedirs(TMP, exist_ok=True)

S_HDR = """
do push64(edit v: List<i64>, x: i64) { v.push(x); }
do push32(edit v: List<i32>, x: i32) { v.push(x); }
do peek64(read v: List<i64>) -> i64 { if (v.len() == 0) { return 0; } return v[0]; }
do bump64(edit v: List<i64>, d: i64) { if (v.len() > 0) { v[0] = v[0] + d; } }
do take64(own v: List<i64>) -> i64 { return peek64(v); }
do er_call(edit a: List<i64>, read b: List<i64>) -> i64 { bump64(a, 1); return peek64(b); }
do ee_call(edit a: List<i64>, edit b: List<i64>) { bump64(a, 1); bump64(b, 2); }
do rr_call(read a: List<i64>, read b: List<i64>) -> i64 { return peek64(a) + peek64(b); }
do rre_call(read a: List<i64>, read b: List<i64>, edit c: List<i64>) -> i64 { bump64(c, 1); return peek64(a) + peek64(b); }
"""

R_HDR = """
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn push64(v: &mut Vec<i64>, x: i64) { v.push(x); }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn push32(v: &mut Vec<i32>, x: i32) { v.push(x); }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn peek64(v: &Vec<i64>) -> i64 { if v.len() == 0 { return 0; } v[0] }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn bump64(v: &mut Vec<i64>, d: i64) { if v.len() > 0 { v[0] = v[0] + d; } }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn take64(v: Vec<i64>) -> i64 { peek64(&v) }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn er_call(a: &mut Vec<i64>, b: &Vec<i64>) -> i64 { bump64(a, 1); peek64(b) }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn ee_call(a: &mut Vec<i64>, b: &mut Vec<i64>) { bump64(a, 1); bump64(b, 2); }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn rr_call(a: &Vec<i64>, b: &Vec<i64>) -> i64 { peek64(a) + peek64(b) }
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn rre_call(a: &Vec<i64>, b: &Vec<i64>, c: &mut Vec<i64>) -> i64 { bump64(c, 1); peek64(a) + peek64(b) }
"""

def gen_cfg_torture(rng):
    v = rng.choice(["a", "b", "c", "d"])
    u = rng.choice(["a", "b", "c", "d"])
    w = rng.choice(["a", "b", "c", "d"])
    k = rng.randint(1, 7)
    pat = rng.choice([
        "cont_break_friend",
        "cont_reinit_ok",
        "cont_else_move",
        "break_move_after",
        "break_move_clean",
        "ret_move_clean",
        "partial_write_in_loop",
        "nested_while_take",
        "nested_while_reinit",
        "if_else_both_move_then_use",
        "if_else_both_move_reinit",
        "alias_3_rre",
        "alias_ee_er",
        "take_then_idx_write",
        "double_loop_edit_read",
        "cont_after_take_reinit_nested",
    ])
    if pat == "cont_break_friend":
        s = f"let mut i: i64 = 0;\n  while (i < 2) {{ i = i + 1; if (flag) {{ pri(take64({v})); continue; }} pri(peek64({v})); break; }}"
        r = f"let mut i: i64 = 0;\n  while i < 2 {{ i += 1; if flag {{ println!(\"{{}}\", take64({v})); continue; }} println!(\"{{}}\", peek64(&{v})); break; }}"
    elif pat == "cont_reinit_ok":
        s = f"let mut i: i64 = 0;\n  while (i < 2) {{ i = i + 1; if (flag) {{ pri(take64({v})); {v} = List::new(); push64({v}, {k}); continue; }} pri(peek64({v})); }}"
        r = f"let mut i: i64 = 0;\n  while i < 2 {{ i += 1; if flag {{ println!(\"{{}}\", take64({v})); {v} = Vec::new(); push64(&mut {v}, {k}); continue; }} println!(\"{{}}\", peek64(&{v})); }}"
    elif pat == "cont_else_move":
        s = f"let mut i: i64 = 0;\n  while (i < 2) {{ i = i + 1; if (flagF) {{ continue; }} else {{ pri(take64({v})); }} }}"
        r = f"let mut i: i64 = 0;\n  while i < 2 {{ i += 1; if flag_f {{ continue; }} else {{ println!(\"{{}}\", take64({v})); }} }}"
    elif pat == "break_move_after":
        s = f"let mut i: i64 = 0;\n  while (i < 2) {{ i = i + 1; if (flag) {{ pri(take64({v})); break; }} }}\n  pri(peek64({v}));"
        r = f"let mut i: i64 = 0;\n  while i < 2 {{ i += 1; if flag {{ println!(\"{{}}\", take64({v})); break; }} }}\n  println!(\"{{}}\", peek64(&{v}));"
    elif pat == "break_move_clean":
        s = f"let mut i: i64 = 0;\n  while (i < 2) {{ i = i + 1; if (flag) {{ pri(take64({v})); break; }} pri(peek64({v})); }}"
        r = f"let mut i: i64 = 0;\n  while i < 2 {{ i += 1; if flag {{ println!(\"{{}}\", take64({v})); break; }} println!(\"{{}}\", peek64(&{v})); }}"
    elif pat == "ret_move_clean":
        s = f"let mut i: i64 = 0;\n  while (i < 2) {{ i = i + 1; if (flag) {{ pri(take64({v})); return 0; }} pri(peek64({v})); }}\n  pri(peek64({v}));"
        r = f"let mut i: i64 = 0;\n  while i < 2 {{ i += 1; if flag {{ println!(\"{{}}\", take64({v})); return; }} println!(\"{{}}\", peek64(&{v})); }}\n  println!(\"{{}}\", peek64(&{v}));"
    elif pat == "partial_write_in_loop":
        s = f"let mut i: i64 = 0;\n  while (i < 2) {{ i = i + 1; {v}[0] = {k}; pri(take64({v})); }}"
        r = f"let mut i: i64 = 0;\n  while i < 2 {{ i += 1; {v}[0] = {k}; println!(\"{{}}\", take64({v})); }}"
    elif pat == "nested_while_take":
        s = f"let mut i: i64 = 0;\n  while (i < 2) {{ let mut j: i64 = 0; while (j < 2) {{ if (flag) {{ pri(take64({v})); }} j = j + 1; }} i = i + 1; }}"
        r = f"let mut i: i64 = 0;\n  while i < 2 {{ let mut j: i64 = 0; while j < 2 {{ if flag {{ println!(\"{{}}\", take64({v})); }} j += 1; }} i += 1; }}"
    elif pat == "nested_while_reinit":
        s = f"let mut i: i64 = 0;\n  while (i < 2) {{ let mut j: i64 = 0; while (j < 2) {{ pri(take64({v})); {v} = List::new(); push64({v}, {k}); j = j + 1; }} i = i + 1; }}"
        r = f"let mut i: i64 = 0;\n  while i < 2 {{ let mut j: i64 = 0; while j < 2 {{ println!(\"{{}}\", take64({v})); {v} = Vec::new(); push64(&mut {v}, {k}); j += 1; }} i += 1; }}"
    elif pat == "if_else_both_move_then_use":
        s = f"if (flag) {{ pri(take64({v})); }} else {{ pri(take64({v})); }}\n  pri(peek64({v}));"
        r = f"if flag {{ println!(\"{{}}\", take64({v})); }} else {{ println!(\"{{}}\", take64({v})); }}\n  println!(\"{{}}\", peek64(&{v}));"
    elif pat == "if_else_both_move_reinit":
        s = f"if (flag) {{ pri(take64({v})); {v} = List::new(); push64({v}, {k}); }} else {{ pri(take64({v})); {v} = List::new(); push64({v}, {k} + 1); }}\n  pri(peek64({v}));"
        r = f"if flag {{ println!(\"{{}}\", take64({v})); {v} = Vec::new(); push64(&mut {v}, {k}); }} else {{ println!(\"{{}}\", take64({v})); {v} = Vec::new(); push64(&mut {v}, {k} + 1); }}\n  println!(\"{{}}\", peek64(&{v}));"
    elif pat == "alias_3_rre":
        s = f"pri(rre_call({v}, {u}, {w}));"
        r = f"println!(\"{{}}\", rre_call(&{v}, &{u}, &mut {w}));"
    elif pat == "alias_ee_er":
        s = f"ee_call({v}, {u}); pri(er_call({u}, {w}));"
        r = f"ee_call(&mut {v}, &mut {u}); println!(\"{{}}\", er_call(&mut {u}, &{w}));"
    elif pat == "take_then_idx_write":
        s = f"pri(take64({v}));\n  {v}[0] = {k};"
        r = f"println!(\"{{}}\", take64({v}));\n  {v}[0] = {k};"
    elif pat == "double_loop_edit_read":
        s = f"let mut i: i64 = 0;\n  while (i < 2) {{ bump64({v}, {k}); pri(rr_call({v}, {u})); i = i + 1; }}"
        r = f"let mut i: i64 = 0;\n  while i < 2 {{ bump64(&mut {v}, {k}); println!(\"{{}}\", rr_call(&{v}, &{u})); i += 1; }}"
    else:
        s = f"let mut i: i64 = 0;\n  while (i < 2) {{ i = i + 1; if (flag) {{ let t: i64 = take64({v}); {v} = List::new(); push64({v}, t + {k}); if (flagF) {{ continue; }} }} pri(peek64({v})); }}"
        r = f"let mut i: i64 = 0;\n  while i < 2 {{ i += 1; if flag {{ let t: i64 = take64({v}); {v} = Vec::new(); push64(&mut {v}, t + {k}); if flag_f {{ continue; }} }} println!(\"{{}}\", peek64(&{v})); }}"

    sc = S_HDR + """
do main() -> i32 {
  let flag: bool = true;
  let flagF: bool = false;
  let mut a: List<i64> = List::new(); push64(a, 1);
  let mut b: List<i64> = List::new(); push64(b, 2);
  let mut c: List<i64> = List::new(); push64(c, 3);
  let mut d: List<i64> = List::new(); push64(d, 4);
  """ + s + "\n  return 0;\n}\n"
    rc = R_HDR + """
#[allow(unused_mut, unused_variables, dead_code, unused_assignments)]
fn main() {
  let flag: bool = true;
  let flag_f: bool = false;
  let mut a: Vec<i64> = Vec::new(); push64(&mut a, 1);
  let mut b: Vec<i64> = Vec::new(); push64(&mut b, 2);
  let mut c: Vec<i64> = Vec::new(); push64(&mut c, 3);
  let mut d: Vec<i64> = Vec::new(); push64(&mut d, 4);
  """ + r + "\n}\n"
    return pat, sc, rc

def gen_i010(rng):
    atk = rng.choice([
        "do bad(a: i64, b: i64, c: &i64) -> i64 { return a; }\ndo main() -> i32 { return 0; }",
        "do bad() -> &List<i64> { let v: List<i64> = List::new(); return v; }\ndo main() -> i32 { return 0; }",
        "do main() -> i32 { let mut v: List<i64> = List::new(); v.push(1); if (true) { while (true) { let r = &mut v[0]; break; } } return 0; }",
        "do main() -> i32 { let x: i64 = 5; let y: i64 = *x; return 0; }",
        "do bad(a: i64, b: &mut List<i64>) {}\ndo main() -> i32 { return 0; }",
    ])
    return atk + "\n"

def worker(idx):
    rng = random.Random(314159 + idx)
    sp = f"{TMP}/b{idx}.stobx"
    rp = f"{TMP}/b{idx}.rs"
    rb = f"{TMP}/b{idx}_rs"

    if idx % 10 == 0:
        code = gen_i010(rng)
        open(sp, "w").write(code)
        r = subprocess.run([BIN, "--strict-intent", "--no-fix", sp], capture_output=True, text=True)
        if r.returncode != 0 and "I010" in (r.stdout + r.stderr):
            return ("I010_BLOCKED", "i010", None, None)
        return ("I010_LEAK", "i010", code, (r.stdout + r.stderr)[:200])

    pat, scode, rcode = gen_cfg_torture(rng)
    open(sp, "w").write(scode)
    open(rp, "w").write(rcode)

    rc = subprocess.run(["rustc", "--edition", "2021", rp, "-o", rb], capture_output=True, text=True)
    r_ok = (rc.returncode == 0)
    sc = subprocess.run([BIN, "--strict-intent", "--no-fix", "--run", sp], capture_output=True, text=True)
    s_ok = (sc.returncode == 0)

    if not r_ok and not s_ok:
        return ("AGREE_REJECT", pat, None, None)
    if r_ok and not s_ok:
        return ("FR", pat, scode, (sc.stdout + sc.stderr).strip()[:240])
    if not r_ok and s_ok:
        return ("FA", pat, scode, rc.stderr.strip()[:240])
    rr = subprocess.run([rb], capture_output=True, text=True)
    try: os.remove(rb)
    except OSError: pass
    if rr.stdout == sc.stdout:
        return ("AGREE_OK", pat, None, None)
    return ("OM", pat, scode, f"rs={rr.stdout!r} st={sc.stdout!r}")

t0 = time.time()
counts = {}
samples = {}
with ThreadPoolExecutor(max_workers=2) as ex:
    for done, (cat, pat, code, info) in enumerate(ex.map(worker, range(N)), 1):
        counts[cat] = counts.get(cat, 0) + 1
        if cat in ("FA", "FR", "OM", "I010_LEAK"):
            key = f"{cat}:{pat}"
            if key not in samples:
                samples[key] = (done, code, info)
        if done % 500 == 0 or done == N:
            print(f"... {done}/{N}  OK={counts.get('AGREE_OK',0)} REJ={counts.get('AGREE_REJECT',0)} I010={counts.get('I010_BLOCKED',0)} FA={counts.get('FA',0)} FR={counts.get('FR',0)} OM={counts.get('OM',0)} LEAK={counts.get('I010_LEAK',0)}  ({time.time()-t0:.1f}s)")

print("\n===== BILLION GRAND FINALE SUMMARY =====")
for k in sorted(counts.keys()):
    print(f"  {k:14s}: {counts[k]}")
tot_diff = counts.get("AGREE_OK",0) + counts.get("AGREE_REJECT",0) + counts.get("FA",0) + counts.get("FR",0) + counts.get("OM",0)
agreed = counts.get("AGREE_OK",0) + counts.get("AGREE_REJECT",0)
if tot_diff:
    print(f"\n  AGREEMENT vs rustc 1.100.1: {agreed}/{tot_diff} ({100.0*agreed/tot_diff:.2f}%)")
if samples:
    print(f"\nUNIQUE ISSUE PATTERNS ({len(samples)}):")
    for key, (idx, code, info) in list(samples.items())[:5]:
        print(f"--- {key} (#{idx}) ---\n{info}\n{code[-320:]}")
else:
    print("\nVERDICT: ABSOLUTE PERFECTION — 100.00%!")
