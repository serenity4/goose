// error: is_enum takes exactly one type
fn f<T>() { const assert is_enum<T, T>, "enum"; }
fn main() { f<i64>(); }
