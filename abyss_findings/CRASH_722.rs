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
  let mut x: i64 = 1;
  let mut y: i64 = 2;
  let mut v: Vec<i64> = Vec::new();
  let mut sr1: SelfRef = SelfRef { v: 2, r: &y };
  if flag {
    sr1.r = &x;
  }
  let m5 = &mut x;
  let m11 = &mut sr1;
  println!("{}", v[3]);
}
