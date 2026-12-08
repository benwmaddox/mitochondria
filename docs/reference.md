# Reference: commands, options, built-ins and libraries

The design, in order of how a program is written, is [DESIGN.md](../DESIGN.md); [tutorial.md](tutorial.md) builds a program step by step. This page lists
what can be typed: every command, every option of a built executable, every built-in that DESIGN does not describe where it first comes up, and the library modules.
A test (`docs_mention_everything` in src/platform.rs) fails when a built-in, option, command, library module or example is in none of the docs, so this page stays complete.

## Commands

`mito <command> <program> [options]`. A program is one `.mito` file (the entry file; it may `use "other.mito";` more files) or a system of workers (a file holding `system { ... }`).

| Command | What it does |
| --- | --- |
| `check <program>` | reports the problems found, or says the program loads. `--kinds` lists the kind of every local; `--costs` lists each endpoint's work (bytes zeroed, queries, row reads, table writes, text built). |
| `build <program> [-o app.exe] [--tcc] [--cpu L] [--cflag X]` | an executable: a server (platform web) or a tool (platform cli). Built with clang `-O3`; `--tcc` builds in milliseconds with TinyCC, unoptimized; `--cflag X` (repeatable) hands X to clang in place of `-O3` (`--cflag -O2 --cflag -mavx2`); `--cpu baseline\|x86-64-v2\|x86-64-v3\|native` builds for that CPU level (clang's `-march`; not with `--tcc`). |
| `run <program> [--clang] [-- args]` | builds and runs a command-line program (`@main`) at once. Its stdin may be up to 4 GiB - 1 bytes (read straight into the request text area, held once) and its answer as long (address space reserved, committed as used). What follows `--` is its command line; stdin and stdout are yours. The exit code is the program's. |
| `serve <program> [--clang] [--watch] [executable options]` | builds with TinyCC (or clang) and runs a server at once; `--watch` rebuilds and restarts when a file of the program changes (state starts empty each time). |
| `test <program> [--clang]` | runs the program's `test "name" { ... }` blocks, each on a fresh state with the clock fixed; exit code 1 if one fails. |
| `build --wasm <program> [-o x.wasm] [--wasm-output N] [--cflag X]` | a WebAssembly module (clang's wasm32 target): no imports, a fixed memory. The program is `platform cli` with `@main` as its only entry and one input, `utf8<N> from stdin` (or `ascii<N>`). Exports: `memory`, `input_ptr`, `input_bytes_cap`, `output_bytes_cap`, `render(n)` (the answer's length in the low 32 bits, its address in the high 32). `--wasm-output` sizes the answer (4096). A run that fails traps. So far: no built-in that needs the runtime (such as `str`), no lists, pools, tables or struct values; using one fails the build. Text can be built into a text field of the state (`field += "a" + n`, numbers in decimal) and answered. Numbers are written for speed by default; `-Os`, `-Oz` or `--cflag -DMITO_WASM_SMALL` picks smaller code. Examples: `examples/wasm/validate_utf8.mito`, `examples/wasm/parse_http_date.mito` (small) and `parse_http_date_fast.mito` (fast). `MITO_WASM_C=file` keeps the generated C. |
| `emit-c <program> [-o file.c]` | the generated C, to read or build yourself (a system: `-o dir`, one file per worker kind and system.c). |
| `fmt <file.mito>... [--check] [--write]` | the formatter: prints one file formatted, `--write` rewrites the files in place, `--check` lists the files that would change and exits 1 if any does. Changes only white space (DESIGN.md, Formatting). |
| `sigs <program>` | a tool: every function's parameter and result kinds as the compiler sees them at its calls. |

The platform (web, cli, test) is the entry file's own: `platform cli;` in it, or what its entry points show. There is no `--platform` switch (it is refused with a message saying so): one entry file, one platform (DESIGN.md, Platforms).

## Executable options (a server)

Given to a built server, or to `serve`. A command-line program (`@main`) has none of these: its flags are its own inputs (DESIGN.md, Command-line programs).

| Option | Meaning |
| --- | --- |
| `--port N` | the port to listen on (8080) |
| `--conns N` | connection threads (16; a system's connection threads) |
| `--workers N` | readers that run requests which only read, at once (Linux; default twice the CPUs the process may use; 1 runs one request at a time) |
| `--budget MB` | one program's memory, 1024 by default |
| `--soft MB`, `--hard MB` | turn on memory pressure: above soft pages are trimmed, above hard writes are refused (503) until below |
| `--data DIR` | where the program's tables are kept (SQLite, `DIR/data.db`; default `./data`) |
| `--db FILE` | the database of another program, for a program whose tables are `extern` |
| `--db-sync normal\|full` | when a commit reaches the disk: `normal` (default) at checkpoints; `full` before the answer, so an answered change survives a power cut |
| `--db-memory MB` | SQLite's memory (64 per connection) |
| `--db-fit refuse\|drop` | what to do with data that no longer fits a changed column: refuse to start (default) or drop it |
| `--cache-mb N` | the answer cache (`cache_get` / `cache_put`), 64 MB by default, 0 for none |
| `--files DIR` | the directory `read_stored` reads (an app's stored files) |
| `--loop-budget N` | steps one request's loops may take (at most 2^50, which the compiler's proofs assume) |
| `--seed N`, `--clock MS` | fix the random generator and the clock, for tests |
| `--timing` | every answer carries `X-Handler-Ns`, the handler's own time in nanoseconds |

## Options of a game

A game (platform game, entry `@frame`) is a built executable that opens a window. It needs SDL3 (3.2 or newer) beside it or on the system's library path (`SDL3.dll`, `libSDL3.so.0`); it is loaded when the game starts and
nothing is linked, so a build needs neither the library nor its headers. A game can also render a fixed number of frames in a window that is not shown, and save one.

| Option | Meaning |
| --- | --- |
| `--size WxH` | the window's size in pixels (1280x720; from 16x16 to 8192x8192) |
| `--frames N` | run N frames of 1/60 s in a window that is not shown, then stop (without it the game runs until the window is closed) |
| `--screenshot FILE.ppm` | write the last frame as a PPM image (implies `--frames 1`) |
| `--hold KEYS` | keys (`w,shift`) held down in every frame, to try a game's controls without a person |
| `--mouse DX,DY` | pointer movement added to every frame |
| `--seed N` | fix the random generator |
| `--record FILE` | write each frame's inputs (the `dt` used, the keys the program reads, the pointer's movement) and every `--checkpoint N` frames a hash of the state; runs on a fixed clock and a seed (a fresh one is chosen and stored when `--seed` is not given) |
| `--replay FILE` | run the recorded frames through the program again, in a window that is not shown, with the recorded size, seed, `dt` and inputs; stops with `replay diverged at frame K: expected H1, got H2` and exit code 1 at the first checkpoint whose state hash differs; a file recorded by another program, or a damaged one, is refused with exit code 2 (`--frames N` replays only the first N frames; `--size` overrides the size; `--hold`, `--mouse` and `--seed` are refused) |
| `--checkpoint N` | frames between two state checkpoints in a recording (60; 0: only the last frame's) |
| `--capture DIR` | write the frame as `DIR/frame_000000.png` (numbered by frame) every `--capture-every` frames, live, with `--frames` or with `--replay` (the directory is made) |
| `--capture-every N` | frames between two captures (1) |

## Built-ins described here

DESIGN.md describes most built-ins where they come up (text, JSON, time, crypto, HTML, collections). These are the rest.

| Built-in | What it does |
| --- | --- |
| `abs(x)` | absolute value of an integer or a float |
| `min(a, b)`, `max(a, b)` | the smaller or larger of two numbers: integers give an integer, and a float on either side gives a float |
| `sqrt(x)`, `exp(x)`, `floor(x)`, `sin(x)`, `cos(x)`, `atan2(y, x)`, `pow(x, y)` | the platform's math functions on floats (a negative square root is NaN; angles are in radians); an integer is taken as a float |
| `tan(x)`, `asin(x)`, `acos(x)`, `atan(x)`, `sinh(x)`, `cosh(x)`, `tanh(x)`, `ln(x)`, `log2(x)`, `log10(x)`, `ceil(x)`, `round(x)`, `trunc(x)`, `cbrt(x)`, `hypot(x, y)`, `fmod(x, y)` | more of the same: `ln` is the natural logarithm (`log` prints for debugging); `round` goes half away from zero; `trunc` drops the fraction; `hypot` is `sqrt(x*x + y*y)` without overflow; `fmod` is the remainder with the sign of `x`. Edges are the C library's: `asin`/`acos` outside -1..1, `ln`/`log2`/`log10` of a negative number and `fmod(x, 0)` are NaN, the logarithms of 0 are minus infinity; NaN and infinity are all written as `null` in JSON (so a NaN and an infinity cannot be told apart there; compare in code). Last digits of the transcendental functions differ between math libraries (the platform's), so round before comparing. The standard library adds more (below) |
| `asinh`, `acosh`, `atanh`, `exp2`, `exp10`, `expm1`, `log1p`, `logb`, `nearbyint`, `rint`, `significand`, `gamma`, `lgamma`, `tgamma`, `j0`, `j1`, `y0`, `y1`, `fabs` `(x)`; `copysign`, `drem`, `nextafter`, `nexttoward`, `scalb`, `fmin`, `fmax` `(x, y)`; `ldexp(x, n)`, `scalbln(x, n)`; `fma(x, y, z)` | the rest of jq 1.8's math functions (`pow10` is `exp10`), on floats (an integer is taken as a float; `n` of `ldexp` and `scalbln` is cut to an integer in -100000 to 100000, NaN is 0). They are the platform's math library's, so a result is what its libm gives, bit for bit: two libms (glibc, the Windows C library) may differ in the last bit of `tgamma`, `lgamma`, the Bessel functions and the like. Where a library lacks one it is made of what it has (`exp10` is `pow(10, x)` on Windows, `drem` is `remainder`, `significand` is `frexp`'s mantissa times 2). `drem` is the IEEE remainder (the quotient rounded to even); `rint` and `nearbyint` round half to even; `fmin` and `fmax` ignore a NaN; `nexttoward` is `nextafter`. Functions that give two results are two functions: `frexp_mantissa(x)` (0.5 to 1 in size, or `x` itself for 0, NaN and infinity) with `frexp_exponent(x)` (an integer; 0 for those), `modf_fraction(x)` with `modf_integer(x)` (both have the sign of `x`), and `lgamma(x)` with `lgamma_sign(x)` (1 or -1, the sign of the gamma function, as `lgamma_r` gives it) |
| `wrapping_add(a, b)`, `wrapping_sub(a, b)`, `wrapping_mul(a, b)` | two's-complement arithmetic that wraps at 64 bits (the operators `+ - *` fail the request on overflow); for hashes and generators |
| `x >>> n` | a right shift that fills with zeros (`x >> n` fills with the sign bit), so a negative `x` becomes a large positive number unless `n` is 0; `n` must be 0 to 63 (a count outside that fails the request unless an interval proves it in range) |
| `x as TYPE` | a conversion that keeps the low bits (DESIGN.md, Conversions) |
| `add_years(t, n)` | a time `n` calendar years later (or earlier), the same day and time of day; February 29 becomes February 28 where the year has none |
| `all_word(t)` | whether every character of `t` is a word character (letters, marks, numbers, connector punctuation, as Ruby 3.4's `\p{Word}`) |
| `text_from(bytes, from, count)` | bytes of a state array of `u8` (plain state or an item's) as text copied into the request's text area, range checked |
| `html_text(x);` | in a markup function (`-> html`), writes `x` escaped, as `{x}` does inside an element |
| `stat("committed_kb")`, `stat("live_kb")`, `stat("reserved_kb")` | memory figures of this program, in KB (committed, live, reserved) |
| `worker_index()`, `worker_count()`, `worker_count("kind")` | in a system of workers, which worker this is (0 up), how many workers there are of its kind, and of a named kind; outside a system 0 and 1 |

## Functions of a type

A function whose first parameter is `self: Type` belongs to that type: `fn hurt(self: Player, n: i64) { ... }` declares `hurt` for `Player`, and `p.hurt(3)` calls it. The same name may be declared for any number of types and beside a
function of no type. `self` is an item, an integer (`i64`, or any narrower integer type), a float (`f64`), a `string` or a `bool`, or a plain struct (below); not a nullable value. A collection operation's name (`add`, `remove`, `clear`,
`count`, `sort` ...) may be used too: the receiver's type decides, a function of its type if it has one, the collection operation otherwise (DESIGN.md, Functions of a type).

A function can take a plain struct (a struct that is a field of the state, also nested): `fn move_by(p: write Pos, dx: i64) { p.x += dx; }` is called `move_by(world.origin, 2)`, and `fn len2(self: Pos) -> i64` is called `world.hero.pos.len2()`. The parameter is a view of the struct where it lives, not a copy. A plain `p: Pos` is read-only (the function cannot change it, nor pass it to a `write` parameter); `p: write Pos` may change the caller's struct, `s: write string<16>` may assign or append to a text field of the state or of an item (a literal is not a place), and `n: write i64` (also the other integer types, `f64`, `bool`) reads and assigns a number or bool place the caller names: a `var` local, a field of the state or of an item, an element of an array (`bump(g.count)`, `bump(x)`, `bump(arr[i])`, `bump(item.hits)`; a literal, a `let` or a computed value is an error). The store is a direct assignment to that place (range and type checks, `logged` undo, read-only check), and two `write` arguments naming the same place both act on it. A recursive function cannot take one yet. Reads see the state and writes through a `write` parameter change the state, with every range, `logged` rule and read-only check of a write written with the full path. A struct that is also an item type takes either a plain struct or an item (the argument decides). A plain struct cannot be a nullable parameter (DESIGN.md, Struct parameters). A function may return a struct: `fn plus(a: V, b: V) -> V { ... }`, called only as the whole right side of an assignment, `let` or `var` (`world.pos = plus(a, b);` writes the result straight into `world.pos`; `let t = plus(a, b);` makes `t` name the new place); a struct result used as an argument or receiver (`scaled(plus(a, b), 2)`) is an error: name the middle. Any function whose first parameter has a type can be called on it, `a.plus(b)` for `plus(a, b)`, and a function declared for a type either way, `norm1(p)` for `p.norm1()`. A call written with a receiver resolves its `write` places the same way: `g.count.bump()` and `x.add_to(5)` for `fn bump(self: write i64)` and `fn add_to(self: write i64, k: i64)` (the receiver and any other `write` argument are places; a `let`, a literal or a computed value as the receiver of a `write self` method is an error); a local `var` that any method of that name takes as a scalar `write` parameter counts as assigned by the call.

**Struct values.** A struct local is a second name for the place it is bound to (a view): `let c = world.pos;` names it, `let c = Pos { ..world.pos };` is a copy of its own (one move into the scratch area). A new struct is built by a literal: `var v = Vec3 { x: 1.0, y: 0.0, z: 0.0 };`, `let z = Vec3 {};` (all zero), `Vec3 { ..base, y: 5.0 }` (a copy of `base` with `y` changed). A literal names its fields, in any order, and gives every one (except `{}` and the `..base` form); it is the whole value of `let`, `var` or `=`.
`v = other;` and `world.pos = v;` copy whole structs (an assignment copies already); `v.x += 1.0;` writes a field of a `var` local. The copy holds numbers, nested structs, fixed arrays and sized text (a range-declared field keeps its range), at most 256 bytes, no collection or stored id; reads and logging treat a copy out of the state as a read and a copy into it as the writes it is. A local passes to a function that takes the struct, and a `write` parameter's writes change the local.
Not yet: returning a struct from a recursive function, comparing, answering with one, a local inside a recursive function (each says so; "Struct values" in DESIGN.md and docs/design/struct-values.md).

## Byte vectors

`u8x16`, `u8x32` and `u8x64` hold 16, 32 or 64 bytes ("lanes") and work on all of them at once, for scanning text fast (docs/design/vectors.md). They live in locals, parameters and results; a field of the state cannot hold one yet.

| form | what it is |
|---|---|
| `u8x32(b)` | every lane `b` (0 to 255) |
| `u8x16(b0, ..., b15)` | a table of 16 constants, for `lookup` |
| `t.load_u8x32(i)`, `t.load_u8x16(i)`, `t.load_u8x64(i)` | bytes `i` to `i + 31` (15, 63) of text `t`; a lane before the start or past the end is 0 |
| `a & b`, `\|`, `^`, `+`, `-` | lane by lane (`+`, `-` wrap around 256); an integer on one side is that byte in every lane |
| `a == b`, `!=`, `<`, `<=`, `>`, `>=` | lane by lane, unsigned: 255 where true, 0 where false |
| `v >> k` | every lane shifted right by `k` (0 to 7) |
| `v.mask()` | an integer whose bit k is the top bit of lane k: after a compare, which lanes were true (a `u8x64` uses all 64 bits) |
| `v.lane(k)` | lane `k` as an integer 0 to 255 |
| `table.lookup(idx)` | each lane `table[idx & 15]`, or 0 where `idx` is 128 or more (x86's `pshufb`); `table` is a `u8x16` |
| `x.popcount()`, `x.trailing_zeros()`, `x.leading_zeros()` | of an integer's 64 bits (64 zeros for 0) |
| `x.prefix_xor()` | bit k is the xor of bits 0 to k: in a mask of quotes, the bytes inside quoted text |

```
let quotes = (t.load_u8x64(i) == 34).mask();   // which of the 64 bytes are `"`
n += quotes.popcount();
```

A lane index, shift count or byte outside its range is a compile error when it is a constant and fails the request otherwise. `mito build --cpu x86-64-v3` (or `native`) uses AVX2; the default build runs on any x86-64 and gives the same answers. TinyCC builds give the same answers too, more slowly.

## Const groups

`const Limits { MAX_HP: i64 = 100; MAX_NAME = 16; DOUBLE: i64 = Limits.MAX_HP * 2; }` names compile-time constants, used as `Limits.MAX_HP`. The type is optional for integers (a value that does not fit the type is an error); a float needs one (`const Tune { GRAVITY: f64 = 9.8; }`). A value is a number, an earlier constant of any group, and `- + * / % << >> & | ^ ( )` of them, folded when read; overflow is an error naming the constant. A constant is usable in code (also as a `match` arm), in a field's `in lo..hi`, and in a size (`string<Limits.MAX_NAME>`, `u8[Limits.MAX_NAME]`, `pool<Item, Limits.N>`), not yet in an endpoint input's range (`DESIGN.md`, Const groups). An endpoint input's range may use them: `fn get(n: i64 in 0..Limits.MAX_HP)` (either end, with an optional minus sign).

## Generic structs

`struct Stack<T, N: count> { items: T[N]; len: i64 in 0..N; }` declares a struct with parameters: `T` is a type, `N: count` a whole-number literal of at least 1; after the colon a constraint (`struct`, `number`, `int`, `text`) limits a type; `key: field of T` names an integer field of the struct `T` (`Sorted<Entry, 8, score>`), read as `self.items[i].key` and typed `T.key`.
`undo: Stack<i64, 64>;` and `pool<Stack<string<12>, 8>, 4>` use it; each distinct use is its own ordinary struct (`Stack<i64, 64>` in messages), with its own storage and ranges. A function of a generic struct names the parameters in its receiver:
`fn push(self: write Stack<T, N>, x: T) { ... }` is called `game.undo.push(3)`, `T` and `N` taken from the receiver's type. A function is copied only for the instances a call names, so `fn pop(self: write Stack<T, N>) -> T` works for `Stack<i64, 8>` while a `Stack<string<12>, 8>` nobody pops exists; an error in a copy names the instance and is reported at the template's line.
Without `pub`, a function of a generic struct is private to the file it is written in. At most 1000 instances, nested at most 64 deep.
Not yet: `table<...>` fields, constant or computed counts, `pub` fields, generic functions without a receiver (DESIGN.md, Generics).

## Entry points

`@get("/p")`, `@post`, `@put`, `@patch` and `@delete` are endpoints (a function with an HTTP route and typed inputs; `@get` and `@delete` read their inputs from the query, the others from the body, a path
`{param}`, `from header(...)` or `from cookie(...)`). `@socket`, `@socket_message` and `@socket_close` handle WebSockets, `@every(ms)` runs on a clock, `@start` once when the program starts, and
`@main` is a command-line program's one function. `@frame` and `@shader` are a game's: `@frame` is called every frame, `@shader fn name() -> Response<text>` gives one shader's source. A game's frame answers with a line for each pass: `scene@0.25 px=1 pz=2` draws the shader `scene` with those uniforms into an offscreen image a quarter of the window's size, and a later line, `paint`, draws on the window and reads that image as `uImage` (DESIGN.md, Games). A scene shader may declare `layout(location = 0) out vec4 color;` and `layout(location = 1) out vec4 aux;`: it then draws two pictures at once, and the window pass reads the second as `uniform sampler2D uImage1`. A program has the entry points of its platform only. A command-line program chooses its exit code with `return exit(n, body)` (the body on standard output, exit code `n`) or `return exit_error(n, body)` (the body, exactly as written, on standard error), `n` a literal from 0 to 255; they exist only in `@main`. Without them the exit code is 0, and an answer of status 400 or more (`status(404, ...)`, `fail 422 "..."`, a failed check) goes to standard error with exit code 1, as before. (Inside they are answers of status 1000 + n and 1256 + n, a range no HTTP status uses.) A program that declares an input `from args` receives every command-line argument as written, each followed by a 0 byte (an argument cannot contain one), and the runtime then binds no flags: every argument, `-x` and `--name` included, is a plain one (the first 32 are also `from arg(0)` to `arg(31)`), so the program parses its own options. `args: utf8<1000> from args` keeps the arguments up to its size.

An input `from env` (`env: utf8<100000> from env`) receives the process environment (jq's `$ENV`): every variable as `NAME=value`, each followed by a 0 byte (a value cannot contain one), in the order the system lists them, as UTF-8 (Windows' hidden entries whose names start with `=` are left out). It is bound before main runs, like `from args`, and is cut off as a failed input (413) when the program's declared size is smaller than the environment (the runtime itself holds up to 4 MiB; more exits 2). `env("NAME")` is still there for one variable, the text or `null` (on Windows its bytes are in the ANSI code page of the C library, not UTF-8: use `from env` for non-ASCII values).

A command-line program's system access (`@main` and the functions it calls; a server, a game or a test program that names one of them is a compile-time error, and `@start` fails at run time):

| Built-in | Does |
| --- | --- |
| `print(text)` | writes the text to standard output as it is (no line break added) while the program runs, and returns nothing. Any text works: a literal, a state field, a window of one, built text, an input. The runtime keeps one fixed 64 KiB buffer (no allocation): bytes go out when it fills, on `flush()`, when the program ends, before `stdin_text` waits for input, and before anything is written to standard error (`eprint`, an error answer), so output keeps its order and appears while a long run goes on (a terminal and a pipe alike). A text of 64 KiB or more is written straight from where it lives, never copied. The answer's body (`ok(...)`, `exit(n, body)`) is written after everything printed. A program prints a stream of results by building each in a small text field, `print`ing the used part and clearing the field, so it holds none of its output in memory. If the reader goes away (`prog \| head -1`) the program stops quietly: on Linux the kernel's SIGPIPE ends it (shell status 141) unless the parent ignores that signal, in which case it exits with code 2; on Windows it exits with code 2. Any other write error exits with code 2 and `error: cannot write to standard output` on standard error. Bytes are written unchanged (no `\r\n` translation, 0 bytes and bytes above 127 pass) |
| `flush()` | writes the buffered output now (for a result that must be seen before the program waits on something else, such as a long computation; reading stdin and `eprint` flush by themselves) |
| `eprint(text)` | writes the text to standard error at once, exactly as it is (no line break added), while the program goes on, so lines come out in the order they are written, ahead of anything the answer prints. `log(...)` is the debugging aid (it adds a prefix); `eprint` is for output a program is meant to write |
| `stdin_text(max)` | the text on standard input, read to the end when first asked for (not before main runs, as an input `from stdin` is), so a program that looks at its arguments first can decide not to wait for stdin (`jx -n 1`, `jx --help`). `max` is the most bytes allowed (an integer; a literal gives the result its bound): more fails the request with 413 (exit code 1), a text area that cannot hold it with 507. It is read straight into the request's text area in growing steps, as `from stdin` is (no copy), and held once: a second call, or one in a program that also has an input `from stdin`, gives the same text. The text stays until the program ends (a loop or a function return does not cut it away) |
| `stdin_next(max)`, `stdin_size()` | standard input in pieces, for input of any size in fixed memory: `stdin_next(max)` reads the next bytes, up to max (fewer only at the end, `""` after it). The piece is not kept: read it in a function that returns a number and its bytes are given back when the function returns, so a loop `while step() == 1 { }` reads gigabytes in the memory of one piece (keep what must outlive a piece in a state field). `stdin_size()` is the number of bytes left when standard input is a file that `stdin_text` maps (Linux), else -1 (a pipe, a terminal; Windows): a program can take the whole file at no cost when it can, and pieces otherwise. Use `stdin_text` or `stdin_next`, not both. |
| `read_file(path, max)` | the bytes of the file named by `path` (a text of 1 to 4095 bytes with no 0 byte), or `null` when it does not exist, is a directory or cannot be read (`or(read_file(p, n), "")`, `exists(t)`). Like stdin it is read into the end of the text area, takes that much of it until the program ends, and is not copied; more than `max` bytes fails the request with 413. Each call reads again (the file is not cached). The bytes are as they are: no UTF-8 check, no line-ending change |
| `file_exists(path)` | `true` when `path` is a file that can be opened for reading (a directory is not) |

Memory: nothing is allocated beyond the program's declared areas. On Linux a regular file (`read_file`, or `stdin_text` with `< file`) is mapped into the request text area instead of copied, so even a large one takes no time to read (private: a write stays in the program; a pipe is read as before). Both texts live in the request text area (at most 4 GiB - 1 for a command-line program), which holds every text a request builds, so a program that reads several files adds their sizes, and the loop step budget grows by 64 steps per byte read, as it does for `from stdin`. A `path` is passed to the system as bytes (on Windows as the ANSI path the C library gets).

A game's `@frame` function takes its inputs from the window: `dt: f64 from time` (seconds since the last frame), `w: bool from key("w")` (whether a key is down; a letter, a digit, `space`, `up`, `down`, `left`, `right`, `shift` or `escape`) and `look: f64 from mouse("dx")` (`dx` or `dy`, the pointer's movement since the last frame; reading it captures the pointer).

## Library modules

A module is a `.mito` file in `lib/`, used with an `instance` declaration (DESIGN.md, Modules). The libraries:

| Module | What it is |
| --- | --- |
| `sorted<T, N, key>` | entries kept in order of a key |
| `btree<T, N, key>` | the `sorted` interface built as a B+ tree for speed: items of `T` kept in order of `key`, equal keys in the order added |
| `ordmap<N>` | an ordered map from integer keys to integer values |
| `rowmap<N, W>` | an `ordmap` with a row of `W` numbers per key (`put(key, col, value)`, `get_or`, `add_to`, `range_sum`) |
| `intmap<N>` | a hash map from `i64` keys to `i64` values, up to `N` entries; removing an entry frees its slot at once; putting a new key into a full map is an error (507) |
| `strmap<N>` | a hash map from string keys (up to 64 bytes) to `i64` values, up to `N` entries, the same rules |
| `bag<T, N>` | the smallest module, for tests |
| `queue<T, N>` | a first-in first-out queue of up to `N` struct items: `push()` returns the new item to fill in, `pop()`, `peek()`, `count()`, `clear()`; pushing when full is an error (507), popping or peeking when empty a 404 |
| `ring<T, N>` | a ring buffer of the last `N` struct items: `push()` returns the new newest item (reusing the oldest slot when full), `get(age)` reads from the newest (0), `count()`, `clear()`; reading past the items held is a 404 |
| `set<N>` | a hash set of up to `N` `i64` keys: `add`, `has`, `remove`, `count`, `clear`; adding a new key when full is an error (507) |
| `heap<N>` | a binary min-heap priority queue of up to `N` entries of `i64` priority and `i64` payload: `push(priority, payload)`, `pop_min()`, `peek()`, `peek_priority()`, `count()`; full is 507, empty is 404 |
| `bitset<N>` | `N` bits: `set`, `unset`, `flip`, `test`, `count`, `clear_all`; an index outside 0 to N - 1 is a 400 |
| `grid<W, H>` | a `W` by `H` grid of `i64` cells: `get(x, y)`, `set(x, y, value)`, `fill(value)`, `in_bounds(x, y)`; a position outside the grid is a 400 |

## Standard library

Plain library files, embedded in the compiler: `use "std/math.mito";` (a line of its own, from any program) puts the file's text there. A `use` path starting with `std/` names one of these files; any other path is looked up beside the program. An unknown `std/` name is an error listing the known ones. Their functions are functions of a type (`x.clamp(0.0, 1.0)`; the receiver's type picks the function), so the names do not clash with yours. Floats follow IEEE: nothing fails, NaN and infinity come out of the arithmetic (in JSON they are `null`).

**`std/math.mito`**

| Function | What it does |
| --- | --- |
| `Math.PI`, `Math.TAU`, `Math.E`, `Math.SQRT2` | float constants (a const group) |
| `x.clamp(lo, hi)` | `x` limited to `lo..hi`; floats and integers |
| `x.saturate()` | `x` limited to 0..1 |
| `x.sign()` | -1, 0 or 1 (a float for a float, an integer for an integer); NaN gives 0 |
| `x.fract()` | `x - floor(x)`, in 0 up to 1 (negative `x` too) |
| `a.lerp(b, t)` | `a + (b - a) * t`, not clamped |
| `a.inverse_lerp(b, v)` | the `t` for which `a.lerp(b, t) == v` (infinity or NaN when `a == b`) |
| `v.remap(in_lo, in_hi, out_lo, out_hi)` | `v` moved from one range to another, not clamped |
| `x.smoothstep(edge0, edge1)` | 0 below `edge0`, 1 above `edge1`, `3t^2 - 2t^3` between |
| `x.wrap(lo, hi)` | `x` brought into `lo..hi` (`hi` excluded) by whole widths |
| `x.to_radians()`, `x.to_degrees()` | angle units |
| `a.angle_diff(b)` | the shortest signed turn from angle `a` to angle `b`, in (-PI, PI] |
| `t.ease_in_quad()`, `ease_out_quad()`, `ease_in_out_quad()`, `ease_in_cubic()`, `ease_out_cubic()`, `ease_in_out_cubic()` | easing curves from 0 to 1 over `t` in 0..1 (`t` is limited to it) |
| `n.gcd(m)` | the greatest common divisor, never negative (`gcd(0, 0)` is 0) |
| `n.isqrt()` | the largest `r` with `r * r <= n`; a negative `n` is a 400 |
| `n.ipow(e)` | `n` to the power `e`; a negative `e` is a 400, a result that does not fit fails as the operators do (500) |

**`std/random.mito`**: a deterministic generator for a struct the program declares, `struct Rng { state: i64; }`, kept in its state (`game.rng.next()`). It is xorshift64* with wrapping arithmetic, so a seed gives the same stream on every platform; not for secrets.

| Function | What it does |
| --- | --- |
| `r.seed(s)` | starts the stream from `s` (an unseeded generator behaves as seed 0) |
| `r.next()` | the next 64-bit value, any `i64` |
| `r.range(lo, hi)` | a whole number from `lo` to `hi`, both included, unbiased (it draws again when a value falls in the short last block); `hi < lo` is a 400 |
| `r.unit()` | a float from 0 up to but not including 1 (53 random bits) |
| `r.chance(p)` | true with probability `p` |
| `hash2(x, y, seed)` | a 64-bit hash of a point and a seed, for value noise |
| `x.mix64()`, `x.shr_logical(n)` | the splitmix64 finalizer; a right shift filling with zeros (1 to 63) |

**`std/vec.mito`**: `Vec2 { x, y }` and `Vec3 { x, y, z }`, plain structs the program nests in its state (`struct Player { pos: Vec3; vel: Vec3; }`). Every function takes them as views and changes the receiver in place (`world.player.pos.plus(world.player.vel)`); a function that would return a vector writes into its receiver (`out.cross_to(a, b)`, where `out` may be `a` or `b`). `add`, `sub` and `copy_from` are collection operations, so the names are `plus`, `minus` and `assign`.

| Function | What it does |
| --- | --- |
| `v.set(x, y[, z])`, `v.assign(o)` | set the components; copy another vector |
| `v.plus(o)`, `v.minus(o)`, `v.scale(k)`, `v.add_scaled(o, k)`, `v.negate()` | in place: `v += o`, `v -= o`, `v *= k`, `v += o * k`, `v = -v` |
| `v.dot(o)`, `v.length_squared()`, `v.length()`, `v.distance(o)` | numbers |
| `v.normalize()` | to length 1, in place; a zero vector stays zero |
| `v.lerp_to(a, b, t)` | `v = a + (b - a) * t` |
| `v.reflect_to(w, n)` | `v = w - 2 (w . n) n` for a unit `n` |
| `v.project_on(o)` | `v` replaced by its projection on `o` (zero when `o` is zero) |
| `v.cross_to(a, b)` (Vec3) | `v = a x b` |
| `v.rotate(radians)`, `v.perp()` (Vec2) | turn counterclockwise by an angle, or a quarter turn: `(x, y)` becomes `(-y, x)` |

## Examples

| Example | Platform | What it shows |
| --- | --- | --- |
| `examples/scoreboard` | web | the smallest program: state, endpoints, tests |
| `examples/chat` | web | sessions, rooms, typing, a request-rate limit |
| `examples/chat-sharded` | web (a system) | workers on several threads, forwarding between them |
| `examples/todomvc` | web | server-rendered pages, tables in SQLite, the answer cache (53 browser checks) |
| `examples/notes` | web | a multi-file app on tables: accounts with bcrypt, per-user notes, search and tags |
| `examples/jx` | cli | a small jq in three files: positions in the input text, no tree, no allocation |
| `examples/regex` | web | regular expressions as generated code: `tools/regexgen` turns `patterns.rx` into plain functions (a state table, captures as windows), used by endpoints and tests |
| `examples/world` | game | an open world to walk through, painted in broad brush strokes by one fragment shader from a seed: terrain, lakes, sky, sun, fog |
