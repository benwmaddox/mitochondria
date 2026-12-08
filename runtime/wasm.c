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

/* clang calls this for a 64-bit multiply's overflow test when it optimises for size (-Os, -Oz); -nostdlib leaves it out */
__int128 __multi3(__int128 a, __int128 b) {
    unsigned __int128 x = (unsigned __int128)a, y = (unsigned __int128)b;
    u64 a0 = (u64)x, a1 = (u64)(x >> 64), b0 = (u64)y, b1 = (u64)(y >> 64);
    u64 l0 = a0 & 0xffffffffu, l1 = a0 >> 32, m0 = b0 & 0xffffffffu, m1 = b0 >> 32;
    u64 p00 = l0 * m0, p01 = l0 * m1, p10 = l1 * m0, p11 = l1 * m1;
    u64 mid = (p00 >> 32) + (p01 & 0xffffffffu) + (p10 & 0xffffffffu);
    u64 lo = (mid << 32) | (p00 & 0xffffffffu);
    u64 hi = p11 + (p01 >> 32) + (p10 >> 32) + (mid >> 32) + a0 * b1 + a1 * b0;
    return (__int128)(((unsigned __int128)hi << 64) | lo);
}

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
/* `field += a + b` and `field = ...` on a text field of the state: texts and integers (written in decimal), nothing else */
/* a build for size (-Os, -Oz, or `--cflag -DMITO_WASM_SMALL` with another level) keeps the helpers below small and out of line */
#if defined(__OPTIMIZE_SIZE__) || defined(MITO_WASM_SMALL)
#define WASM_SMALL 1
#define WASM_HOT
#else
#define WASM_HOT __attribute__((always_inline)) /* inlined at each use, where the field and its size are constants */
#endif
WASM_HOT static inline int h_str_set(Ctx *c, int kind, u64 len_at, u64 bytes_at, u64 cap, int clear, const Val *v, u32 nv) {
    (void)c; (void)kind;
    u32 cur = clear ? 0 : *(u32 *)(wasm_state + len_at);
    for (u32 i = 0; i < nv; i++) {
        const u8 *p; u32 n;
#ifdef WASM_SMALL
        u8 d[24];
#endif
        if (v[i].tag == 4) { p = wasm_text + v[i].a; n = v[i].b; }
#ifdef WASM_SMALL
        else if (v[i].tag == 1) {
            int k = 24;
            u64 x = v[i].i < 0 ? (u64)0 - (u64)v[i].i : (u64)v[i].i;
            do { d[--k] = (u8)('0' + x % 10); x /= 10; } while (x);
            if (v[i].i < 0) d[--k] = '-';
            p = d + k; n = (u32)(24 - k);
        }
#else
        else if (v[i].tag == 1) {
            /* an integer, for speed: its digits counted first, then written from the last straight into the field, two at a
               time from a table of 00 to 99. Below 2^32 a divide by 100 is a multiply; a 64-bit one is a real divide in Wasm */
            static const u8 two[200] = "00010203040506070809101112131415161718192021222324252627282930313233343536373839404142434445464748495051525354555657585960616263646566676869707172737475767778798081828384858687888990919293949596979899";
            u64 x = v[i].i < 0 ? (u64)0 - (u64)v[i].i : (u64)v[i].i;
            u32 neg = v[i].i < 0, nd = 1;
            for (u64 t = 10; nd < 20 && x >= t; t *= 10) nd++;
            n = neg + nd;
            if (n > cap - cur) __builtin_trap();
            u8 *to = wasm_state + bytes_at + cur + n;
            while (x > 0xffffffffu) { u32 r = (u32)(x % 100); x /= 100; to -= 2; to[0] = two[2 * r]; to[1] = two[2 * r + 1]; }
            u32 y = (u32)x;
            while (y >= 100) { u32 q = y / 100, r = y - q * 100; to -= 2; to[0] = two[2 * r]; to[1] = two[2 * r + 1]; y = q; }
            if (y >= 10) { to -= 2; to[0] = two[2 * y]; to[1] = two[2 * y + 1]; } else *--to = (u8)('0' + y);
            if (neg) *--to = '-';
            cur += n;
            continue;
        }
#endif
        else if (v[i].tag == 0) continue;
        else __builtin_trap();
        if (n > cap - cur) __builtin_trap();
        __builtin_memcpy(wasm_state + bytes_at + cur, p, n);
        cur += n;
    }
    *(u32 *)(wasm_state + len_at) = cur;
    return 0;
}
static int h_out(Ctx *c, const char *p, u32 n) { (void)c; return wasm_put((const u8 *)p, n); }
static int h_raw_txt(Ctx *c, const Txt *t) { (void)c; return wasm_put(wasm_text + t->off, t->len); }
static int h_raw_at(Ctx *c, u64 at, u32 n) { (void)c; return wasm_put(wasm_state + at, n); }
/* an answer has no headers here: its content type and ETag go nowhere */
static int h_answer(Ctx *c, u32 kind) { (void)c; (void)kind; return 0; }
static int h_etag(Ctx *c, const char *tag, u32 n, int *nm) { (void)c; (void)tag; (void)n; *nm = 0; return 0; }
