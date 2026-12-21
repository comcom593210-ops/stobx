import os, re, sys, random, subprocess, collections
from concurrent.futures import ThreadPoolExecutor

DRY = len(sys.argv) > 1 and sys.argv[1] == "--dry"
N = int(sys.argv[1]) if len(sys.argv) > 1 and not DRY else 5000
SEED = int(sys.argv[2]) if len(sys.argv) > 2 else 31337
STOBX = ["./build/stobx_llvm", "--strict-intent", "--no-fix", "--run"]
D = "/dev/shm/fzh" if os.path.isdir("/dev/shm") else "/tmp/fzh"
os.makedirs(D, exist_ok=True)
BORROW = {"E0382","E0499","E0502","E0503","E0505","E0506","E0507","E0597","E0716","E0515","E0381",
          "E0384","E0594","E0596","E0373","E0713","E0521","E0621"}
BAD_RT = re.compile(r"double free|segmentation fault|core dumped|corrupted|AddressSanitizer|Aborted", re.I)

S_HEAD = """struct Holder<'a> { s: &'a i64; }
struct Pair { a: List<i64>; b: i64; }
own do take(a: List<i64>) -> u64 { return a.len(); }
own do consumePair(p: Pair) -> i64 { return p.b; }
read do pickBoth<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { return a; }
"""
R_HEAD = """#![allow(warnings)]
struct Holder<'a> { s: &'a i64 }
struct Pair { a: Vec<i64>, b: i64 }
fn take(a: Vec<i64>) -> u64 { a.len() as u64 }
fn consumePair(p: Pair) -> i64 { p.b }
fn pickBoth<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { a }
"""
HELPERS = {
    "getB": ("read do getB<'a>(p: &'a Pair) -> &'a i64 { return &p.b; }",
             "fn getB<'a>(p: &'a Pair) -> &'a i64 { &p.b }"),
    "addTo": ("do addTo(a: &mut i64, b: &i64) -> i64 { *a = *a + *b; return *a; }",
              "fn addTo(a: &mut i64, b: &i64) -> i64 { *a = *a + *b; *a }"),
    "bump": ("do bump(a: &mut i64) -> i64 { *a = *a + 1; return *a; }",
             "fn bump(a: &mut i64) -> i64 { *a = *a + 1; *a }"),
}
INIT = ["let flag: bool = true;", "let flagF: bool = false;", "let mut x: i64 = 1;",
        "let mut y: i64 = 2;", "let mut z: i64 = 3;", "let mut v: List<i64> = List::new();", "v.push(1);"]
FINAL = ["pri(x);", "pri(y);", "pri(z);", "pri(v.len());"]


def to_rust(l):
    l = re.sub(r"\bpri\((.*)\);", r'println!("{}", \1);', l)
    l = l.replace("List::new()", "Vec::new()").replace("List<i64>", "Vec<i64>")
    l = re.sub(r"\breturn 0;", "return;", l)
    return re.sub(r"\b(if|while) \((.*)\) \{", r"\1 \2 {", l)


def render(body, helpers):
    hs = "".join(HELPERS[h][0] + "\n" for h in helpers)
    hr = "".join(HELPERS[h][1] + "\n" for h in helpers)
    s = S_HEAD + hs + "do main() -> i32 {\n" + "".join(f"  {l}\n" for l in body) + "  return 0;\n}\n"
    r = R_HEAD + hr + "fn main() {\n" + "".join(f"  {to_rust(l)}\n" for l in body) + "}\n"
    return s, r


def V(rnd): return rnd.randint(2, 9)


# ---------------- ops: (lines, helper, has_bug_variant) ----------------
def op_nll_branch(rnd, j, bug):
    L = [f"let r{j} = &x;", "if (flag) {", f"pri(*r{j});", "} else {", f"x = {V(rnd)};", "}"]
    if bug: L.append(f"pri(*r{j});")
    return L

def op_loop_carried(rnd, j, bug):
    a = V(rnd)
    body = [f"pri(*c{j});", f"x = {a};", f"c{j} = &y;"]
    if bug: body = [f"x = {a};", f"pri(*c{j});", f"c{j} = &y;"]
    return [f"let mut c{j} = &x;", f"let mut i{j}: i64 = 0;", f"while (i{j} < 2) {{"] + body + \
           [f"i{j} = i{j} + 1;", "}", f"pri(*c{j});"]

def op_holder_escape(rnd, j, bug):
    inner = [f"let inn{j}: i64 = {V(rnd)};", f"h{j} = Holder {{ s: &inn{j} }};"] if bug else \
            [f"h{j} = Holder {{ s: &y }};"]
    return [f"let mut h{j}: Holder = Holder {{ s: &x }};", "if (flag) {"] + inner + ["}", f"pri(*h{j}.s);"]

def op_reborrow_chain(rnd, j, bug):
    L = [f"let r{j} = &mut x;", f"let q{j} = &mut *r{j};", f"*q{j} = {V(rnd)};", f"*r{j} = {V(rnd)};"]
    if bug: L.append(f"*q{j} = {V(rnd)};")
    return L + [f"pri(*r{j});"]

def op_shared_from_mut(rnd, j, bug):
    a = V(rnd)
    if not bug:
        return [f"let m{j} = &mut x;", f"let s{j} = &*m{j};", f"pri(*s{j});", f"*m{j} = {a};", f"pri(*m{j});"]
    return [f"let m{j} = &mut x;", f"let s{j} = &*m{j};", f"*m{j} = {a};", f"pri(*s{j});"]

def op_two_phase(rnd, j, bug):
    if bug:
        return [f"let e{j} = &v[0];", f"v.push({V(rnd)});", f"pri(*e{j});"]
    if rnd.random() < 0.5:
        return ["v.push(v[0]);", "pri(v.len());"]
    return [f"let e{j} = &v[0];", f"v.push(*e{j});", "pri(v.len());"]

def op_field_disjoint(rnd, j, bug):
    L = [f"let mut pp{j}: Pair = Pair {{ a: List::new(), b: {V(rnd)} }};", f"pp{j}.a.push(1);"]
    if not bug:
        return L + [f"let ra{j} = &pp{j}.a;", f"let rb{j} = &mut pp{j}.b;", f"*rb{j} = {V(rnd)};",
                    f"pri((*ra{j}).len());", f"pri(*rb{j});"]
    return L + [f"let rp{j} = &pp{j};", f"let rb{j} = &mut pp{j}.b;", f"*rb{j} = {V(rnd)};", f"pri((*rp{j}).b);"]

def op_partial_reinit(rnd, j, bug):
    L = [f"let mut pp{j}: Pair = Pair {{ a: v, b: {V(rnd)} }};", f"let mv{j} = pp{j}.a;", f"pri(mv{j}.len());"]
    if not bug: L.append(f"pp{j}.a = List::new();")
    return L + [f"pri(consumePair(pp{j}));", "v = List::new();", "v.push(1);"]

def op_getb(rnd, j, bug):
    L = [f"let mut pp{j}: Pair = Pair {{ a: List::new(), b: {V(rnd)} }};", f"let rb{j} = getB(&pp{j});"]
    if not bug: return L + [f"pri(*rb{j});", f"pp{j}.b = {V(rnd)};", f"pri(pp{j}.b);"]
    return L + [f"pp{j}.b = {V(rnd)};", f"pri(*rb{j});"]

def op_addto(rnd, j, bug):
    t = rnd.choice("xyz"); u = rnd.choice([c for c in "xyz" if c != t])
    if bug: return [f"pri(addTo(&mut {t}, &{t}));"]
    return [f"pri(addTo(&mut {t}, &{u}));"]

def op_loop_move_reinit(rnd, j, bug):
    a = V(rnd)
    L = [f"let mut i{j}: i64 = 0;", f"while (i{j} < 3) {{", "pri(take(v));"]
    if not bug: L += ["v = List::new();", f"v.push({a});"]
    else: L += ["if (flagF) {", "v = List::new();", f"v.push({a});", "}"]
    return L + [f"i{j} = i{j} + 1;", "}", "v = List::new();", "v.push(1);"]

def op_break_move(rnd, j, bug):
    L = [f"let mut i{j}: i64 = 0;", f"while (i{j} < 3) {{", f"i{j} = i{j} + 1;", "if (flagF) {", "pri(take(v));"]
    if not bug: L.append("break;")
    return L + ["}", "pri(v.len());", "}", "v = List::new();", "v.push(1);"]

def op_shadow_alias(rnd, j, bug):
    a = V(rnd)
    if not bug:
        return [f"let r{j} = &x;", f"pri(*r{j});", f"let r{j} = &mut x;", f"*r{j} = {a};", f"pri(*r{j});"]
    return [f"let r{j} = &x;", f"let q{j} = r{j};", f"let r{j} = &mut x;", f"*r{j} = {a};", f"pri(*q{j});"]

def op_pick_chain(rnd, j, bug):
    t = rnd.choice("xyz"); a = V(rnd)
    L = [f"let a{j} = pickBoth(&x, &y);", f"let b{j} = pickBoth(a{j}, &z);"]
    if not bug: return L + [f"pri(*b{j});", f"{t} = {a};", f"pri({t});"]
    return L + [f"{t} = {a};", f"pri(*b{j});"]

def op_cond_move_pair(rnd, j, bug):
    L = [f"let pp{j}: Pair = Pair {{ a: v, b: {V(rnd)} }};", "if (flag) {", f"pri(consumePair(pp{j}));",
         "} else {", f"pri(pp{j}.b);", "}"]
    if bug: L.append(f"pri(pp{j}.b);")
    return L + ["v = List::new();", "v.push(1);"]

def op_mutref_reborrow_call(rnd, j, bug):
    if not bug:
        return [f"let m{j} = &mut x;", f"pri(bump(m{j}));", f"pri(bump(m{j}));", f"pri(*m{j});"]
    return [f"let m{j} = &mut x;", f"let n{j} = m{j};", f"pri(bump(m{j}));", f"pri(*n{j});"]

def op_scoped_ok(rnd, j, bug):
    return [f"let mut t{j}: i64 = 0;", "if (flag) {", f"let inn{j}: i64 = {V(rnd)};",
            f"let h{j}: Holder = Holder {{ s: &inn{j} }};", f"t{j} = *h{j}.s;", "}", f"pri(t{j});"]

def op_early_return(rnd, j, bug):
    L = ["if (flagF) {", "pri(take(v));"]
    if not bug: L.append("return 0;")
    return L + ["}", "pri(v.len());"]


OPS = {
    "nll_branch": (op_nll_branch, None, True),
    "loop_carried": (op_loop_carried, None, True),
    "holder_escape": (op_holder_escape, None, True),
    "reborrow_chain": (op_reborrow_chain, None, True),
    "shared_from_mut": (op_shared_from_mut, None, True),
    "two_phase": (op_two_phase, None, True),
    "field_disjoint": (op_field_disjoint, None, True),
    "partial_reinit": (op_partial_reinit, None, True),
    "getb": (op_getb, "getB", True),
    "addto": (op_addto, "addTo", True),
    "loop_move_reinit": (op_loop_move_reinit, None, True),
    "break_move": (op_break_move, None, True),
    "shadow_alias": (op_shadow_alias, None, True),
    "pick_chain": (op_pick_chain, None, True),
    "cond_move_pair": (op_cond_move_pair, None, True),
    "mutref_reborrow_call": (op_mutref_reborrow_call, "bump", True),
    "scoped_ok": (op_scoped_ok, None, False),
    "early_return": (op_early_return, None, True),
}
ACTIVE = dict(OPS)


def simple(l): return l.endswith(";") and "{" not in l and "}" not in l

def mutate(rnd, L):
    a, b = len(INIT), len(L) - len(FINAL)
    cand = [i for i in range(a, b - 1) if simple(L[i]) and simple(L[i + 1])
            and not (L[i].startswith("let ") and L[i + 1].startswith("let "))]
    if not cand: return None
    i = rnd.choice(cand); M = list(L); M[i], M[i + 1] = M[i + 1], M[i]
    return M

def build(rnd):
    names = list(ACTIVE)
    chosen = [rnd.choice(names) for _ in range(rnd.randint(2, 4))]
    bug_ix, label = None, "CLEAN"
    if rnd.random() < 0.5:
        cand = [ix for ix, n in enumerate(chosen) if ACTIVE[n][2]]
        if cand: bug_ix = rnd.choice(cand); label = "BUG"
    L = list(INIT)
    for ix, n in enumerate(chosen):
        L += ACTIVE[n][0](rnd, ix + 1, ix == bug_ix)
    L += FINAL
    if rnd.random() < 0.25:
        M = mutate(rnd, L)
        if M: L = M; label += "+MUT"
    return L, label, chosen


def nums(s): return [l.strip() for l in s.splitlines() if re.fullmatch(r"\s*-?\d+\s*", l)]

def rustc_check(rp, rm):
    return subprocess.run(["rustc", "--edition", "2021", "--emit=metadata", "-o", rm, rp],
                          capture_output=True, text=True, timeout=60)

def first(s):
    ls = s.strip().splitlines()
    return ls[0][:110] if ls else "?"


def probe_all():
    active, dropped = {}, []
    for name, spec in OPS.items():
        fn, helper, _ = spec
        reason = None
        for sd in (1, 2, 3):
            body = INIT + fn(random.Random(sd), 1, False) + FINAL
            s_src, r_src = render(body, [helper] if helper else [])
            sp, rp, rm = f"{D}/probe_{name}.stobx", f"{D}/probe_{name}.rs", f"{D}/probe_{name}.rmeta"
            open(sp, "w").write(s_src); open(rp, "w").write(r_src)
            try:
                rc = rustc_check(rp, rm)
                if rc.returncode != 0:
                    if not (set(re.findall(r"error\[(E\d+)\]", rc.stderr)) & BORROW):
                        reason = "generator bug (rustc): " + first(rc.stderr); break
                    continue
                sr = subprocess.run(STOBX + [sp], capture_output=True, text=True, timeout=20)
                out = sr.stdout + sr.stderr
                if sr.returncode != 0 and not re.search(r"error\[[OI]\d{3}\]", out):
                    reason = "stobx unsupported: " + first(out); break
            except subprocess.TimeoutExpired:
                reason = "timeout"; break
        if reason: dropped.append((name, reason))
        else: active[name] = spec
    return active, dropped


def run_one(i):
    rnd = random.Random(SEED * 1000003 + i)
    body, label, ops = build(rnd)
    helpers = sorted({ACTIVE[o][1] for o in ops if ACTIVE[o][1]})
    ssrc, rsrc = render(body, helpers)
    sp, rp, rm, bn = f"{D}/p{i}.stobx", f"{D}/p{i}.rs", f"{D}/p{i}.rmeta", f"{D}/p{i}.bin"
    open(sp, "w").write(ssrc); open(rp, "w").write(rsrc)
    meta = (label, ops)
    try:
        rc = rustc_check(rp, rm)
        rust_ok = rc.returncode == 0
        rcodes = re.findall(r"error\[(E\d+)\]", rc.stderr)
        if not rust_ok and (not rcodes or not (set(rcodes) & BORROW)):
            return ("GEN_BUG", None, rc.stderr[:200], ssrc, meta)
        sr = subprocess.run(STOBX + [sp], capture_output=True, text=True, timeout=20)
        out = sr.stdout + sr.stderr
        scodes = re.findall(r"\[([OIAC]\d{3})\]", out)
        if sr.returncode < 0 or sr.returncode >= 128 or BAD_RT.search(out):
            return ("CRASH", None, out[:200], ssrc, meta)
        if sr.returncode == 0:
            if not rust_ok:
                return ("FALSE_ACCEPT", None, f"RUSTC: {first(rc.stderr)}\nSTOBX: {out[:160]}", ssrc, meta)
            subprocess.run(["rustc", "--edition", "2021", "-o", bn, rp], capture_output=True, text=True, timeout=60)
            rr = subprocess.run([bn], capture_output=True, text=True, timeout=10)
            if nums(rr.stdout) == nums(sr.stdout): return ("AGREE_OK", None, "", ssrc, meta)
            return ("OUT_MISMATCH", None, f"rust ={nums(rr.stdout)}\nstobx={nums(sr.stdout)}", ssrc, meta)
        if scodes:
            if rust_ok: return ("FALSE_REJECT", None, out[:200], ssrc, meta)
            return ("AGREE_REJECT", (rcodes[0], scodes[0]), "", ssrc, meta)
        return ("OTHER_OK" if rust_ok else "OTHER_BAD", None, out[:200], ssrc, meta)
    except subprocess.TimeoutExpired:
        return ("TIMEOUT", None, "", ssrc, meta)
    finally:
        for p in (sp, rp, rm, bn):
            try: os.remove(p)
            except OSError: pass


def main():
    global ACTIVE
    if DRY:
        cnt = collections.Counter()
        for i in range(500):
            rnd = random.Random(SEED * 1000003 + i)
            body, label, ops = build(rnd)
            helpers = sorted({ACTIVE[o][1] for o in ops if ACTIVE[o][1]})
            s, r = render(body, helpers)
            cnt[label] += 1
            if i < 2: print(f"--- #{i} {label} {ops}\n{s}\n{r}")
        print(dict(cnt)); return
    print("Probing ops (valid variants) on both sides...", flush=True)
    ACTIVE, dropped = probe_all()
    print(f"ACTIVE ops ({len(ACTIVE)}): {', '.join(ACTIVE)}")
    for n, why in dropped: print(f"DISABLED {n}: {why}")
    if not ACTIVE: sys.exit("no active ops")
    cats, pairs, shown, bylabel = collections.Counter(), collections.Counter(), collections.Counter(), collections.Counter()
    LIM = {"FALSE_ACCEPT": 5, "CRASH": 5, "OUT_MISMATCH": 5, "FALSE_REJECT": 5, "OTHER_OK": 3, "OTHER_BAD": 2, "GEN_BUG": 2}
    print(f"\nRunning {N} programs, seed={SEED}", flush=True)
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as ex:
        for idx, (c, pr, msg, src, (label, ops)) in enumerate(ex.map(run_one, range(N)), 1):
            cats[c] += 1; bylabel[(label, c)] += 1
            if pr: pairs[pr] += 1
            if c in LIM and shown[c] < LIM[c]:
                shown[c] += 1
                print(f"\n### {c} (#{idx}) {label} ops={ops}\n{msg}\n{src}", flush=True)
            if idx % 500 == 0:
                print(f"... {idx}/{N} OK={cats['AGREE_OK']} REJ={cats['AGREE_REJECT']} FA={cats['FALSE_ACCEPT']} "
                      f"FR={cats['FALSE_REJECT']} CR={cats['CRASH']} OM={cats['OUT_MISMATCH']}", flush=True)
    print("\n===== HELL SUMMARY =====")
    for k, v in sorted(cats.items()): print(f"{k:16s} {v}")
    print("\nlabel x category:")
    for (l, c), n in sorted(bylabel.items()): print(f"  {l:10s} {c:14s} {n}")
    print("\nrustc -> stobx:")
    for (a, b), n in sorted(pairs.items()): print(f"  {a:6s} -> {b}  x{n}")
    bad = cats["FALSE_ACCEPT"] + cats["CRASH"] + cats["OUT_MISMATCH"]
    print("\nVERDICT:", "CLEAN (0 false accepts / 0 crashes / 0 mismatches)" if bad == 0 else f"{bad} PROBLEMS, see ### above")

main()
