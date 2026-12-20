// What encloses a coroutine's body is what encloses each `resume`.
fn frame<F>() { F(); }
fn ask(i: i64) { const if within<frame> { print("in ", i); } else { print("out ", i); } }

coro fn gen(n: i64) yield i64 { for i in n { ask(i); yield i; } }

fn main() {
    var g = gen { 4 };
    resume(g);
    frame() { resume(g); };
    resume(g);
}
