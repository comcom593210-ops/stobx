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
  let mut l1: i64 = 3;
  z = 3;
  x = 4;
  println!("{}", t[4..5].len());
  y = 4;
  if flagF {
    return;
  }
  let mut w2: i64 = 0;
  while w2 < 1 {
    let r3 = &z;
    let mut w4: i64 = 0;
    while w4 < 1 {
      let mut w5: i64 = 0;
      while w5 < 2 {
        if t.as_bytes()[2] == b' ' { println!("1"); } else { println!("0"); }
        let mut sr6: SelfRef = SelfRef { v: 5, r: &y };
        let r7 = &x;
        let m8 = &mut x;
        w5 = w5 + 1;
      }
      println!("{}", take(v));
      w4 = w4 + 1;
    }
    if z > 7 {
      if flagF {
        v = Vec::new();
        v.push(8);
        let m9 = &mut l1;
      } else {
        let mut m10 = &mut x;
        println!("{}", *r3);
        let r11 = &v[0];
      }
      v.push(8);
      println!("{}", v[0]);
      v.push(6);
    } else {
      println!("{}", *r3);
      v = Vec::new();
      v.push(3);
      if t.as_bytes()[4] == b' ' { println!("1"); } else { println!("0"); }
    }
    let mut w12: i64 = 0;
    while w12 < 2 {
      p17[3] = 8;
      let mut m13 = &mut l1;
      let q14 = &mut *m13;
      w12 = w12 + 1;
    }
    w2 = w2 + 1;
  }
  let r15 = &l1;
  let p16 = pickBoth(r15, &l1);
  if flag {
    let mut p17 = pickBoth(p16, &z);
    println!("{}", y);
    println!("{}", *r15);
  }
  let mut m18 = &mut l1;
  y = 9;
  let mut m19 = &mut y;
  println!("{}", x);
  println!("{}", y);
  println!("{}", z);
  println!("{}", v.len());
}
