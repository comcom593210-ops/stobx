#!/usr/bin/env python3
# probe_syntax.py : which of these candidate syntaxes does stobx accept? (no rustc needed)
# OK = compiled and ran (exit 0)
# SAFETY = parsed fine, the safety checker rejected it (error[O..]/[I..]) -> the syntax EXISTS
# NO = syntax / name error -> this spelling is not supported
import os, re, subprocess, sys, tempfile

STOBX = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("STOBX_BIN", "./build/stobx_llvm")
FLAGS = ["--strict-intent", "--no-fix", "--run"]

def prog(body, top=""):
    return top + "\ndo main() -> i32 {\n" + body + "\n return 0;\n}\n"

C = [] # (group, name, source)
def add(group, name, body, top=""): C.append((group, name, prog(body, top)))

# ---- closures
add("closure", "rust-style |a| typed", "let f = |a: i64| -> i64 { a + 1 }; pri(f(2));")
add("closure", "rust-style |a| short", "let f = |a| a + 1; pri(f(2));")
add("closure", "do-lambda", "let f = do(a: i64) -> i64 { return a + 1; }; pri(f(2));")
add("closure", "fn-lambda", "let f = fn(a: i64) -> i64 { return a + 1; }; pri(f(2));")
add("closure", "capture by ref", "let x: i64 = 5; let f = |a: i64| -> i64 { a + x }; pri(f(1));")
add("closure", "move closure", "let x: i64 = 5; let f = move |a: i64| -> i64 { a + x }; pri(f(1));")
# ---- enums / match
E1 = "enum Shape { Circle(i64), Square(i64), Empty }"
add("enum", "tuple variants (comma)", "let s = Shape::Circle(3); match s { Shape::Circle(r) => { pri(r); } Shape::Square(w) => { pri(w); } Shape::Empty => { pri(0); } }", E1)
add("enum", "tuple variants (semicolon)", "let s = Shape::Circle(3); pri(1);", "enum Shape { Circle(i64); Empty; }")
add("enum", "unit-only enum", "let c = Color::Red; pri(1);", "enum Color { Red, Green }")
add("enum", "match on int", "let x: i64 = 2; match x { 1 => { pri(1); } _ => { pri(0); } }")
add("enum", "match with ()", "let x: i64 = 2; match (x) { 1 => { pri(1); } _ => { pri(0); } }")
add("enum", "if let", "let o: Option<i64> = Some(3); if let Some(v) = o { pri(v); }")
# ---- Option / Result
add("option", "Option Some/None match", "let o: Option<i64> = Some(3); match o { Some(v) => { pri(v); } None => { pri(0); } }")
add("option", "Option::Some", "let o: Option<i64> = Option::Some(3); pri(1);")
add("option", "unwrap", "let o: Option<i64> = Some(3); pri(o.unwrap());")
add("option", "Result Ok/Err", "let r: Result<i64, string> = Ok(3); match r { Ok(v) => { pri(v); } Err(e) => { pri(0); } }")
# ---- generics / traits / methods
add("generic", "generic fn", "pri(ident(4));", "do ident<T>(a: T) -> T { return a; }")
add("generic", "generic fn read", "pri(ident(4));", "read do ident<T>(a: T) -> T { return a; }")
add("generic", "generic struct", "let w: Wrap<i64> = Wrap { v: 3 }; pri(w.v);", "struct Wrap<T> { v: T; }")
add("generic", "bounded generic", "pri(ident(4));", "do ident<T: Copy>(a: T) -> T { return a; }")
add("trait", "trait + impl", "let s = Sq { w: 3 }; pri(s.area());",
    "struct Sq { w: i64; }\ntrait Shape { do area(self: &Sq) -> i64; }\nimpl Shape for Sq { do area(self: &Sq) -> i64 { return self.w * self.w; } }")
add("trait", "inherent impl", "let s = Sq { w: 3 }; pri(s.area());",
    "struct Sq { w: i64; }\nimpl Sq { read do area(self: Sq) -> i64 { return self.w; } }")
add("trait", "impl with read self", "let s = Sq { w: 3 }; pri(s.area());",
    "struct Sq { w: i64; }\nimpl Sq { do area(read self) -> i64 { return self.w; } }")
add("trait", "dyn object", "let s = Sq { w: 3 }; let b: &dyn Shape = &s; pri(b.area());",
    "struct Sq { w: i64; }\ntrait Shape { do area(self: &Sq) -> i64; }\nimpl Shape for Sq { do area(self: &Sq) -> i64 { return 1; } }")
# ---- iterators / loops
add("iter", "for in list", "let mut v: List<i64> = List::new(); v.push(1); for e in v { pri(e); }")
add("iter", "for in &list", "let mut v: List<i64> = List::new(); v.push(1); for e in &v { pri(*e); }")
add("iter", "for range", "for i in 0..3 { pri(i); }")
add("iter", "for C-style", "for (let mut i: i64 = 0; i < 3; i = i + 1) { pri(i); }")
add("iter", "v.iter()", "let mut v: List<i64> = List::new(); v.push(1); for e in v.iter() { pri(*e); }")
add("iter", "loop + break", "let mut i: i64 = 0; loop { i = i + 1; if (i > 2) { break; } } pri(i);")
# ---- shared ownership / interior mutability
add("shared", "Rc::new", "let a = Rc::new(5); let b = Rc::clone(&a); pri(*b);")
add("shared", "Rc .clone()", "let a = Rc::new(5); let b = a.clone(); pri(*b);")
add("shared", "Arc::new", "let a = Arc::new(5); let b = Arc::clone(&a); pri(*b);")
add("shared", "Rc<List>", "let a: Rc<List<i64>> = Rc::new(List::new()); pri(1);")
add("interior", "Cell", "let c = Cell::new(1); c.set(2); pri(c.get());")
add("interior", "RefCell borrow_mut", "let c = RefCell::new(1); { let mut b = c.borrow_mut(); *b = 2; } pri(*c.borrow());")
add("interior", "Mutex", "let m = Mutex::new(1); { let mut g = m.lock(); *g = 2; } pri(1);")
# ---- drop / destructors
add("drop", "impl Drop", "{ let g = Guard { id: 1 }; } pri(2);",
    "struct Guard { id: i64; }\nimpl Drop for Guard { do drop(self: &mut Guard) { pri(self.id); } }")
add("drop", "destructor keyword", "{ let g = Guard { id: 1 }; } pri(2);",
    "struct Guard { id: i64; }\ndrop do dropGuard(g: Guard) { pri(g.id); }")
add("drop", "explicit drop()", "let mut v: List<i64> = List::new(); drop(v); pri(1);")
add("drop", "bare block scope", "{ let a: i64 = 1; pri(a); } pri(2);")
# ---- raw pointers / unsafe / FFI
add("raw", "unsafe block", "let x: i64 = 1; unsafe { pri(x); }")
add("raw", "raw ptr type *i64", "let x: i64 = 1; let p: *i64 = &x; pri(1);")
add("raw", "*mut / *const", "let mut x: i64 = 1; let p: *mut i64 = &mut x; unsafe { *p = 2; } pri(x);")
add("raw", "cast to ptr", "let x: i64 = 1; let p = &x as *const i64; pri(1);")
add("raw", "alloc / free", "let p = alloc(8); free(p); pri(1);")
add("raw", "malloc", "let p = malloc(8); free(p); pri(1);")
add("ffi", "extern decl", "pri(abs(-3));", "extern do abs(x: i32) -> i32;")
add("ffi", "extern C", "pri(abs(-3));", 'extern "C" do abs(x: i32) -> i32;')
add("ffi", "extern block", "pri(1);", 'extern "C" { do abs(x: i32) -> i32; }')
# ---- concurrency / async
add("thread", "spawn closure", "let h = spawn(|| { pri(1); }); h.join(); pri(2);")
add("thread", "thread::spawn", "let h = thread::spawn(|| { pri(1); }); h.join(); pri(2);")
add("thread", "spawn do-lambda", "let h = spawn(do() { pri(1); }); join(h); pri(2);")
add("thread", "channel", "let (tx, rx) = channel(); tx.send(1); pri(rx.recv());")
add("thread", "task keyword", "task { pri(1); } pri(2);")
add("async", "async do", "pri(1);", "async do f() -> i64 { return 1; }")
add("async", "await", "let x = f().await; pri(x);", "async do f() -> i64 { return 1; }")
# ---- modules / macros
add("module", "mod block", "pri(m::f());", "mod m { do f() -> i64 { return 1; } }")
add("module", "namespace", "pri(m::f());", "namespace m { do f() -> i64 { return 1; } }")
add("module", "import", "pri(1);", "import math;")
add("module", "use", "pri(1);", "use math;")
add("macro", "known macro", "pri(double!(7));", "macro double(x) { (x * 2) }")
add("macro", "comptime", "pri(comptime (3 + 4));")
# ---- list / map / string library surface
add("lib", "list.pop", "let mut v: List<i64> = List::new(); v.push(1); pri(v.pop());")
add("lib", "list.get", "let mut v: List<i64> = List::new(); v.push(1); pri(v.get(0));")
add("lib", "list.clear", "let mut v: List<i64> = List::new(); v.push(1); v.clear(); pri(v.len());")
add("lib", "list.insert/remove", "let mut v: List<i64> = List::new(); v.push(1); v.insert(0, 2); pri(v.remove(0));")
add("lib", "list.contains", "let mut v: List<i64> = List::new(); v.push(1); pri(v.contains(1));")
add("lib", "list.sort", "let mut v: List<i64> = List::new(); v.push(2); v.push(1); v.sort(); pri(v[0]);")
add("lib", "list.extend", "let mut v: List<i64> = List::new(); let mut w: List<i64> = List::new(); w.push(1); v.extend(w); pri(v.len());")
add("lib", "Map<string,i64>", 'let mut m: Map<string, i64> = Map::new(); m.insert("a", 1); pri(m.get("a"));')
add("lib", "HashMap", 'let mut m: HashMap<string, i64> = HashMap::new(); m.insert("a", 1); pri(1);')
add("lib", "Set", "let mut s: Set<i64> = Set::new(); s.insert(1); pri(s.len());")
add("lib", "string +", 'let a: string = "x"; let b: string = a + "y"; pri(len(b));')
add("lib", "string concat()", 'let b: string = concat("x", "y"); pri(len(b));')
add("lib", "string.len()", 'let a: string = "xy"; pri(a.len());')
add("lib", "string find", 'let a: string = "xy"; pri(find(a, "y"));')
add("lib", "string split", 'let a: string = "x y"; let p = split(a, " "); pri(p.len());')
add("lib", "toInt", 'let a: string = "12"; pri(toInt(a));')
add("lib", "file read", 'let s = readFile("/etc/hostname"); pri(1);')

def run(src):
    with tempfile.NamedTemporaryFile("w", suffix=".stobx", delete=False) as f:
        f.write(src); path = f.name
    try:
        r = subprocess.run([STOBX] + FLAGS + [path], capture_output=True, text=True, timeout=30)
    except subprocess.TimeoutExpired:
        return "TIMEOUT", ""
    finally:
        os.unlink(path)
    out = r.stdout + r.stderr
    if r.returncode < 0 or r.returncode >= 128: return "CRASH", out
    if r.returncode == 0: return "OK", ""
    if re.search(r"\[[OI]\d{3}\]", out): return "SAFETY", next((l for l in out.splitlines() if "error" in l), "")
    return "NO", next((l for l in out.splitlines() if "error" in l or l.strip()), "")

if not os.path.exists(STOBX): sys.exit(f"stobx not found: {STOBX}")
group = None; yes = {}
for g, name, src in C:
    st, msg = run(src)
    if g != group: print(f"\n[{g}]"); group = g
    mark = {"OK": "YES ", "SAFETY": "YES*", "NO": "no ", "CRASH": "CRASH", "TIMEOUT": "TIME"}[st]
    print(f" {mark:5s} {name:28s} {msg[:100].strip()}")
    yes.setdefault(g, []).append(st in ("OK", "SAFETY"))
print("\nsummary (supported spellings per group):")
for g, v in yes.items(): print(f" {g:10s} {sum(v)}/{len(v)}")
print("\nYES = compiled and ran; YES* = parsed, rejected by the safety checker (syntax exists); no = not this spelling")
