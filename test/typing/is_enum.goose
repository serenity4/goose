// `is_enum<T>` holds exactly where `variants<T>` may be expanded (§6.5), so a
// generic walk over a type can tell an enum from what `fields<T>` takes.
enum Mood { Calm, Angry }
enum Shape { Circle { r: i64, mood: Mood }, Dot }
enum Maybe<T> { None, Some { value: T } }
type Alias = Shape;
struct Point { x: i64, shape: Shape }

fn kind<T>() -> u8[:] {
    const if is_enum<T> { return "enum"; } else { return "other"; }
}

fn show<T>(depth: i64) {
    const if is_enum<T> {
        const for <N, V> in variants<T> { print(depth, " variant ", N); show<V>(depth + 1); }
    } else const if !same<T, i64> {
        const for <N, A, U> in fields<T> { print(depth, " field ", N); show<U>(depth + 1); }
    }
}

fn is_enum(x: i64) -> bool { x > 0 }         // an identifier elsewhere

fn main() {
    print(kind<Mood>(), " ", kind<Shape>(), " ", kind<Shape..>(), " ", kind<Alias>(), " ", kind<Maybe<i64>>());
    print(kind<i64>(), " ", kind<Point>(), " ", kind<Shape.Circle>(), " ", kind<Shape[2]>(), " ", kind<Shape[:]>());
    const assert is_enum<Shape> && !is_enum<Point>, "composes with the connectives";
    print(is_enum(1));
    show<Point>(0);
}
