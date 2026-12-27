// error: parameter function holds the address to call, so it is a u64, not i64
extern fn f(function: i64) = function;
fn main() { f(0); }
