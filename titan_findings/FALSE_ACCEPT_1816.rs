#![allow(warnings)]
fn take(a: Vec<i64>) -> u64 { a.len() as u64 }
struct Holder<'a> { s: &'a i64 }
fn bump(a: &mut i64) -> i64 { *a = *a + 1; *a }
fn addTo(a: &mut i64, b: &i64) -> i64 { *a = *a + *b; *a }
struct Pair { a: Vec<i64>, b: i64 }
fn consumePair(p: Pair) -> i64 { p.b }
fn pickBoth<'a>(a: &'a i64, b: &'a i64) -> &'a i64 { a }
fn main() {
  let mut y: i64 = 2;
  let mut z: i64 = 3;
  let p1 = pickBoth(&y, &z);
  let mut c2 = p1;
  println!("{}", bump(&mut z));
  let mut c10 = c2;
}
