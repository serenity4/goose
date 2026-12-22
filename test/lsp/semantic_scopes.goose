// lsp: fixture for test/lsp_protocol.py: a static function value resolves to
// its generic parameter, and globals carry the `global` modifier.
// Lines and columns are 1-based.
var F = 1;
const LIMIT = 10;
fn h() { print(LIMIT); }
fn ::backstop<F>() { F(); }
fn shadow<F>() { F(); let F = 2; print(F); }
fn main() {
    var local = 1;
    backstop() { print("hi"); };
    backstop(h);
    shadow() { print(0); };
    print(F, local);
}
// lsp: token 4:5 variable+declaration+global
// lsp: token 5:7 variable+declaration+readonly+global
// lsp: token 6:16 variable+readonly+global
// lsp: token 7:22 typeParameter+none
// lsp: token 8:18 typeParameter
// lsp: token 8:40 variable+readonly
// lsp: token 10:9 variable+declaration
// lsp: token 14:11 variable+global
// lsp: token 14:14 variable+none
// lsp: references 7:22 2
// lsp: references 8:18 2
// lsp: references 4:5 2
