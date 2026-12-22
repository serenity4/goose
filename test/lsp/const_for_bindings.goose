// lsp: fixture for test/lsp_protocol.py: const for bindings are type parameters,
// linked to their header. Lines and columns are 1-based.
struct P { x: i64, y: f64 }
enum Shape { Circle { r: i64 }, Dot }
fn visit<T>(value: T&) {
    const for <N, A, U> in fields<T> { let u: U = value.A; print(N, u); }
}
fn cases<T>(value: T) {
    match value { const for <N, V> in variants<T> { V c => print(N), } }
}
fn main() {
    var p = P { 1, 2.0 };
    visit(&p);
    let s: Shape = Shape.Dot {};
    cases(s);
    const for <T> in types<i64, f64> { let z: T = default<T>(); print(z); }
    const for <C> in [1, 2] { print(C); }
    print(rebuild(p).x);
}
fn rebuild<T>(value: T) -> T { return T { const for <N, A> in fields<T> { A: value.A, } }; }
// lsp: token 6:16 typeParameter+declaration
// lsp: token 6:66 typeParameter+none
// lsp: token 6:57 typeParameter
// lsp: token 6:47 typeParameter
// lsp: token 9:53 typeParameter
// lsp: token 17:37 typeParameter
// lsp: token 20:75 typeParameter
// lsp: references 6:66 2
// lsp: references 6:57 2
// lsp: references 9:53 2
// lsp: references 16:47 3
// lsp: references 17:37 2
// lsp: references 20:84 3
// lsp: definition 20:75 -> 20:57
// lsp: rename 20:84 Acc -> 3
