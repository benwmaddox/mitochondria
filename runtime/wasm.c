/* ---- the WebAssembly driver (runtime/wasm.c): `mito build --wasm` ----
   A command-line program whose one input is `from stdin`, as a module with no imports and a fixed memory. It takes the place of the
   C runtime and the operating system's part: only the helpers below exist, so a program that needs another one does not link.
   The interface:
     input_ptr()         where the caller writes the input (in the text area, after the program's literals: never copied)
     input_bytes_cap()   the input's declared size
     output_bytes_cap()  the answer's size (`--wasm-output`)
     render(n)           runs `@main` on the first n bytes: the answer's length in the low 32 bits, its address in the high 32
   A run that fails (a check, `fail`, an answer that does not fit, a status other than success) traps: there is no answer to give. */

#define WASM_EXPORT(name) __attribute__((export_name(#name)))

static u8 wasm_state[MITO_WASM_STATE];
static u8 wasm_text[MITO_LITS_LEN + MITO_WASM_INPUT + 1];
static u8 wasm_out[MITO_WASM_OUTPUT];
static u32 wasm_out_len, wasm_input_len;

static int h_fail(Ctx *c, int code, const char *p, u32 n) { (void)c; (void)code; (void)p; (void)n; __builtin_trap(); }

static int h_input(Ctx *c, int src, const char *name, u32 nn, int kind, i64 lo, i64 hi, Val *out) {
    (void)c; (void)src; (void)name; (void)nn;
    if ((i64)wasm_input_len < lo || (i64)wasm_input_len > hi) __builtin_trap();
    if (kind == 7) for (u32 i = 0; i < wasm_input_len; i++) if (wasm_text[MITO_LITS_LEN + i] > 127) __builtin_trap(); /* ascii<N> */
    Val v = { 4, MITO_LITS_LEN, wasm_input_len, 0, 0 };
    *out = v;
    return 0;
}

static int wasm_put(const u8 *p, u32 n) {
    if (n > MITO_WASM_OUTPUT - wasm_out_len) __builtin_trap();
    __builtin_memcpy(wasm_out + wasm_out_len, p, n);
    wasm_out_len += n;
    return 0;
}
static int h_out(Ctx *c, const char *p, u32 n) { (void)c; return wasm_put((const u8 *)p, n); }
static int h_raw_txt(Ctx *c, const Txt *t) { (void)c; return wasm_put(wasm_text + t->off, t->len); }
static int h_raw_at(Ctx *c, u64 at, u32 n) { (void)c; return wasm_put(wasm_state + at, n); }
/* an answer has no headers here: its content type and ETag go nowhere */
static int h_answer(Ctx *c, u32 kind) { (void)c; (void)kind; return 0; }
static int h_etag(Ctx *c, const char *tag, u32 n, int *nm) { (void)c; (void)tag; (void)n; *nm = 0; return 0; }
