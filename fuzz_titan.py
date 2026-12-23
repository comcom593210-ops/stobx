#!/usr/bin/env python3
import os, re, sys, copy, random, argparse, itertools, subprocess, collections, shutil
from concurrent.futures import ThreadPoolExecutor

ap = argparse.ArgumentParser()
ap.add_argument("n", nargs="?", type=int, default=5000)
ap.add_argument("--seed", type=int, default=2026)
ap.add_argument("--reduce", type=int, default=4, help="max findings to auto-reduce per category")
ap.add_argument("--stobx", default=os.environ.get("STOBX_BIN", "./build/stobx_llvm"))
ap.add_argument("--workers", type=int, default=os.cpu_count() or 2)
ap.add_argument("--outdir", default="titan_findings")
ap.add_argument("--rust-only", action="store_true", help="only check the generator against rustc")
A = ap.parse_args()

D = "/tmp/titan"
os.makedirs(D, exist_ok=True)
CNT = itertools.count()
BORROW = {"E0382", "E0499", "E0502", "E0503", "E0505", "E0506", "E0507", "E0597", "E0716", "E0515",
          "E0381", "E0384", "E0594", "E0596", "E0373", "E0713", "E0521", "E0621", "E0510"}
BAD_RT = re.compile(r"double free|segmentation fault|core dumped|corrupted|AddressSanitizer|Aborted", re.I)

S_BASE = "own do take(a: List<i64>) -> u64 { return a.len(); }\n"
R_BASE = "#![allow(warnings)]\nfn take(a: Vec<i64>) -> u64 { a.len() as u64 }\n"
FEATS = {
    "holder": dict(
        s="struct Holder<'a> { s: &'a i64; }", r="struct Holder<'a> { s: &'a i64 }",
        probe=["let h: Holder = Holder { s: &x };", "pri(*h.s);"]),
    "pick": dict(
        s="read do pickBoth<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { return a; }",
        r="fn pickBoth<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { a }",
        probe=["let p = pickBoth(&x, &y);", "pri(*p);"]),
    "mutparam": dict(
        s="do bump(a: &mut i64) -> i64 { *a = *a + 1; return *a; }\n"
          "do addTo(a: &mut i64, b: &i64) -> i64 { *a = *a + *b; return *a; }",
        r="fn bump(a: &mut i64) -> i64 { *a = *a + 1; *a }\n"
          "fn addTo(a: &mut i64, b: &i64) -> i64 { *a = *a + *b; *a }",
        probe=["pri(bump(&mut x));", "pri(addTo(&mut x, &y));", "let m = &mut z;", "pri(bump(m));", "pri(bump(m));"]),
    "reborrow": dict(
        s="", r="",
        probe=["let m = &mut x;", "let q = &mut *m;", "*q = 3;", "*m = 4;", "let s = &*m;", "pri(*s);"]),
    "elemref": dict(s="", r="", probe=["let e = &v[0];", "pri(*e);"]),
    "pair": dict(
        s="struct Pair { a: List<i64>; b: i64; }\nown do consumePair(p: Pair) -> i64 { return p.b; }",
        r="struct Pair { a: Vec<i64>, b: i64 }\nfn consumePair(p: Pair) -> i64 { p.b }",
        probe=["let mut p: Pair = Pair { a: List::new(), b: 3 };", "let f = &mut p.b;", "*f = 4;",
               "let a = p.a;", "pri(a.len());", "p.a = List::new();", "p.b = 5;", "let g = &p.b;",
               "pri(*g);", "pri(p.b);", "pri(consumePair(p));"]),
    "copyref": dict(
        s="", r="",
        probe=["let r = &x;", "let c = r;", "pri(*c);", "let m = &mut y;", "let n = m;", "*n = 3;"]),
    "cmp": dict(s="", r="", probe=["if (x > 2) {", "pri(x);", "}"]),
    "loopctl": dict(
        s="", r="",
        probe=["let mut i: i64 = 0;", "while (i < 3) {", "if (flagF) {", "break;", "}", "i = i + 1;", "}",
               "if (flagF) {", "return 0;", "}"]),
}
INIT = ["let flag: bool = true;", "let flagF: bool = false;", "let mut x: i64 = 1;", "let mut y: i64 = 2;",
        "let mut z: i64 = 3;", "let mut v: List<i64> = List::new();", "v.push(1);"]
FINAL = ["pri(x);", "pri(y);", "pri(z);", "pri(v.len());"]


def to_rust(l):
    l = re.sub(r"\bpri\((.*)\);", r'println!("{}", \1);', l)
    l = l.replace("List::new()", "Vec::new()").replace("List<i64>", "Vec<i64>")
    l = re.sub(r"\breturn 0;", "return;", l)
    return re.sub(r"\b(if|while) \((.*)\) \{", r"\1 \2 {", l)


def render_nodes(ns, ind, out):
    p = "  " * ind
    for n in ns:
        if n[0] == "L":
            out.append(p + n[1])
        elif n[0] == "IF":
            out.append(f"{p}if ({n[1]}) {{"); render_nodes(n[2], ind + 1, out)
            if n[3]:
                out.append(f"{p}}} else {{"); render_nodes(n[3], ind + 1, out)
            out.append(p + "}")
        else:
            out.append(f"{p}let mut {n[1]}: i64 = 0;")
            out.append(f"{p}while ({n[1]} < {n[2]}) {{"); render_nodes(n[3], ind + 1, out)
            out.append(f"{p}  {n[1]} = {n[1]} + 1;"); out.append(p + "}")


def render_both(tree, F):
    lines = []; render_nodes(tree, 1, lines)
    sd = "".join(FEATS[f]["s"] + "\n" for f in sorted(F) if FEATS[f]["s"])
    rd = "".join(FEATS[f]["r"] + "\n" for f in sorted(F) if FEATS[f]["r"])
    s = S_BASE + sd + "do main() -> i32 {\n" + "\n".join(lines) + "\n  return 0;\n}\n"
    r = R_BASE + rd + "fn main() {\n" + "\n".join(to_rust(l) for l in lines) + "\n}\n"
    return s, r


def L(t): return ["L", t]


class Gen:
    def __init__(self, rnd, feats):
        self.r, self.f, self.n, self.moved, self.loops = rnd, feats, 0, False, 0
        self.sc = [{"x": ("int", 1), "y": ("int", 1), "z": ("int", 1), "v": ("list", 1)}]
        self.names = ["x", "y", "z", "v"]

    def nm(self, p):
        self.n += 1; return f"{p}{self.n}"

    def vis(self, kinds, mut=None):
        if isinstance(kinds, str): kinds = (kinds,)
        return [k for s in self.sc for k, (kd, m) in s.items() if kd in kinds and (mut is None or m == mut)]

    def decl(self, name, kind, mut):
        self.sc[-1][name] = (kind, mut); self.names.append(name)

    def block(self, depth, n):
        self.sc.append({}); out = []
        for _ in range(n): out += self.stmt(depth)
        self.sc.pop(); return out

    def target(self):
        r = self.r; pairs = self.vis("pair")
        if pairs and r.random() < 0.2: return f"{r.choice(pairs)}.b"
        if "elemref" in self.f and r.random() < 0.15: return "v[0]"
        return r.choice(self.vis("int"))

    def stmt(self, depth):
        r, F = self.r, self.f
        refs, mrefs, hold, pairs = self.vis("ref"), self.vis("mref"), self.vis("holder"), self.vis("pair")
        mutrefs = [k for k in self.vis(("ref", "mref", "holder")) if self.sc_mut(k)]
        W = {"let_ref": 10, "let_mref": 6, "use_ref": 10 if refs or mrefs else 0,
             "reassign": 6 if mutrefs else 0, "assign": 6,
             "escape": 6 if depth > 0 and [k for k in mutrefs if self.sc_kind(k) == "ref"] else 0, "print": 3, "push": 4, "len": 2, "take": 4,
             "reinit": 3, "let_int": 3,
             "reborrow": 6 if "reborrow" in F and mrefs else 0, "copyref": 3 if "copyref" in F and (refs or mrefs) else 0,
             "holder": 4 if "holder" in F else 0, "holder_use": 3 if hold else 0,
             "call_mut": 5 if "mutparam" in F else 0, "pick": 4 if "pick" in F else 0,
             "pair_new": 3 if "pair" in F else 0, "pair_op": 6 if pairs else 0,
             "if": 9 if depth < 3 else 0, "while": 6 if depth < 3 else 0, "exit": 3 if "loopctl" in F else 0}
        op = r.choices(list(W), list(W.values()))[0]
        if self.moved and op in ("push", "len", "take") and r.random() < 0.85: op = "reinit"
        ints = self.vis("int"); k = r.randint(2, 9); mu = r.random() < 0.4; m = "mut " if mu else ""
        if op == "let_ref":
            n = self.nm("r"); t = self.target(); self.decl(n, "ref", mu); return [L(f"let {m}{n} = &{t};")]
        if op == "let_mref":
            n = self.nm("m"); t = self.target()
            if t == "v[0]": t = r.choice(ints)
            self.decl(n, "mref", mu); return [L(f"let {m}{n} = &mut {t};")]
        if op == "use_ref":
            n = r.choice(refs + mrefs)
            if n in mrefs and r.random() < 0.5: return [L(f"*{n} = {k};")]
            return [L(f"pri(*{n});")]
        if op == "reassign":
            n = r.choice(mutrefs); kd = self.sc_kind(n)
            if kd == "ref": return [L(f"{n} = &{self.target()};")]
            if kd == "mref":
                t = self.target()
                return [L(f"{n} = &mut {r.choice(ints) if t == 'v[0]' else t};")]
            return [L(f"{n} = Holder {{ s: &{r.choice(ints)} }};")]
        if op == "escape":
            n = r.choice([q for q in mutrefs if self.sc_kind(q) == "ref"]); l = self.nm("l"); self.decl(l, "int", 1)
            return [L(f"let mut {l}: i64 = {k};"), L(f"{n} = &{l};")]
        if op == "assign": return [L(f"{r.choice(ints)} = {k};")]
        if op == "print": return [L(f"pri({r.choice(ints)});")]
        if op == "push": return [L(f"v.push({k});")]
        if op == "len": return [L("pri(v.len());")]
        if op == "take":
            self.moved = True; return [L("pri(take(v));")]
        if op == "reinit":
            self.moved = False; return [L("v = List::new();"), L(f"v.push({k});")]
        if op == "let_int":
            n = self.nm("l"); self.decl(n, "int", 1); return [L(f"let mut {n}: i64 = {k};")]
        if op == "reborrow":
            n = r.choice(mrefs); q = self.nm("q")
            if r.random() < 0.6:
                self.decl(q, "mref", mu); return [L(f"let {m}{q} = &mut *{n};")]
            self.decl(q, "ref", mu); return [L(f"let {m}{q} = &*{n};")]
        if op == "copyref":
            n = r.choice(refs + mrefs); c = self.nm("c")
            self.decl(c, "mref" if n in mrefs else "ref", mu); return [L(f"let {m}{c} = {n};")]
        if op == "holder":
            h = self.nm("h"); self.decl(h, "holder", mu)
            return [L(f"let {m}{h}: Holder = Holder {{ s: &{r.choice(ints)} }};")]
        if op == "holder_use": return [L(f"pri(*{r.choice(hold)}.s);")]
        if op == "call_mut":
            t = r.choice(ints)
            if mrefs and r.random() < 0.4: return [L(f"pri(bump({r.choice(mrefs)}));")]
            if r.random() < 0.5: return [L(f"pri(bump(&mut {t}));")]
            return [L(f"pri(addTo(&mut {t}, &{r.choice(ints)}));")]
        if op == "pick":
            n = self.nm("p"); self.decl(n, "ref", mu)
            a = f"&{r.choice(ints)}" if not refs or r.random() < 0.7 else r.choice(refs)
            return [L(f"let {m}{n} = pickBoth({a}, &{r.choice(ints)});")]
        if op == "pair_new":
            n = self.nm("pp"); self.decl(n, "pair", 1)
            return [L(f"let mut {n}: Pair = Pair {{ a: List::new(), b: {k} }};")]
        if op == "pair_op":
            p = r.choice(pairs); c = r.randint(0, 4)
            if c == 0:
                a = self.nm("pa"); self.decl(a, "list", 1)
                return [L(f"let {a} = {p}.a;"), L(f"pri({a}.len());")]
            if c == 1: return [L(f"{p}.a = List::new();")]
            if c == 2: return [L(f"{p}.b = {k};")]
            if c == 3: return [L(f"pri({p}.b);")]
            return [L(f"pri(consumePair({p}));")]
        if op == "if":
            cond = r.choice(["flag", "flagF"] + ([f"{r.choice(ints)} > {k}"] if "cmp" in F else []))
            a = self.block(depth + 1, r.randint(1, 4))
            b = self.block(depth + 1, r.randint(1, 3)) if r.random() < 0.5 else None
            return [["IF", cond, a, b]]
        if op == "while":
            c = self.nm("w"); self.loops += 1
            body = self.block(depth + 1, r.randint(1, 4)); self.loops -= 1
            return [["W", c, r.randint(1, 3), body]]
        if op == "exit":
            return [["IF", "flagF", [L("break;" if self.loops and r.random() < 0.7 else "return 0;")], None]]
        return [L(f"pri({r.choice(ints)});")]

    def sc_mut(self, n):
        for s in reversed(self.sc):
            if n in s: return s[n][1]

    def sc_kind(self, n):
        for s in reversed(self.sc):
            if n in s: return s[n][0]


def gen_program(rnd, F):
    g = Gen(rnd, F)
    body = g.block(0, rnd.randint(6, 14))
    tail = [L("v = List::new();"), L("v.push(1);")] if g.moved else []
    return [L(t) for t in INIT] + body + tail + [L(t) for t in FINAL], g.names


def all_lists(ns):
    yield ns
    for n in ns:
        if n[0] == "IF":
            yield from all_lists(n[2])
            if n[3]: yield from all_lists(n[3])
        elif n[0] == "W":
            yield from all_lists(n[3])


def mutate(rnd, tree, names):
    t = copy.deepcopy(tree)
    for _ in range(rnd.choice([1, 1, 2])):
        lists = [l for l in all_lists(t) if l]
        lst = rnd.choice(lists); i = rnd.randrange(len(lst)); op = rnd.choice(
            ["delete", "dup", "swap", "move", "flip", "rename", "cond"])
        if op == "delete": del lst[i]
        elif op == "dup": lst.insert(i, copy.deepcopy(lst[i]))
        elif op == "swap" and i + 1 < len(lst): lst[i], lst[i + 1] = lst[i + 1], lst[i]
        elif op == "move": n = lst.pop(i); lst.insert(rnd.randrange(len(lst) + 1), n)
        elif op == "flip" and lst[i][0] == "L":
            s = lst[i][1]
            if "&mut " in s: s = s.replace("&mut ", "&", 1)
            else: s = re.sub(r"&(?=[A-Za-z_*])", "&mut ", s, count=1)
            lst[i][1] = s
        elif op == "rename" and lst[i][0] == "L":
            s = lst[i][1]; found = [m for m in re.finditer(r"(?<![.\w])([a-z]+\d*)\b", s) if m.group(1) in names]
            if found:
                m = rnd.choice(found); s = s[:m.start(1)] + rnd.choice(names) + s[m.end(1):]; lst[i][1] = s
        elif op == "cond" and lst[i][0] == "IF":
            lst[i][1] = {"flag": "flagF", "flagF": "flag"}.get(lst[i][1], lst[i][1])
    return t


def first_line(s):
    for l in s.splitlines():
        if "error" in l: return l.strip()[:150]
    return (s.strip().splitlines() or ["?"])[0][:150]


def nums(s): return [l.strip() for l in s.splitlines() if re.fullmatch(r"\s*-?\d+\s*", l)]


def judge(tree, F):
    s_src, r_src = render_both(tree, F)
    base = f"{D}/t{next(CNT)}"
    sp, rp, rm, bn = base + ".stobx", base + ".rs", base + ".rmeta", base + ".bin"
    open(sp, "w").write(s_src); open(rp, "w").write(r_src)
    R = dict(cat="?", pair=None, msg="", s=s_src, r=r_src)
    try:
        rc = subprocess.run(["rustc", "--edition", "2021", "--emit=metadata", "-o", rm, rp],
                            capture_output=True, text=True, timeout=60)
        ok = rc.returncode == 0
        codes = re.findall(r"error\[(E\d+)\]", rc.stderr)
        if not ok and (not codes or not set(codes) <= BORROW):
            R["cat"] = "GEN_BUG"; R["msg"] = first_line(rc.stderr); return R
        if A.rust_only:
            R["cat"] = "R_ACCEPT" if ok else "R_REJECT"; R["pair"] = (codes[0], "-") if codes else None; return R
        sr = subprocess.run([A.stobx, "--strict-intent", "--no-fix", "--run", sp],
                            capture_output=True, text=True, timeout=30)
        out = sr.stdout + sr.stderr
        scodes = re.findall(r"\[([OIAC]\d{3})\]", out)
        if sr.returncode < 0 or sr.returncode >= 128 or BAD_RT.search(out):
            if "stobx runtime panic:" in out and ok:
                subprocess.run(["rustc", "--edition", "2021", "-o", bn, rp], capture_output=True, text=True, timeout=90)
                rr = subprocess.run([bn], capture_output=True, text=True, timeout=10)
                if rr.returncode != 0:
                    R["cat"] = "AGREE_PANIC"; return R
            R["cat"] = "CRASH"; R["msg"] = out[:200]; return R
        if sr.returncode == 0:
            if not ok:
                R["cat"] = "FALSE_ACCEPT"; R["msg"] = f"RUSTC: {first_line(rc.stderr)}\nSTOBX: accepted"; return R
            subprocess.run(["rustc", "--edition", "2021", "-o", bn, rp], capture_output=True, text=True, timeout=90)
            rr = subprocess.run([bn], capture_output=True, text=True, timeout=10)
            if nums(rr.stdout) == nums(sr.stdout): R["cat"] = "AGREE_OK"
            else:
                R["cat"] = "OUT_MISMATCH"; R["msg"] = f"rust ={nums(rr.stdout)}\nstobx={nums(sr.stdout)}"
            return R
        if scodes:
            if ok: R["cat"] = "FALSE_REJECT"; R["msg"] = first_line(out)
            else: R["cat"] = "AGREE_REJECT"; R["pair"] = (codes[0], scodes[0])
            return R
        R["cat"] = "OTHER_OK" if ok else "OTHER_BAD"; R["msg"] = first_line(out); return R
    except subprocess.TimeoutExpired:
        R["cat"] = "TIMEOUT"; return R
    finally:
        for p in (sp, rp, rm, bn):
            try: os.remove(p)
            except OSError: pass


def vg_count(path):
    if not shutil.which("valgrind"): return None
    try:
        p = subprocess.run(["valgrind", "--trace-children=yes", A.stobx, "--strict-intent", "--no-fix", "--run", path],
                           capture_output=True, text=True, timeout=300)
    except subprocess.TimeoutExpired:
        return None
    return sum(int(m) for m in re.findall(r"ERROR SUMMARY: (\d+) errors", p.stderr))


def paths(ns, pre=()):
    for i, n in enumerate(ns):
        yield pre + (i,)
        if n[0] == "IF":
            yield from paths(n[2], pre + (i, 2))
            if n[3]: yield from paths(n[3], pre + (i, 3))
        elif n[0] == "W":
            yield from paths(n[3], pre + (i, 3))


def locate(tree, p):
    lst = tree
    for j in range(0, len(p) - 1, 2): lst = lst[p[j]][p[j + 1]]
    return lst, p[-1]


def reduce_tree(tree, F, cat, budget=300):
    calls = [0]

    def still(t):
        calls[0] += 1
        return judge(t, F)["cat"] == cat
    changed = True
    while changed and calls[0] < budget:
        changed = False
        for p in reversed(list(paths(tree))):
            if calls[0] >= budget: break
            try:
                c = copy.deepcopy(tree); lst, i = locate(c, p); node = lst[i]; del lst[i]
            except (IndexError, TypeError): continue
            if still(c): tree = c; changed = True; continue
            if node[0] in ("IF", "W"):
                for f in ((2, 3) if node[0] == "IF" else (3,)):
                    if node[f] and calls[0] < budget:
                        c = copy.deepcopy(tree); lst, i = locate(c, p); lst[i:i + 1] = copy.deepcopy(lst[i][f])
                        if still(c): tree = c; changed = True; break
                else:
                    if node[0] == "IF" and node[3] and calls[0] < budget:
                        c = copy.deepcopy(tree); lst, i = locate(c, p); lst[i][3] = None
                        if still(c): tree = c; changed = True
    return tree, calls[0]


def probe_feats():
    on = set(); report = []
    for f, d in FEATS.items():
        body = [L(t) for t in INIT + d["probe"] + FINAL]
        s_src, r_src = render_both(body, {f})
        base = f"{D}/probe_{f}"
        open(base + ".stobx", "w").write(s_src); open(base + ".rs", "w").write(r_src)
        rc = subprocess.run(["rustc", "--edition", "2021", "--emit=metadata", "-o", base + ".rmeta", base + ".rs"],
                            capture_output=True, text=True)
        if rc.returncode != 0:
            report.append((f, "OFF", "probe is invalid Rust: " + first_line(rc.stderr))); continue
        if A.rust_only: on.add(f); report.append((f, "ON", "rust-only")); continue
        sr = subprocess.run([A.stobx, "--strict-intent", "--no-fix", "--run", base + ".stobx"],
                            capture_output=True, text=True, timeout=30)
        out = sr.stdout + sr.stderr
        if sr.returncode != 0 and not re.search(r"\[[OI]\d{3}\]", out):
            report.append((f, "OFF", "stobx: " + first_line(out))); continue
        on.add(f)
        if sr.returncode != 0: report.append((f, "ON", "WARNING: stobx rejects a VALID probe: " + first_line(out)))
        else: report.append((f, "ON", ""))
    return on, report


def make(i, F):
    rnd = random.Random(A.seed * 1000003 + i)
    tree, names = gen_program(rnd, F); label = "GEN"
    if rnd.random() < 0.45: tree = mutate(rnd, tree, names); label = "MUT"
    return tree, label


def main():
    if not shutil.which("rustc"): sys.exit("rustc missing: curl https://sh.rustup.rs -sSf | sh -s -- -y --profile minimal")
    if not A.rust_only and not os.path.exists(A.stobx): sys.exit(f"stobx not found: {A.stobx}")
    on, rep = probe_feats()
    print("FEATURES:")
    for f, st, why in rep: print(f"  {st:3s} {f:10s} {why}")
    if not on: sys.exit("no features enabled")
    print(f"\nRunning {A.n} programs, seed={A.seed}, workers={A.workers}", flush=True)
    cats, bylab, pairs, found = collections.Counter(), collections.Counter(), collections.Counter(), collections.defaultdict(list)
    fr_codes = collections.Counter()

    def work(i):
        tree, label = make(i, on); return i, tree, label, judge(tree, on)
    with ThreadPoolExecutor(max_workers=A.workers) as ex:
        for done, (i, tree, label, R) in enumerate(ex.map(work, range(A.n)), 1):
            c = R["cat"]; cats[c] += 1; bylab[(label, c)] += 1
            if R["pair"]: pairs[R["pair"]] += 1
            if c == "FALSE_REJECT":
                _m = re.search(r"([OIAC]\d{3})", R["msg"])
                fr_codes[_m.group(1) if _m else "?"] += 1
            if c in ("FALSE_ACCEPT", "CRASH", "OUT_MISMATCH", "FALSE_REJECT", "OTHER_OK", "OTHER_BAD", "TIMEOUT", "GEN_BUG") \
                    and len(found[c]) < max(A.reduce, 2): found[c].append((i, tree, R))
            if done % 500 == 0:
                print(f"... {done}/{A.n} OK={cats['AGREE_OK']} REJ={cats['AGREE_REJECT']} FA={cats['FALSE_ACCEPT']} "
                      f"FR={cats['FALSE_REJECT']} CR={cats['CRASH']} OM={cats['OUT_MISMATCH']}", flush=True)

    print("\n===== TITAN SUMMARY =====")
    for k, v in sorted(cats.items()): print(f"{k:16s} {v}")
    print("\nlabel x category:")
    for (l, c), n in sorted(bylab.items()): print(f"  {l:4s} {c:14s} {n}")
    print("\nfalse reject by code:")
    for k, v in fr_codes.most_common(): print(f" {k} x{v}")
    print("\nrustc -> stobx:")
    for (a, b), n in sorted(pairs.items()): print(f"  {a:6s} -> {b}  x{n}")

    os.makedirs(A.outdir, exist_ok=True)
    base_vg = None
    if cats["FALSE_ACCEPT"] and not A.rust_only:
        hello = f"{D}/hello.stobx"; open(hello, "w").write(render_both([L(t) for t in INIT + FINAL], on)[0])
        base_vg = vg_count(hello)
    for c, items in found.items():
        for i, tree, R in items[:A.reduce if c != "GEN_BUG" else 2]:
            red, calls = (tree, 0) if c == "GEN_BUG" else reduce_tree(tree, on, c)
            J = judge(red, on)
            tag = f"{A.outdir}/{c}_{i}"
            open(tag + ".stobx", "w").write(J["s"]); open(tag + ".rs", "w").write(J["r"])
            print(f"\n##### {c}  (program #{i}, reduced in {calls} checks, saved {tag}.stobx/.rs)")
            print(J["msg"] or R["msg"])
            main_part = J["s"].split("do main() -> i32 {")[1]
            print("do main() -> i32 {" + main_part)
            if c == "FALSE_ACCEPT" and base_vg is not None:
                n = vg_count(tag + ".stobx")
                if n is None: print("valgrind: no verdict")
                elif n > base_vg: print(f"valgrind: {n} errors vs baseline {base_vg} -> CONFIRMED memory error at runtime")
                else: print(f"valgrind: clean (baseline {base_vg}) -> inconclusive")
    bad = cats["FALSE_ACCEPT"] + cats["CRASH"] + cats["OUT_MISMATCH"]
    acc = cats["AGREE_OK"] + cats["FALSE_REJECT"] + cats["OTHER_OK"] + cats["R_ACCEPT"]
    print(f"\nrustc-accepted programs: {acc}/{A.n}  generator bugs: {cats['GEN_BUG']}")
    if not A.rust_only:
        print("VERDICT:", "CLEAN (0 false accepts / 0 crashes / 0 mismatches)" if bad == 0 else f"{bad} PROBLEMS, see ##### above")


main()
