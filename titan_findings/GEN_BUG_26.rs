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
  v.push(5);
  let r1 = &x;
  println!("{}", *r1);
  println!("{}", *r1);
  let x = pickBoth(r1, &z);
  println!("{}", *p2);
  println!("{}", *p2);
  println!("{}", x);
  println!("{}", y);
  println!("{}", z);
  println!("{}", v.len());
}
