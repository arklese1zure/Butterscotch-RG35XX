/* GML built-ins newer games call that this runner didn't have yet, taken from the UFO 50 RG35XX port's runtime
 * (UFO50-RG35XX-Port/runtime/src/ufo50/compat.inc and vm_builtins.c, AGPL-3.0; most of them come from
 * ButterscotchRunner/Butterscotch 342371d). Without them UFO 50 (GameMaker 2024) shows "DATA STRUCTURE NOT FOUND"
 * instead of its texts. Included by vm_builtins.c to reuse its private helpers; registered by
 * VMBuiltins_registerCompat(). */

/** struct_get(struct, name): a struct's variable by name, undefined if it has none. */
static RValue builtin_compat_struct_get(VMContext* ctx, RValue* args, int32_t count) {
    if (count < 2 || args[0].type != RVALUE_STRUCT || !args[0].structInst) return RValue_makeUndefined();
    char* name = RValue_toString(args[1], ctx->dataWin);
    RValue out = RValue_makeIndependent(VM_structGetVariableByVarName(ctx, args[0].structInst, name, -1));
    free(name);
    return out;
}

/** array_last(array): the last element, undefined for an empty array. */
static RValue builtin_compat_array_last(VMContext* ctx, RValue* args, int32_t count) {
    (void) ctx;
    if (count < 1 || args[0].type != RVALUE_ARRAY || !args[0].array) return RValue_makeUndefined();
    int32_t length = GMLArray_length1D(args[0].array);
    return length ? RValue_makeIndependent(GMLArray_get(args[0].array, length - 1)) : RValue_makeUndefined();
}

/** array_shift(array): removes and returns the first element (GameMaker 2.3+ arrays). */
static RValue builtin_compat_array_shift(VMContext* ctx, RValue* args, int32_t count) {
    (void) ctx;
    if (count < 1 || args[0].type != RVALUE_ARRAY || !args[0].array || args[0].array->type != GML_MODERN_ARRAY)
        return RValue_makeUndefined();
    GMLArray* a = args[0].array;
    int32_t length = a->modern.length;
    if (!length) return RValue_makeUndefined();
    RValue out = a->modern.data[0];
    memmove(a->modern.data, a->modern.data + 1, (size_t)(length - 1) * sizeof(RValue));
    a->modern.data[--a->modern.length] = RValue_makeUndefined();
    return out;
}

/** array_shuffle(array): a shuffled copy, with the game's random generator. */
static RValue builtin_compat_array_shuffle(VMContext* ctx, RValue* args, int32_t count) {
    if (count < 1 || args[0].type != RVALUE_ARRAY || !args[0].array) return RValue_makeUndefined();
    GMLArray* a = GMLArray_clone(args[0].array, nullptr);
    for (int32_t i = GMLArray_length1D(a) - 1; i > 0; --i) {
        int32_t j = (int32_t)(Random_nextUInt32(&ctx->runner->random) % (uint32_t)(i + 1));
        RValue temp = *GMLArray_slot(a, i);
        *GMLArray_slot(a, i) = *GMLArray_slot(a, j);
        *GMLArray_slot(a, j) = temp;
    }
    return RValue_makeArray(a);
}

/** ds_grid_clear(grid, value): every cell set to value. */
static RValue builtin_compat_ds_grid_clear(VMContext* ctx, RValue* args, int32_t count) {
    if (count < 2) return RValue_makeUndefined();
    DsGrid* grid = dsGridGet(ctx->runner, RValue_toInt32(args[0]));
    if (!grid) return RValue_makeUndefined();
    for (int32_t i = 0; i < grid->width * grid->height; i++) {
        RValue next = RValue_makeIndependent(args[1]);
        RValue_free(&grid->items[i]);
        grid->items[i] = next;
    }
    return RValue_makeUndefined();
}

/** ds_grid_set_region(grid, x1, y1, x2, y2, value): the cells of a clamped, inclusive region set to value. */
static RValue builtin_compat_ds_grid_set_region(VMContext* ctx, RValue* args, int32_t count) {
    if (count < 6) return RValue_makeUndefined();
    DsGrid* grid = dsGridGet(ctx->runner, RValue_toInt32(args[0]));
    if (!grid) return RValue_makeUndefined();
    int x1 = RValue_toInt32(args[1]), y1 = RValue_toInt32(args[2]), x2 = RValue_toInt32(args[3]), y2 = RValue_toInt32(args[4]);
    if (x1 > x2) { int t = x1; x1 = x2; x2 = t; }
    if (y1 > y2) { int t = y1; y1 = y2; y2 = t; }
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 >= grid->width) x2 = grid->width - 1;
    if (y2 >= grid->height) y2 = grid->height - 1;
    for (int y = y1; y <= y2; y++) {
        for (int x = x1; x <= x2; x++) {
            RValue* slot = &grid->items[y * grid->width + x];
            RValue next = RValue_makeIndependent(args[5]);
            RValue_free(slot);
            *slot = next;
        }
    }
    return RValue_makeUndefined();
}

/** Whether two grid values are equal as GameMaker compares them in region searches (numbers by epsilon). */
static bool compatGridValuesEqual(RValue a, RValue b) {
    bool aNumeric = a.type == RVALUE_REAL || a.type == RVALUE_INT32 || a.type == RVALUE_BOOL || a.type == RVALUE_ASSETREF;
    bool bNumeric = b.type == RVALUE_REAL || b.type == RVALUE_INT32 || b.type == RVALUE_BOOL || b.type == RVALUE_ASSETREF;
#ifndef NO_RVALUE_INT64
    aNumeric |= a.type == RVALUE_INT64;
    bNumeric |= b.type == RVALUE_INT64;
#endif
    if (aNumeric && bNumeric) return GMLReal_fabs(RValue_toReal(a) - RValue_toReal(b)) < GML_MATH_EPSILON;
    if (a.type == RVALUE_STRING && b.type == RVALUE_STRING) return a.string && b.string && strcmp(a.string, b.string) == 0;
    return false;
}

/** Region search in GameMaker's order (inclusive, clamped, row by row): the x (axis 0) or y of the first match. */
static int compatGridFind(VMContext* ctx, RValue* args, int32_t count, int axis) {
    if (count < 6) return -1;
    DsGrid* grid = dsGridGet(ctx->runner, RValue_toInt32(args[0]));
    if (!grid || grid->width <= 0 || grid->height <= 0) return -1;
    int x1 = RValue_toInt32(args[1]), y1 = RValue_toInt32(args[2]);
    int x2 = RValue_toInt32(args[3]), y2 = RValue_toInt32(args[4]);
    if (x1 > x2) { int t = x1; x1 = x2; x2 = t; }
    if (y1 > y2) { int t = y1; y1 = y2; y2 = t; }
    x1 = x1 < 0 ? 0 : (x1 >= grid->width ? grid->width - 1 : x1);
    x2 = x2 < 0 ? 0 : (x2 >= grid->width ? grid->width - 1 : x2);
    y1 = y1 < 0 ? 0 : (y1 >= grid->height ? grid->height - 1 : y1);
    y2 = y2 < 0 ? 0 : (y2 >= grid->height ? grid->height - 1 : y2);
    for (int y = y1; y <= y2; y++)
        for (int x = x1; x <= x2; x++)
            if (compatGridValuesEqual(grid->items[y * grid->width + x], args[5])) return axis == 0 ? x : y;
    return -1;
}

/** ds_grid_value_x(grid, x1, y1, x2, y2, value). */
static RValue builtin_compat_ds_grid_value_x(VMContext* ctx, RValue* args, int32_t count) {
    return RValue_makeInt32(compatGridFind(ctx, args, count, 0));
}

/** ds_grid_value_y(grid, x1, y1, x2, y2, value). */
static RValue builtin_compat_ds_grid_value_y(VMContext* ctx, RValue* args, int32_t count) {
    return RValue_makeInt32(compatGridFind(ctx, args, count, 1));
}

/** ds_grid_value_exists(grid, x1, y1, x2, y2, value). */
static RValue builtin_compat_ds_grid_value_exists(VMContext* ctx, RValue* args, int32_t count) {
    return RValue_makeBool(compatGridFind(ctx, args, count, 0) >= 0);
}

/** string_trim(string): without leading and trailing white space. */
static RValue builtin_compat_string_trim(VMContext* ctx, RValue* args, int32_t count) {
    if (count < 1) return RValue_makeOwnedString(safeStrdup(""));
    char* text = RValue_toString(args[0], ctx->dataWin);
    size_t begin = 0, end = strlen(text);
    while (begin < end && isspace((unsigned char) text[begin])) begin++;
    while (end > begin && isspace((unsigned char) text[end - 1])) end--;
    memmove(text, text + begin, end - begin);
    text[end - begin] = 0;
    return RValue_makeOwnedString(text);
}

/** audio_group_unload(group): nothing to do, this runner streams or keeps audio groups by itself. */
static RValue builtin_compat_audio_group_unload(VMContext* ctx, RValue* args, int32_t count) {
    (void) ctx; (void) args; (void) count;
    return RValue_makeUndefined();
}

/** db_to_lin(db): decibels to a linear gain. */
static RValue builtin_compat_db_to_lin(VMContext* ctx, RValue* args, int32_t count) {
    (void) ctx;
    return count ? RValue_makeReal(pow(10.0, RValue_toReal(args[0]) / 20.0)) : RValue_makeUndefined();
}

/** script_exists(script): whether a script index or method refers to code the game has. */
static RValue builtin_compat_script_exists(VMContext* ctx, RValue* args, int32_t count) {
    if (count < 1) return RValue_makeBool(false);
    int32_t code = -1;
    if (args[0].type == RVALUE_METHOD && args[0].method) code = args[0].method->codeIndex;
    else {
        int32_t id = RValue_toInt32(args[0]);
        if (id >= 0 && (uint32_t) id < ctx->dataWin->func.functionCount) {
            const char* name = ctx->dataWin->func.functions[id].name;
            ptrdiff_t index = name ? shgeti(ctx->codeIndexByName, (char*) name) : -1;
            if (index >= 0) code = ctx->codeIndexByName[index].value;
        }
        if (code < 0 && id >= 0 && (uint32_t) id < ctx->dataWin->scpt.count) code = ctx->dataWin->scpt.scripts[id].codeId;
    }
    return RValue_makeBool(code >= 0 && (uint32_t) code < ctx->dataWin->code.count);
}

/** Writes a value as JSON: structs and arrays recursively (a cycle or more than 128 levels becomes null). */
static void compatJsonEncode(VMContext* ctx, JsonWriter* w, RValue value, const void** parents, unsigned depth) {
    const void* identity = value.type == RVALUE_STRUCT ? (void*) value.structInst
                         : value.type == RVALUE_ARRAY ? (void*) value.array : nullptr;
    if (depth >= 128) { JsonWriter_null(w); return; }
    if (identity) {
        repeat(depth, i) if (parents[i] == identity) { JsonWriter_null(w); return; }
        parents[depth] = identity;
    } else parents[depth] = nullptr;
    if (value.type == RVALUE_STRUCT && value.structInst) {
        JsonWriter_beginObject(w);
        repeat(value.structInst->selfVars.capacity, i) {
            IntRValueEntry* entry = &value.structInst->selfVars.entries[i];
            if (entry->key == INT_RVALUE_HASHMAP_EMPTY_KEY) continue;
            const char* name = VM_getVariableNameByVarId(ctx, entry->key);
            if (!name) continue;
            JsonWriter_key(w, name);
            compatJsonEncode(ctx, w, entry->value, parents, depth + 1);
        }
        JsonWriter_endObject(w);
    } else if (value.type == RVALUE_ARRAY && value.array) {
        JsonWriter_beginArray(w);
        repeat(GMLArray_length1D(value.array), i) compatJsonEncode(ctx, w, *GMLArray_slot(value.array, i), parents, depth + 1);
        JsonWriter_endArray(w);
    } else jsonEncodeValue(w, value, true, ctx->dataWin);
}

/** Indents compact JSON with tabs, as json_stringify's "pretty" argument does. */
static char* compatJsonPrettify(const char* compact) {
    StringBuilder out = StringBuilder_create(256);
    unsigned depth = 0;
    bool quoted = false, escaped = false;
    for (const char* p = compact; *p; ++p) {
        char c = *p;
        if (quoted) {
            StringBuilder_appendChar(&out, c);
            if (escaped) escaped = false;
            else if (c == '\\') escaped = true;
            else if (c == '"') quoted = false;
            continue;
        }
        if (c == '"') quoted = true;
        if (c == '{' || c == '[') {
            StringBuilder_appendChar(&out, c);
            ++depth;
            if (p[1] != '}' && p[1] != ']') {
                StringBuilder_appendChar(&out, '\n');
                repeat(depth, i) StringBuilder_appendChar(&out, '\t');
            }
        } else if (c == '}' || c == ']') {
            --depth;
            if (p > compact && p[-1] != '{' && p[-1] != '[') {
                StringBuilder_appendChar(&out, '\n');
                repeat(depth, i) StringBuilder_appendChar(&out, '\t');
            }
            StringBuilder_appendChar(&out, c);
        } else if (c == ',') {
            StringBuilder_append(&out, ",\n");
            repeat(depth, i) StringBuilder_appendChar(&out, '\t');
        } else {
            StringBuilder_appendChar(&out, c);
            if (c == ':') StringBuilder_appendChar(&out, ' ');
        }
    }
    char* text = safeStrdup(out.buffer);
    StringBuilder_free(&out);
    return text;
}

/** json_stringify(value [, pretty]): a struct, array or value as JSON text (filter callbacks not supported). */
static RValue builtin_compat_json_stringify(VMContext* ctx, RValue* args, int32_t count) {
    if (count < 1 || count > 2) {
        logWarn("json_stringify: filter callbacks are not yet supported\n");
        return RValue_makeUndefined();
    }
    JsonWriter writer = JsonWriter_create();
    const void* parents[128] = {0};
    compatJsonEncode(ctx, &writer, args[0], parents, 0);
    char* text = JsonWriter_copyOutput(&writer);
    JsonWriter_free(&writer);
    if (count == 2 && RValue_toBool(args[1])) {
        char* pretty = compatJsonPrettify(text);
        free(text);
        text = pretty;
    }
    return RValue_makeOwnedString(text);
}

/** texturegroup_load(name [, prefetch]): pages load by themselves when first drawn here, so this only succeeds. */
static RValue builtin_compat_texturegroup_load(VMContext* ctx, RValue* args, int32_t count) {
    (void) ctx; (void) args;
    return RValue_makeReal(count < 1 ? -1 : 0);
}

/** texturegroup_unload(name): nothing to do, the renderers evict pages by themselves. */
static RValue builtin_compat_texturegroup_unload(VMContext* ctx, RValue* args, int32_t count) {
    (void) ctx; (void) args; (void) count;
    return RValue_makeUndefined();
}

/** texturegroup_get_textures(name): this runner keeps no texture-group table, so an empty array. */
static RValue builtin_compat_texturegroup_get_textures(VMContext* ctx, RValue* args, int32_t count) {
    (void) args; (void) count;
    return RValue_makeArray(GMLArray_create(ctx->dataWin, 0));
}

/** Registers the functions above (called at the end of VMBuiltins_registerAll). */
static void VMBuiltins_registerCompat(VMContext* ctx) {
    VM_registerBuiltin(ctx, "struct_get", builtin_compat_struct_get);
    VM_registerBuiltin(ctx, "array_last", builtin_compat_array_last);
    VM_registerBuiltin(ctx, "array_shift", builtin_compat_array_shift);
    VM_registerBuiltin(ctx, "array_shuffle", builtin_compat_array_shuffle);
    VM_registerBuiltin(ctx, "ds_grid_clear", builtin_compat_ds_grid_clear);
    VM_registerBuiltin(ctx, "ds_grid_set_region", builtin_compat_ds_grid_set_region);
    VM_registerBuiltin(ctx, "ds_grid_value_x", builtin_compat_ds_grid_value_x);
    VM_registerBuiltin(ctx, "ds_grid_value_y", builtin_compat_ds_grid_value_y);
    VM_registerBuiltin(ctx, "ds_grid_value_exists", builtin_compat_ds_grid_value_exists);
    VM_registerBuiltin(ctx, "string_trim", builtin_compat_string_trim);
    VM_registerBuiltin(ctx, "audio_group_unload", builtin_compat_audio_group_unload);
    VM_registerBuiltin(ctx, "db_to_lin", builtin_compat_db_to_lin);
    VM_registerBuiltin(ctx, "script_exists", builtin_compat_script_exists);
    VM_registerBuiltin(ctx, "json_stringify", builtin_compat_json_stringify);
    VM_registerBuiltin(ctx, "texturegroup_load", builtin_compat_texturegroup_load);
    VM_registerBuiltin(ctx, "texturegroup_unload", builtin_compat_texturegroup_unload);
    VM_registerBuiltin(ctx, "texturegroup_get_textures", builtin_compat_texturegroup_get_textures);
}
