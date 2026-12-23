# Custom features (added by @serenity4)

# Printing templates (7d8aec8b)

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
- `bold`, `dim`, `italic`, `underline`, `reverse`, `strike`
- Global references, defaulting to the `style::` namespace: `timing_color`, `timings::color`.
  Use `::color` to use the unnamed namespace.
A full style reset can be expressed as `</>`.

# Goose LSP changes

## Indentation (fadb2c8b)

Formatting now takes an `--indent=N` parameter to support other counts of spaces than the previously hardcoded 4 spaces.

## Generic parameter additions (e80080e7)

Generic parameters are now more properly recognized in function bodies.
Const and non-cost globals are now differentiated.

# Syntax additions (3cf856f1)

`coroutine` and `parallel` can be used identically to `coro` and `par`, to be a bit more explicit.

# `within` built-in reflection (f6786093)

Proposed in https://github.com/aardappel/goose/issues/631.
`const if within<func>` can now be used to know at compile-time whether we are inside of a given function.

# Fix for `return from` that could cross thread boundaries (b1c535a2)

Submitted in https://github.com/aardappel/goose/pull/630.
