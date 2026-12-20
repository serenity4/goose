// A worker starts a call path of its own: no call of the program that spawns
// it encloses it, even where the spawn stands in one.
fn frame<F>() { F(); }
fn ask() -> u8[:] { const if within<frame> { return "in"; } else { return "out"; } }

thread_fn worker(n: i64) {
    print("worker ", n, " ", ask());
    frame() { print("worker ", n, " ", ask(), " its own"); };
}

fn main() {
    frame() { print("main ", ask()); thread_wait(thread_spawn(worker, 1)); };
    print("main ", ask());
    thread_wait(thread_spawn(worker, 2));
}
