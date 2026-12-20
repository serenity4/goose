// `within` in recursion cycles: a specialization still being checked may ask
// later, so nothing that led back into it may be shared before that is known.
fn frame<F>() { F(); }
fn ask(n: i64) { const if within<frame> { print("in ", n); } else { print("out ", n); } }

// pong is finished before ping, which it calls back, has asked.
recursive fn ping(n: i64) { if n > 0 { pong(n); } ask(n); }
recursive fn pong(n: i64) { ping(n - 1); }

// Enters a frame on its way down, which the levels below are then within.
recursive fn deepen(n: i64) {
    ask(n);
    if n > 0 { frame() { deepen(n - 1); }; }
}

// The same, but asks once the call from within the frame has been checked.
recursive fn surface(n: i64) {
    if n > 0 { frame() { surface(n - 1); }; }
    ask(n);
}

// Leaves the frame around the whole recursion.
recursive fn leave(n: i64) -> i64 {
    if n == 0 { const if within<frame> { return from frame; } }
    let below = if n > 0 { leave(n - 1) } else { 0 };
    return below + 1;
}

fn main() {
    ping(2);
    frame() { pong(2); };
    pong(1);
    deepen(2);
    frame() { deepen(1); };
    surface(2);
    print(leave(3));
    frame() { print(leave(3)); };
    print("end");
}
