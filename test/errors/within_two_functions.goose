// error: expected '>' in const if query
fn f() {}
fn g() {}
fn main() { const if within<f, g> { print(1); } }
