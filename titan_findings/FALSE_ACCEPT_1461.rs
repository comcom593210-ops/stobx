#![allow(warnings)]
fn take(a: Vec<i64>) -> u64 { a.len() as u64 }
struct Holder<'a> { s: &'a i64 }
fn bump(a: &mut i64) -> i64 { *a = *a + 1; *a }
fn addTo(a: &mut i64, b: &i64) -> i64 { *a = *a + *b; *a }
struct Pair { a: Vec<i64>, b: i64 }
fn consumePair(p: Pair) -> i64 { p.b }
fn pickBoth<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { a }
fn main() {
  let mut l1: i64 = 4;
  let m5 = &mut l1;
  let q6 = &*m5;
  let mut w8: i64 = 0;
  while w8 < 3 {
    let c9 = q6;
    let mut h10: Holder = Holder { s: &l1 };
    w8 = w8 + 1;
  }
}
