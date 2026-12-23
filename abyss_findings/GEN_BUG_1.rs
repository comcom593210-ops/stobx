#![allow(warnings)]
fn take(a: Vec<i64>) -> u64 { a.len() as u64 }
struct Holder<'a> { s: &'a i64 }
fn bump(a: &mut i64) -> i64 { *a = *a + 1; *a }
fn addTo(a: &mut i64, b: &i64) -> i64 { *a = *a + *b; *a }
struct Pair { a: Vec<i64>, b: i64 }
fn consumePair(p: Pair) -> i64 { p.b }
fn pickBoth<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { a }
struct SelfRef<'a> { v: i64, r: &'a i64 }
fn main() {
  let flag: bool = true;
  let flagF: bool = false;
  let mut x: i64 = 1;
  let mut y: i64 = 2;
  let mut z: i64 = 3;
  let mut v: Vec<i64> = Vec::new();
  v.push(1);
  let t: &str = "hello world 123";
  let mut l1: i64 = 9;
  if flag {
    if flag {
      let mut m2 = &mut l1;
      let mut m3 = &mut z;
      let mut sr4: SelfRef = SelfRef { v: 4, r: &x };
      if flag {
        v[3] = 3;
      } else {
        if t.as_bytes()[3] == b' ' { println!("1"); } else { println!("0"); }
      }
    } else {
      let mut w5: i64 = 0;
      while w5 < 1 {
        println!("{}", v[2]);
        println!("{}", addTo(&mut z, &x));
        let mut h6: Holder = Holder { s: &z };
        v = Vec::new();
        v.push(2);
        w5 = w5 + 1;
      }
    }
    if y > 5 {
      v[3] = 2;
      println!("{}", *r7);
    }
    let mut sc8: i64 = 0; let mut sk9: usize = 0; while sk9 < t.len() { let ch = t.as_bytes()[sk9]; if ch >= b'0' && ch <= b'9' { sc8 += 1; } sk9 += 1; } println!("{}", sc8);
  } else {
    y = 9;
    let h10: Holder = Holder { s: &l1 };
    let mut r11 = &v[0];
  }
  v[2] = 9;
  v = Vec::new();
  v.push(9);
  let r12 = &y;
  if flagF {
    let h13: Holder = Holder { s: &x };
    let mut sr14: SelfRef = SelfRef { v: 8, r: &l1 };
    v.push(9);
    println!("{}", v.len());
  }
  let m15 = &mut y;
  println!("{}", x);
  println!("{}", y);
  println!("{}", z);
  println!("{}", v.len());
}
