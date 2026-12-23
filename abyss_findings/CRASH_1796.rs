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
  let mut x: i64 = 1;
  let mut v: Vec<i64> = Vec::new();
  let mut sr4: SelfRef = SelfRef { v: 3, r: &x };
  let mut w5: i64 = 0;
  while w5 < 3 {
    let m7 = &mut sr4;
    sr4.r = &sr4.v;
    w5 = w5 + 1;
  }
  println!("{}", v[3]);
}
