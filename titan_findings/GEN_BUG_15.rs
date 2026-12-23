#![allow(warnings)]
fn take(a: Vec<i64>) -> u64 { a.len() as u64 }
struct Holder<'a> { s: &'a i64 }
fn bump(a: &mut i64) -> i64 { *a = *a + 1; *a }
fn addTo(a: &mut i64, b: &i64) -> i64 { *a = *a + *b; *a }
struct Pair { a: Vec<i64>, b: i64 }
fn consumePair(p: Pair) -> i64 { p.b }
fn pickBoth<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { a }
fn main() {
  let flag: bool = true;
  let flagF: bool = false;
  let mut x: i64 = 1;
  let mut y: i64 = 2;
  let mut z: i64 = 3;
  let mut v: Vec<i64> = Vec::new();
  v.push(1);
  let mut h1: Holder = Holder { s: &z };
  h1 = Holder { s: &y };
  println!("{}", v.len());
  if flagF {
    let mut r2 = &y;
    let mut w3: i64 = 0;
    while w3 < 2 {
      println!("{}", x);
      println!("{}", take(v));
      let p4 = pickBoth(&x, &z);
      w3 = w3 + 1;
    }
    let mut l5: i64 = 6;
    r2 = &l5;
    v = Vec::new();
    v.push(7);
  } else {
    z = Holder { s: &y };
  }
  let mut h6: Holder = Holder { s: &x };
  v = Vec::new();
  v.push(8);
  let mut r7 = &z;
  let mut p8 = pickBoth(&z, &y);
  v.push(4);
  println!("{}", x);
  println!("{}", y);
  println!("{}", z);
  println!("{}", v.len());
}
