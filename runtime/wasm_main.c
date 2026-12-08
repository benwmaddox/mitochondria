
/* ---- the exports of `mito build --wasm` (runtime/wasm.c has the helpers; this part follows the endpoint it calls) ---- */
WASM_EXPORT(input_ptr) u32 mito_wasm_input_ptr(void) { return (u32)(__SIZE_TYPE__)(wasm_text + MITO_LITS_LEN); }
WASM_EXPORT(input_bytes_cap) u32 mito_wasm_input_cap(void) { return MITO_WASM_INPUT; }
WASM_EXPORT(output_bytes_cap) u32 mito_wasm_output_cap(void) { return MITO_WASM_OUTPUT; }

WASM_EXPORT(render) u64 mito_wasm_render(u32 n) {
    if (n > MITO_WASM_INPUT) __builtin_trap();
    /* each run starts from a fresh program: its literals in place, its state zero (the input is already after the literals) */
    if (MITO_LITS_LEN) __builtin_memcpy(wasm_text, mito_lits, MITO_LITS_LEN);
    /* the plain state but large text fields' bytes (only their lengths): see cgen's wasm_zero_ranges */
    for (u32 z = 0; z < MITO_WASM_ZEROS; z++) __builtin_memset(wasm_state + mito_wasm_zero[2 * z], 0, mito_wasm_zero[2 * z + 1]);
    wasm_input_len = n;
    wasm_out_len = 0;
    Ctx ctx = { wasm_state, 0, 0, 0, 0, 0, wasm_text, 0, MITO_WASM_STEPS };
    int st = mito_eps[0](&ctx);
    if (st != 0 && st != 200) __builtin_trap();
    return (u64)wasm_out_len | (u64)(u32)(__SIZE_TYPE__)wasm_out << 32;
}
