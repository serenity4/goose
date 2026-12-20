// `within<f>` is true exactly where `return from f` would find a call to
// leave: helpers shared by both kinds of call path, in either order.
import within.lib;

enum Found { None, Some { v: i64 } }
const TRACE = true;

fn frame<F>() { F(); }
fn frame<F>(n: i64) { for i in n { F(); } }      // the same overload set

fn ask() { const if within<frame> { print("in"); } else { print("out"); } }
fn through() { ask(); }                          // asks only in what it calls

// Leaves for the nearest frame, or does without one.
fn give_up(n: i64) {
    defer print("cleanup ", n);
    const if within<frame> { return from frame; } else { print("no frame ", n); }
}

// Nothing calls it, so no frame encloses it, and that is no error.
fn unreached() { give_up(0); }

// The other kinds of list a `const if` stands in, and its connectives.
fn kinds(f: Found) -> i64 {
    const if TRACE && !within<frame> { print("traced"); }
    return match f {
        const if within<frame> { Some s => s.v, } else { Some => -1, },
        None => 0,
    };
}

// An ordinary name outside a `const if` or `const assert` condition.
fn within<T>(x: T) -> bool { return x > 1; }

fn main() {
    through();
    frame() { through(); };
    frame(2) { through(); };
    through();

    give_up(1);
    frame() { give_up(2); print("not reached"); };
    frame() { frame() { give_up(3); print("not reached"); }; print("outer goes on"); };
    give_up(4);

    let f: Found = Found.Some { v: 7 };
    print(kinds(f));
    frame() { print(kinds(f)); };

    frame() { lib::ask(); };
    lib::frame() { lib::ask(); ask(); };
    lib::frame() { const if within<lib::frame> && !within<::frame> { print("qualified"); } };

    fn local<F>() { const if within<local> { print("in itself"); } F(); }
    fn ask_local() { const if within<local> { print("local in"); } else { print("local out"); } }
    ask_local();
    local() { ask_local(); };

    print(within(2), " ", within<i64>(1));
}
