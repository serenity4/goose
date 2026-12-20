// The namespaced side of within_call_path.goose.
namespace lib;

fn frame<F>() { F(); }                           // not ::frame
fn ask() { const if within<frame> { print("lib in"); } else { print("lib out"); } }
