// C functions called at an address, which a parameter in any position holds. Linux only.
struct Division { quotient: i32, remainder: i32 }
extern "libc.so.6" { fn dlsym(library: u64, name: const u8&) -> u64; }
extern fn absolute(function: u64, value: i32) -> i32 = function;
extern fn divide(numerator: i32, function: u64, denominator: i32) -> Division = function;
extern fn text::length(text: const u8&, address: u64) -> u64 = address;
extern fn seed(function: u64, seed: u32) = function;
extern fn process(function: u64) -> i32 = function;

fn main() {
    let abs_name = "abs\0";
    let div_name = "div\0";
    let strlen_name = "strlen\0";
    let srand_name = "srand\0";
    let getpid_name = "getpid\0";
    let word = "goose\0";
    seed(dlsym(0, srand_name[0]), 1);
    print(absolute(dlsym(0, abs_name[0]), -3), " ", divide(17, dlsym(0, div_name[0]), 5), " ",
          text::length(word[0], dlsym(0, strlen_name[0])), " ", process(dlsym(0, getpid_name[0])) > 0);
}
