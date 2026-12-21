import os, re, sys, random, subprocess, collections
N = int(sys.argv[1]) if len(sys.argv) > 1 else 1000
STOBX = ["./build/stobx_llvm", "--strict-intent", "--no-fix", "--run"]
D = "/tmp/fz"; os.makedirs(D, exist_ok=True)
BORROW = {"E0382","E0499","E0502","E0503","E0505","E0506","E0507","E0597","E0716","E0515","E0381","E0384","E0594","E0596","E0373","E0713","E0521","E0621"}
BAD_RT = re.compile(r"double free|segmentation fault|core dumped|corrupted|AddressSanitizer|Aborted", re.I)
S_HEAD = "struct Holder<'a> { s: &'a i64; }\nown do take(a: List<i64>) -> u64 { return a.len(); }\nread do pick<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { return a; }\ndo main() -> i32 {\n"
R_HEAD = "#![allow(warnings)]\nstruct Holder<'a> { s: &'a i64 }\nfn take(a: Vec<i64>) -> u64 { a.len() as u64 }\nfn pick<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { a }\nfn main() {\n"
INIT = ["let flag: bool = true;", "let mut x: i64 = 1;", "let mut y: i64 = 2;", "let mut v: List<i64> = List::new();", "v.push(1);"]
def to_rust(l):
    l = re.sub(r"\bpri\((.*)\);", r'println!("{}", \1);', l)
    l = l.replace("List::new()", "Vec::new()").replace("List<i64>", "Vec<i64>")
    return re.sub(r"\b(if|while) \((.*)\) \{", r"\1 \2 {", l)
def build(rnd):
    L, opened, st = [], [], {"k": 0, "moved": False}
    def nk(): st["k"] += 1; return st["k"]
    val = lambda: rnd.randint(1, 9); var = lambda: rnd.choice("xy")
    def step(op):
        if op == "sx": j = nk(); t = var(); L.append(f"let r{j} = &{t};"); opened.append([f"pri(*r{j});"])
        elif op == "mx": j = nk(); t = var(); L.append(f"let r{j} = &mut {t};"); opened.append([f"*r{j} = {val()};"])
        elif op == "el": j = nk(); L.append(f"let r{j} = &v[0];"); opened.append([f"pri(*r{j});"])
        elif op == "sv": j = nk(); L.append(f"let r{j} = &v;"); opened.append([f"pri((*r{j}).len());"])
        elif op == "hd": j = nk(); t = var(); L.append(f"let r{j}: Holder = Holder {{ s: &{t} }};"); opened.append([f"pri(*r{j}.s);"])
        elif op == "pk": j = nk(); L.append(f"let r{j} = pick(&x, &y);"); opened.append([f"pri(*r{j});"])
        elif op == "push": L.append(f"v.push({val()});")
        elif op == "len": L.append("pri(v.len());")
        elif op == "asg": L.append(f"{var()} = {val()};")
        elif op == "ux": L.append(f"pri({var()} + 1);")
        elif op == "take": L.append("pri(take(v));"); st["moved"] = True
        elif op == "re": L.extend(["v = List::new();", f"v.push({val()});"]); st["moved"] = False
        elif op == "ift": L.extend(["if (flag) {", "pri(take(v));", "}"]); st["moved"] = True
        elif op == "ife":
            j = nk(); L.extend([f"let mut e{j} = &x;", "if (flag) {"])
            L.extend([f"let inn{j}: i64 = 5;", f"e{j} = &inn{j};"] if rnd.random() < 0.6 else [f"e{j} = &y;"])
            L.extend(["}", f"pri(*e{j});"])
        elif op == "pks":
            j = nk(); L.extend([f"let mut q{j} = &x;", "if (flag) {"])
            L.extend([f"let yy{j}: i64 = 2;", f"q{j} = pick(&x, &yy{j});"] if rnd.random() < 0.6 else [f"q{j} = pick(&x, &y);"])
            L.extend(["}", f"pri(*q{j});"])
        elif op == "wh":
            j = nk(); L.extend([f"let mut i{j}: i64 = 0;", f"while (i{j} < 2) {{", f"v.push({val()});", f"i{j} = i{j} + 1;", "}"])
    all_ops = ["sx","mx","el","sv","hd","pk","push","len","asg","ux","take","re","ift","ife","pks","wh"]
    vops = {"push","len","take","ift","el","sv"}
    safe = ["asg","ux","re","ife","pks","sx","mx","hd","pk"]
    for _ in range(rnd.randint(3, 8)):
        if opened and rnd.random() < 0.35: L.extend(opened.pop(rnd.randrange(len(opened)))); continue
        op = rnd.choice(all_ops)
        if st["moved"] and op in vops and rnd.random() < 0.85: op = rnd.choice(safe)
        step(op)
    for u in opened:
        if rnd.random() < 0.8: L.extend(u)
    return INIT + L + ["pri(x);", "pri(y);"]
def nums(s): return [l.strip() for l in s.splitlines() if re.fullmatch(r"\s*-?\d+\s*", l)]
cats, pairs, shown = collections.Counter(), collections.Counter(), collections.Counter()
for i in range(N):
    if (i + 1) % 100 == 0: print(f"... {i+1}/{N}", flush=True)
    body = build(random.Random(7 * 1000003 + i))
    sp, rp = f"{D}/p{i}.stobx", f"{D}/p{i}.rs"
    open(sp, "w").write(S_HEAD + "".join(f"  {l}\n" for l in body) + "  return 0;\n}\n")
    open(rp, "w").write(R_HEAD + "".join(f"  {to_rust(l)}\n" for l in body) + "}\n")
    try:
        rc = subprocess.run(["rustc", "--edition", "2021", "--emit=metadata", "-o", f"{D}/p{i}.rmeta", rp], capture_output=True, text=True, timeout=120)
    except subprocess.TimeoutExpired: cats["TIMEOUT"] += 1; continue
    rust_ok = rc.returncode == 0
    rcodes = re.findall(r"error\[(E\d+)\]", rc.stderr)
    if not rust_ok and (not rcodes or not (set(rcodes) & BORROW)): cats["GEN_BUG"] += 1; continue
    try:
        sr = subprocess.run(STOBX + [sp], capture_output=True, text=True, timeout=20)
    except subprocess.TimeoutExpired: cats["TIMEOUT"] += 1; continue
    out = sr.stdout + sr.stderr
    scodes = re.findall(r"\[([OIAC]\d{3})\]", out)
    if sr.returncode < 0 or sr.returncode >= 128 or BAD_RT.search(out): c = "CRASH"
    elif sr.returncode == 0:
        if not rust_ok: c = "FALSE_ACCEPT"
        else:
            subprocess.run(["rustc", "--edition", "2021", "-o", f"{D}/p{i}.bin", rp], capture_output=True, text=True, timeout=120)
            rr = subprocess.run([f"{D}/p{i}.bin"], capture_output=True, text=True, timeout=10)
            c = "AGREE_OK" if nums(rr.stdout) == nums(sr.stdout) else "OUT_MISMATCH"
    elif scodes:
        c = "FALSE_REJECT" if rust_ok else "AGREE_REJECT"
        if not rust_ok: pairs[(rcodes[0], scodes[0])] += 1
    else: c = "OTHER_OK" if rust_ok else "OTHER_BAD"
    cats[c] += 1
    if c in ("FALSE_ACCEPT", "CRASH", "OUT_MISMATCH", "FALSE_REJECT", "OTHER_OK") and shown[c] < 3:
        shown[c] += 1
        print(f"\n### {c} ({sp})\nRUSTC: {rc.stderr.splitlines()[0] if rc.stderr else ''}\nSTOBX: {out[:200]}\n{open(sp).read()}", flush=True)
print("\n===== SUMMARY =====")
for k, v in sorted(cats.items()): print(f"{k:16s} {v}")
print("\nrustc -> stobx:")
for (a, b), n in sorted(pairs.items()): print(f"  {a:6s} -> {b}  x{n}")
