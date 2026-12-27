// An error in a function of an imported file is only reported if the program
// calls it.
import unused_import.broken;
fn main() { print(broken::used()); }
