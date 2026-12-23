#!/usr/bin/env python3
import os, re, sys, copy, random, argparse, itertools, subprocess, collections, shutil
from concurrent.futures import ThreadPoolExecutor

ap = argparse.ArgumentParser()
ap.add_argument("n", nargs="?", type=int, default=5000)
ap.add_argument("--seed", type=int, default=4242)
ap.add_argument("--reduce", type=int, default=4)
ap.add_argument("--stobx", default=os.environ.get("STOBX_BIN", "./build/stobx_llvm"))
ap.add_argument("--workers", type=int, default=os.cpu_count() or 2)
ap.add_argument("--outdir", default="abyss_findings")
ap.add_argument("--vg", type=int, default=0)
ap.add_argument("--no-sem", action="store_true")
ap.add_argument("--rust-only", action="store_true")
A = ap.parse_args()

D = "/tmp/abyss"
os.makedirs(D, exist_ok=True)
CNT = itertools.count()
BORROW = {"E0382", "E0499", "E0502", "E0503", "E0505", "E0506", "E0507", "E0597", "E0716", "E0515",
          "E0381", "E0384", "E0594", "E0596", "E0373", "E0713", "E0521", "E0621", "E0510"}
BAD_RT = re.compile(r"double free|segmentation fault|core dumped|corrupted|AddressSanitizer|Aborted", re.I)
CLEAN_MSG = re.compile(r"bound|out of range|index|panic|overflow|assert|underflow", re.I)
FATAL = ("FALSE_ACCEPT", "CRASH", "CRASH_OOB", "OUT_MISMATCH")
WARN = ("PANIC_MISSED", "PANIC_DIFF", "VG_ERRORS", "FALSE_REJECT", "OTHER_OK", "OTHER_BAD", "TIMEOUT")
BASE_VG = [None]

S_BASE = "own do take(a: List<i64>) -> u64 { return a.len(); }\n"
R_BASE = "#![allow(warnings)]\nfn take(a: Vec<i64>) -> u64 { a.len() as u64 }\n"
STR_DECL = ('let t: string = "hello world 123";', 'let t: &str = "hello world 123";')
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
    "vclear": dict(s="", r="", probe=["v.clear();", "pri(v.len());"]),
    "vinsert": dict(s="", r="", probe=["v.insert(0, 5);", "pri(v.len());"]),
    "vremove": dict(s="", r="", probe=["pri(v.remove(0));", "pri(v.len());"]),
    "vidx": dict(s="", r="", probe=["pri(v[0]);", "v[0] = 4;", "pri(v[0]);"]),
    "str": dict(
        s="", r="",
        probe=[STR_DECL, ("pri(len(t));", 'println!("{}", t.len());'),
               ("pri(len(slice(t, 1, 4)));", 'println!("{}", t[1..4].len());'),
               ("if (t[3] == ' ') { pri(1); } else { pri(0); }",
                'if t.as_bytes()[3] == b\' \' { println!("1"); } else { println!("0"); }'),
               ("let mut c0: i64 = 0; let mut k0: u64 = 0; while (k0 < len(t)) { if (t[k0] >= '0' and t[k0] <= '9') "
                "{ c0 = c0 + 1; } k0 = k0 + 1; } pri(c0);",
                'let mut c0: i64 = 0; let mut k0: usize = 0; while k0 < t.len() { let ch = t.as_bytes()[k0]; '
                'if ch >= b\'0\' && ch <= b\'9\' { c0 += 1; } k0 += 1; } println!("{}", c0);')]),
    "selfref": dict(
        s="struct SelfRef<'a> { v: i64; r: &'a i64; }", r="struct SelfRef<'a> { v: i64, r: &'a i64 }",
        probe=["let mut s: SelfRef = SelfRef { v: 3, r: &x };", "s.r = &s.v;", "pri(*s.r);",
               "let mut s2: SelfRef = SelfRef { v: 4, r: &y };", "let m = &mut s2;", "m.v = 9;", "pri(s2.v);"]),
}
INIT = ["let flag: bool = true;", "let flagF: bool = false;", "let mut x: i64 = 1;", "let mut y: i64 = 2;",
        "let mut z: i64 = 3;", "let mut v: List<i64> = List::new();", "v.push(1);"]
FINAL = ["pri(x);", "pri(y);", "pri(z);", "pri(v.len());"]


def to_rust(l):
    l = re.sub(r"\bpri\((.*)\);", r'println!("{}", \1);', l)
    l = l.replace("List::new()", "Vec::new()").replace("List<i64>", "Vec<i64>")
    l = re.sub(r"\breturn 0;", "return;", l)
    return re.sub(r"\b(if|while) \((.*)\) \{", r"\1 \2 {", l)


def L(t): return ["L", t]
def X(a, b): return ["X", a, b]
def P(items): return [X(*i) if isinstance(i, tuple) else L(i) for i in items]


def emit(ns, ind, S, R):
    p = "  " * ind
    for n in ns:
        if n[0] == "L":
            S.append(p + n[1]); R.append(p + to_rust(n[1]))
        elif n[0] == "X":
            S.append(p + n[1]); R.append(p + n[2])
        elif n[0] == "IF":
            h = f"{p}if ({n[1]}) {{"; S.append(h); R.append(to_rust(h)); emit(n[2], ind + 1, S, R)
            if n[3]:
                S.append(f"{p}}} else {{"); R.append(f"{p}}} else {{"); emit(n[3], ind + 1, S, R)
            S.append(p + "}"); R.append(p + "}")
        else:
            a = f"{p}let mut {n[1]}: i64 = 0;"; b = f"{p}while ({n[1]} < {n[2]}) {{"
            S.append(a); R.append(to_rust(a)); S.append(b); R.append(to_rust(b)); emit(n[3], ind + 1, S, R)
            c = f"{p}  {n[1]} = {n[1]} + 1;"; S.append(c); R.append(c); S.append(p + "}"); R.append(p + "}")


def render_both(tree, F):
    S, R = [], []; emit(tree, 1, S, R)
    sd = "".join(FEATS[f]["s"] + "\n" for f in sorted(F) if FEATS[f]["s"])
    rd = "".join(FEATS[f]["r"] + "\n" for f in sorted(F) if FEATS[f]["r"])
    return (S_BASE + sd + "do main() -> i32 {\n" + "\n".join(S) + "\n  return 0;\n}\n",
            R_BASE + rd + "fn main() {\n" + "\n".join(R) + "\n}\n")


class Gen:
    def __init__(self, rnd, feats):
        self.r, self.f, self.n, self.moved, self.loops = rnd, feats, 0, False, 0
        self.sc = [{"x": ("int", 1), "y": ("int", 1), "z": ("int", 1), "v": ("list", 1)}]
        self.names = ["x", "y", "z", "v"]
        self.used = collections.Counter()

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

    def sc_mut(self, n):
        for s in reversed(self.sc):
            if n in s: return s[n][1]

    def sc_kind(self, n):
        for s in reversed(self.sc):
            if n in s: return s[n][0]

    def stmt(self, depth):
        r, F = self.r, self.f
        refs, mrefs, hold, pairs = self.vis("ref"), self.vis("mref"), self.vis("holder"), self.vis("pair")
        srs = self.vis("selfref")
        mutrefs = [k for k in self.vis(("ref", "mref", "holder")) if self.sc_mut(k)]
        W = {"let_ref": 10, "let_mref": 6, "use_ref": 10 if refs or mrefs else 0,
             "reassign": 6 if mutrefs else 0, "assign": 6,
             "escape": 6 if depth > 0 and [k for k in mutrefs if self.sc_kind(k) == "ref"] else 0,
             "print": 3, "push": 4, "len": 2, "take": 4, "reinit": 3, "let_int": 3,
             "reborrow": 6 if "reborrow" in F and mrefs else 0,
             "copyref": 3 if "copyref" in F and (refs or mrefs) else 0,
             "holder": 4 if "holder" in F else 0, "holder_use": 3 if hold else 0,
             "call_mut": 5 if "mutparam" in F else 0, "pick": 4 if "pick" in F else 0,
             "pair_new": 3 if "pair" in F else 0, "pair_op": 6 if pairs else 0,
             "vclear": 1 if "vclear" in F else 0, "vinsert": 3 if "vinsert" in F else 0,
             "vremove": 1 if "vremove" in F else 0, "vread": 4 if "vidx" in F else 0,
             "vwrite": 3 if "vidx" in F else 0,
             "s_len": 2 if "str" in F else 0, "s_slice": 4 if "str" in F else 0,
             "s_idx": 3 if "str" in F else 0, "s_count": 2 if "str" in F else 0,
             "sr_new": 4 if "selfref" in F else 0, "sr_op": 12 if srs else 0,
             "if": 9 if depth < 3 else 0, "while": 6 if depth < 3 else 0, "exit": 3 if "loopctl" in F else 0}
        op = r.choices(list(W), list(W.values()))[0]
        if self.moved and op in ("push", "len", "take", "vclear", "vinsert", "vremove", "vread", "vwrite") \
                and r.random() < 0.85:
            op = "reinit"
        self.used[op] += 1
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
        if op == "vclear": return [L("v.clear();")]
        if op == "vinsert": return [L(f"v.insert({r.choice([0, 0, 0, 1, 2])}, {k});")]
        if op == "vremove": return [L(f"pri(v.remove({r.choice([0, 0, 0, 0, 1, 2])}));")]
        if op == "vread": return [L(f"pri(v[{r.choice([0, 0, 0, 0, 1, 2, 3])}]);")]
        if op == "vwrite": return [L(f"v[{r.choice([0, 0, 0, 0, 1, 2, 3])}] = {k};")]
        if op == "s_len": return [X("pri(len(t));", 'println!("{}", t.len());')]
        if op == "s_slice":
            a = r.randint(0, 11); b = a + r.randint(0, 4) if r.random() < 0.9 else r.randint(0, 20)
            b = max(b, 0)
            return [X(f"pri(len(slice(t, {a}, {b})));", f'println!("{{}}", t[{a}..{b}].len());')]
        if op == "s_idx":
            i = r.randint(0, 14) if r.random() < 0.9 else r.randint(15, 18)
            return [X(f"if (t[{i}] == ' ') {{ pri(1); }} else {{ pri(0); }}",
                      f'if t.as_bytes()[{i}] == b\' \' {{ println!("1"); }} else {{ println!("0"); }}')]
        if op == "s_count":
            c = self.nm("sc"); q = self.nm("sk")
            return [X(f"let mut {c}: i64 = 0; let mut {q}: u64 = 0; while ({q} < len(t)) {{ if (t[{q}] >= '0' and "
                      f"t[{q}] <= '9') {{ {c} = {c} + 1; }} {q} = {q} + 1; }} pri({c});",
                      f"let mut {c}: i64 = 0; let mut {q}: usize = 0; while {q} < t.len() {{ let ch = "
                      f"t.as_bytes()[{q}]; if ch >= b'0' && ch <= b'9' {{ {c} += 1; }} {q} += 1; }} "
                      f'println!("{{}}", {c});')]
        if op == "sr_new":
            n = self.nm("sr"); self.decl(n, "selfref", 1)
            return [L(f"let mut {n}: SelfRef = SelfRef {{ v: {k}, r: &{r.choice(ints)} }};")]
        if op == "sr_op":
            s = r.choice(srs); c = r.randint(0, 6)
            if c == 0: return [L(f"{s}.r = &{s}.v;")]
            if c == 1: return [L(f"pri(*{s}.r);")]
            if c == 2: return [L(f"{s}.v = {k};")]
            if c == 3:
                t = self.nm("sr"); self.decl(t, "selfref", 1); return [L(f"let mut {t} = {s};")]
            if c == 4:
                q = self.nm("m"); return [L(f"let {q} = &mut {s};"), L(f"{q}.v = {k};")]
            if c == 5: return [L(f"{s}.r = &{r.choice(ints)};")]
            return [L(f"pri({s}.v);")]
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


def gen_program(rnd, F):
    g = Gen(rnd, F)
    head = [L(t) for t in INIT] + ([X(*STR_DECL)] if "str" in F else [])
    body = g.block(0, rnd.randint(6, 14))
    tail = [L("v = List::new();"), L("v.push(1);")] if g.moved else []
    return head + body + tail + [L(t) for t in FINAL], g.names, g.used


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
            ["delete", "dup", "swap", "move", "flip", "rename", "cond", "lit"])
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
        elif op == "lit" and lst[i][0] == "L":
            s = lst[i][1]; found = list(re.finditer(r"(?<![\w])\d+(?![\w])", s))
            if found:
                m = rnd.choice(found); lst[i][1] = s[:m.start()] + str(rnd.randint(0, 5)) + s[m.end():]
        elif op == "cond" and lst[i][0] == "IF":
            lst[i][1] = {"flag": "flagF", "flagF": "flag"}.get(lst[i][1], lst[i][1])
    return t


def first_line(s):
    for l in s.splitlines():
        if "error" in l: return l.strip()[:150]
    return (s.strip().splitlines() or ["?"])[0][:150]


def nums(s): return [l.strip() for l in s.splitlines() if re.fullmatch(r"\s*-?\d+\s*", l)]


def vg_count(path):
    if not shutil.which("valgrind"): return None
    try:
        p = subprocess.run(["valgrind", "--trace-children=yes", A.stobx, "--strict-intent", "--no-fix", "--run", path],
                           capture_output=True, text=True, timeout=300)
    except subprocess.TimeoutExpired:
        return None
    return sum(int(m) for m in re.findall(r"ERROR SUMMARY: (\d+) errors", p.stderr))


def judge(tree, F, vg=False):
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
        rr = None
        if ok:
            b = subprocess.run(["rustc", "--edition", "2021", "-o", bn, rp], capture_output=True, text=True, timeout=90)
            if b.returncode != 0:
                R["cat"] = "GEN_BUG"; R["msg"] = first_line(b.stderr); return R
            rr = subprocess.run([bn], capture_output=True, text=True, timeout=10)
        panic = rr is not None and rr.returncode != 0
        sr = subprocess.run([A.stobx, "--strict-intent", "--no-fix", "--run", sp],
                            capture_output=True, text=True, timeout=30)
        out = sr.stdout + sr.stderr
        scodes = re.findall(r"\[([OIAC]\d{3})\]", out)
        crashed = sr.returncode < 0 or sr.returncode >= 128 or BAD_RT.search(out)
        if crashed:
            if ok and panic and CLEAN_MSG.search(out): R["cat"] = "AGREE_PANIC"
            elif ok and panic: R["cat"] = "CRASH_OOB"; R["msg"] = f"rust panicked (rc={rr.returncode}); stobx rc={sr.returncode}: {out[:160]}"
            else: R["cat"] = "CRASH"; R["msg"] = f"rc={sr.returncode}: {out[:180]}"
            return R
        if sr.returncode == 0:
            if not ok:
                R["cat"] = "FALSE_ACCEPT"; R["msg"] = f"RUSTC: {first_line(rc.stderr)}\nSTOBX: accepted"; return R
            if panic:
                R["cat"] = "PANIC_MISSED"
                R["msg"] = (f"rust panicked: {first_line(rr.stderr)}\nrust ={nums(rr.stdout)}\nstobx={nums(sr.stdout)} (rc=0)")
                return R
            if nums(rr.stdout) == nums(sr.stdout):
                R["cat"] = "AGREE_OK"
                if vg and BASE_VG[0] is not None:
                    n = vg_count(sp)
                    if n is not None and n > BASE_VG[0]:
                        R["cat"] = "VG_ERRORS"; R["msg"] = f"valgrind: {n} errors vs baseline {BASE_VG[0]}"
            else:
                R["cat"] = "OUT_MISMATCH"; R["msg"] = f"rust ={nums(rr.stdout)}\nstobx={nums(sr.stdout)}"
            return R
        if scodes:
            if ok: R["cat"] = "FALSE_REJECT"; R["msg"] = first_line(out)
            else: R["cat"] = "AGREE_REJECT"; R["pair"] = (codes[0], scodes[0])
            return R
        if ok and panic:
            if nums(rr.stdout) == nums(sr.stdout): R["cat"] = "AGREE_PANIC"
            else:
                R["cat"] = "PANIC_DIFF"; R["msg"] = f"rust ={nums(rr.stdout)}\nstobx={nums(sr.stdout)} rc={sr.returncode}: {first_line(out)}"
            return R
        R["cat"] = "OTHER_OK" if ok else "OTHER_BAD"; R["msg"] = first_line(out); return R
    except subprocess.TimeoutExpired:
        R["cat"] = "TIMEOUT"; return R
    finally:
        for p in (sp, rp, rm, bn):
            try: os.remove(p)
            except OSError: pass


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
        body = [L(t) for t in INIT] + P(d["probe"]) + [L(t) for t in FINAL]
        s_src, r_src = render_both(body, {f})
        base = f"{D}/probe_{f}"
        open(base + ".stobx", "w").write(s_src); open(base + ".rs", "w").write(r_src)
        rc = subprocess.run(["rustc", "--edition", "2021", "-o", base + ".bin", base + ".rs"],
                            capture_output=True, text=True)
        if rc.returncode != 0:
            report.append((f, "OFF", "probe is invalid Rust: " + first_line(rc.stderr))); continue
        if A.rust_only: on.add(f); report.append((f, "ON", "rust-only")); continue
        rr = subprocess.run([base + ".bin"], capture_output=True, text=True, timeout=10)
        sr = subprocess.run([A.stobx, "--strict-intent", "--no-fix", "--run", base + ".stobx"],
                            capture_output=True, text=True, timeout=30)
        out = sr.stdout + sr.stderr
        if sr.returncode != 0 and not re.search(r"\[[OI]\d{3}\]", out):
            report.append((f, "OFF", "stobx: " + first_line(out))); continue
        if sr.returncode != 0:
            on.add(f); report.append((f, "ON", "WARNING: stobx rejects a VALID probe: " + first_line(out))); continue
        if not A.no_sem and nums(rr.stdout) != nums(sr.stdout):
            report.append((f, "OFF", f"SEMANTIC DIFF on a valid probe: rust={nums(rr.stdout)} stobx={nums(sr.stdout)}")); continue
        on.add(f); report.append((f, "ON", ""))
    return on, report


def make(i, F):
    rnd = random.Random(A.seed * 1000003 + i)
    tree, names, used = gen_program(rnd, F); label = "GEN"
    if rnd.random() < 0.45: tree = mutate(rnd, tree, names); label = "MUT"
    return tree, label, used


def main():
    if not shutil.which("rustc"): sys.exit("rustc missing")
    if not A.rust_only and not os.path.exists(A.stobx): sys.exit(f"stobx not found: {A.stobx}")
    on, rep = probe_feats()
    print("FEATURES:")
    for f, st, why in rep: print(f"  {st:3s} {f:10s} {why}")
    if not on: sys.exit("no features enabled")
    if A.vg and not A.rust_only:
        hello = f"{D}/hello.stobx"; open(hello, "w").write(render_both([L(t) for t in INIT + FINAL], on)[0])
        BASE_VG[0] = vg_count(hello); print(f"valgrind baseline: {BASE_VG[0]} errors")
    print(f"\nRunning {A.n} programs, seed={A.seed}, workers={A.workers}", flush=True)
    cats, bylab, pairs = collections.Counter(), collections.Counter(), collections.Counter()
    found, opstat = collections.defaultdict(list), collections.defaultdict(collections.Counter)

    def work(i):
        tree, label, used = make(i, on)
        return i, tree, label, used, judge(tree, on, vg=bool(A.vg) and i % A.vg == 0)
    with ThreadPoolExecutor(max_workers=A.workers) as ex:
        for done, (i, tree, label, used, R) in enumerate(ex.map(work, range(A.n)), 1):
            c = R["cat"]; cats[c] += 1; bylab[(label, c)] += 1
            if R["pair"]: pairs[R["pair"]] += 1
            for o in used: opstat[o][c] += 1
            if (c in FATAL or c in WARN or c == "GEN_BUG") and len(found[c]) < max(A.reduce, 2):
                found[c].append((i, tree, R))
            if done % 500 == 0:
                print(f"... {done}/{A.n} OK={cats['AGREE_OK']} REJ={cats['AGREE_REJECT']} PAN={cats['AGREE_PANIC']} "
                      f"FA={cats['FALSE_ACCEPT']} FR={cats['FALSE_REJECT']} CR={cats['CRASH'] + cats['CRASH_OOB']} "
                      f"OM={cats['OUT_MISMATCH']} PM={cats['PANIC_MISSED']}", flush=True)

    print("\n===== ABYSS SUMMARY =====")
    for k, v in sorted(cats.items()): print(f"{k:16s} {v}")
    print("\nlabel x category:")
    for (l, c), n in sorted(bylab.items()): print(f"  {l:4s} {c:14s} {n}")
    print("\nrustc -> stobx (agreed rejects):")
    for (a, b), n in sorted(pairs.items()): print(f"  {a:6s} -> {b}  x{n}")
    print("\nper-op coverage:")
    for o, cc in sorted(opstat.items(), key=lambda kv: -sum(kv[1].values())):
        tot = sum(cc.values()); ok_, rj, pn = cc["AGREE_OK"], cc["AGREE_REJECT"], cc["AGREE_PANIC"]
        print(f"  {o:10s} {tot:5d}   {ok_:5d} / {rj:5d} / {pn:4d} / {tot - ok_ - rj - pn}")

    os.makedirs(A.outdir, exist_ok=True)
    for c, items in found.items():
        for i, tree, R in items[:2 if c in ("GEN_BUG", "VG_ERRORS") else A.reduce]:
            red, calls = (tree, 0) if c in ("GEN_BUG", "VG_ERRORS") else reduce_tree(tree, on, c)
            J = judge(red, on)
            tag = f"{A.outdir}/{c}_{i}"
            open(tag + ".stobx", "w").write(J["s"]); open(tag + ".rs", "w").write(J["r"])
            print(f"\n##### {c}  (program #{i}, reduced in {calls} checks, saved {tag}.stobx/.rs)")
            print(J["msg"] or R["msg"])
            print("do main() -> i32 {" + J["s"].split("do main() -> i32 {")[1])
    bad = sum(cats[c] for c in FATAL); warn = sum(cats[c] for c in WARN)
    acc = sum(cats[c] for c in ("AGREE_OK", "AGREE_PANIC", "PANIC_MISSED", "PANIC_DIFF", "FALSE_REJECT", "OTHER_OK", "R_ACCEPT"))
    print(f"\nrustc-accepted programs: {acc}/{A.n}  generator bugs: {cats['GEN_BUG']}")
    if not A.rust_only:
        print("FATAL (false accepts / crashes / output mismatches):", bad)
        print("WARN  (false rejects / panics not reproduced / other):", warn)
        print("VERDICT:", "CLEAN" if bad == 0 and cats["PANIC_MISSED"] == 0 else "SEE ##### ABOVE")


main()
