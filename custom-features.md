# Custom features (added by @serenity4)

Commits are given by title, since rebasing changes their hashes: `git log -F --grep='<title>'` finds them.

## Printing templates

Commit: Add `printf`, `strf` and `appendf` (and `formatf` as an alias to `appendf` for consistency)

`printf`/`strf`/`formatf` functions, with an `appendf` alias for `formatf` to better reflect the function behavior.
These functions are implemented in C++ under `src/printf.h`, executed when expanding the C template, destructuring to
a `print`/`str`/`format` call that is typechecked again and re-expanded at compile-time.

They enable the specification of a template separately from the values: `hello {} from {}!` instead of interleaving
function arguments with the string structure. `{}` represent holes, which are to be filled with values supplied as
arguments after the template. `{{` and `}}` must be used in templates to add a literal `{` or `}`, akin to `%%` for
C-style `printf`.
Holes accept specifiers which transform the value before printing. `{ digits(1) }` will call `style::digits(value, 1)`,
`{ ::floor digits(1) layout::left_pad(10) }` would call `layout::left_pad(style::digits(floor(value), 1), 10)`.

The template also supports annotations with a `<...>` syntax, which are also parsed in C++ during template expansion.
To insert literal `<` and `>`, one must use `<<` and `>>`, akin to `{{`/`}}` as previously mentioned.
Annotations can name a constant global string (e.g. `let red = \x1b[31;m`), which may contain other annotations.
The following syntactic structures are recognized in annotations:
- `#ffbb00`, `#fb0`: 6- and 3- hexadecimal color codes.
- `rgb(r g b)`, in decimal notation (0 to 255) without commas.
- `hsl(h s l)`
- `oklab(L a b)`
- `oklch(L C h)`
- `on color` with `color` being an actual color specified as per the previous items.
- `bold`, `dim`, `italic`, `underline`, `reverse`, `strike`
- Global references, defaulting to the `style::` namespace: `timing_color`, `timings::color`.
  Use `::color` to use the unnamed namespace.
A full style reset can be expressed as `</>`.
For instance, `Hello <bold red on #00ffff>from</> {}` to style `from` in bold red with a cyan background; annotations
can be thus stacked sequentially, `bold`/`red` being interpreted as two separate names from `style::bold` and `style::red`.

Argument/hole matching and validity of annotations are checked at compile-time.

## Syntax additions

Commit: Support `coroutine` and `parallel` as full keywords

`coroutine` and `parallel` can be used identically to `coro` and `par`, to be a bit more explicit.

## `within` built-in reflection

Commit: Add `within` `const if` function

`const if within<func>` can now be used to know at compile-time whether we are inside of a given function, enabling
patterns of the sort: `const if within<backstop> { return from backstop; } else { exit(1); }` which were notably
useful to allow the implementation of the `bail` library under `~/programming/goose/libraries/bail.goose` to not require
a top-level `backstop` call.

This feature addition is not expected to be really useful other than in structured implementation patterns such as `bail.goose`.

Proposed in an issue at https://github.com/aardappel/goose/issues/631.

## `is_enum` built-in reflection

Commit: Add is_enum<T>

`const if is_enum<T>` tells at compile-time whether `T` is an enum, i.e. whether `const for` can expand `variants<T>`.
Both `Shape` and `Shape..` are, but not a variant such as `Shape.Circle`, which has fields instead.

Generic code that walks through any type needs it to choose between `fields<T>` and `variants<T>`, since expanding the
wrong one is an error. Without it, each enum had to be declared as one next to its type. Used by the serializer under
`~/programming/goose/serializer`, which doesn't compile with the stock compiler for this reason.

## Calling C functions through their address

Commit: Call extern functions through an address

`extern fn wait_idle(function: u64, device: u64) -> i32 = function;` declares a C function which is called at the address
held by its parameter `function`; the other parameters are those of the C function. The parameter is named where the
symbol string of an `extern fn` would go, and may have any name or position, but has to be a `u64`.

Some libraries only give out functions by address. Vulkan notably does so for its extensions, through
`vkGetInstanceProcAddr`. Goose could already call through a pointer for members of `extern "lib" { ... }`, but only one
that it had looked up itself when the program started. Such a function is treated as one of these, in a library named `=`.

Only documented here, to keep the changes few. A package with C of its own can't declare one: its `extern fn`s are all
expected in that C. Used by the Vulkan bindings under `~/programming/goose/vulkan`.

## Unused functions of imported files

Commit: Skip unused functions of imported files

The stock compiler checks the body of every function that isn't generic, called or not. It is now only the case for those
of the file being compiled, so that an import costs little for what isn't used. An error in a function of an imported file
is then only reported if the program calls it, or when checking that file itself: `goose check file.goose`. The language
server still checks them all. An `extern fn` implemented by a package's own C is still checked too, since that C may use
the types it names.

This is a condition in `TypeCheck::CheckRoots`. Used by the Vulkan bindings under `~/programming/goose/vulkan`, to which it
matters most: 50 ms per build.

## Programs named like a library

Commit: Let a file import a library of its own name

`import window;` in a program `window.goose` now imports the library `window`. The stock compiler finds the program itself,
which is already loaded, so the import does nothing and every use of the library fails with "unknown function". This also
holds for blessed packages such as `gfx`, and the language server completes such imports. If nothing else has that name,
the import still does nothing.

Only the file itself is skipped: the other files of a program still come before the libraries.
A program's `helper.goose` that imports `window` therefore gets the program's `window.goose`, not the library.

This is a condition in `ParseProgram`.

## Fix for `return from` that could cross thread boundaries

Commits:
- Prevent `return from` from crossing a thread's entry
- Check a thread_fn's body as a root of its own
- Refuse an export whose callee returns from a call around it

A boring fix, submitted in https://github.com/aardappel/goose/pull/630.

## Goose LSP additions

### Indentation

Commit: Allow customization of indentation spaces

Formatting now takes an `--indent=N` parameter to support other counts of spaces than the previously hardcoded 4 spaces.

### Generic parameter additions

Commit: Improve generic parameter handling in LSP

Generic parameters are now more properly recognized in function bodies.
Const and non-cost globals are now differentiated.
