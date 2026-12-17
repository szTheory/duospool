/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * sst_run.c - runs the core CPU (src/core/cpu.c, unchanged) over the SingleStepTests/huc6280 binary vectors on a flat 2 MiB bus, and writes its own planted controls (record 0012).
 * Only cpu.c is linked: the bus, the MPR writer, the VDC, PSG and interrupt entry points it calls are the stubs below, so there is no device, no penalty cycle and no interrupt.
 * The vectors come from another emulator (Mesen), so a match or a mismatch here is differential evidence only (E4): it is never a claim of accuracy.
 * A vector file is untrusted input: every read is bounds checked and a file that does not parse, or holds no vector, is an error.
 * Not compared: the per-cycle bus activity (the core has no such output) and the port writes of ST0 to ST2. A block transfer whose RAM list reached the generator's limit is judged on registers, mapping registers, PC and cycle count only, and without A, X and Y when it overwrote their saved copies on the stack.
 *
 * usage: sst_run DIR [XX...]     all 256 opcode files of DIR, or the named ones
 *        sst_run --plant DIR KIND   write DIR/a9.json.bin (LDA immediate); KIND is ok|reg|flags|cycles|ram|empty|short
 * stdout per opcode: ROW op mnemonic total passed ram_unjudged failing_ranges axy_unjudged   then  GROUP op count fields
 * exit: 0 ran (mismatches are data) | 2 usage, unreadable, malformed or zero vectors
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ds_core.h"
#include "ds_obs.h"
#include "ds_psg.h"
#include "ds_vdc.h"

#define FLAT 0x200000u
#define RAM_LIMIT 1024u
#define RAM_TRUNCATED 499u /* the generator's lists stop here (its README says 500) */
#define FILE_CAP (64u * 1024u * 1024u)
#define N_CAP 100000u
#define GROUPS 24u

static uint8_t mem[FLAT];
static uint32_t dirty[200000]; /* addresses to zero after the vector: the initial list and the writes */
static uint32_t n_dirty, n_init;
static int overflow;
static uint32_t axy_unjudged; /* of the current file */

static void poke(uint32_t phys, uint8_t value)
{
    phys &= FLAT - 1u;
    mem[phys] = value;
    if (n_dirty < sizeof dirty / sizeof dirty[0]) {
        dirty[n_dirty++] = phys;
    } else {
        overflow = 1;
    }
}

static uint32_t translate(const struct ds_instance *inst, uint16_t addr)
{
    return ((uint32_t)inst->mpr[addr >> 13] << 13) | (addr & 0x1FFFu);
}

/* ---- the flat bus and the inert devices ---- */

uint8_t ds_bus_read(struct ds_instance *inst, struct ds_bus *bus, uint16_t addr)
{
    (void)bus;
    return mem[translate(inst, addr)];
}

void ds_bus_write(struct ds_instance *inst, struct ds_bus *bus, uint16_t addr, uint8_t value)
{
    (void)bus;
    poke(translate(inst, addr), value);
}

/* only ST0, ST1 and ST2 write by physical address, to the VDC: the upstream vectors record no memory change for them, so the flat bus drops the write and their port and value are not judged */
void ds_bus_write_phys(struct ds_instance *inst, struct ds_bus *bus, uint32_t phys, uint8_t value)
{
    (void)inst;
    (void)bus;
    (void)phys;
    (void)value;
}

void ds_mpr_write(struct ds_instance *inst, uint32_t index, uint8_t value) { inst->mpr[index & 7u] = value; }
void ds_vdc_advance(struct ds_instance *inst, uint64_t stamp, struct ds_obs_log *obs) { (void)inst; (void)stamp; (void)obs; }
void ds_psg_advance(struct ds_instance *inst, uint64_t stamp, uint32_t step_end, struct ds_obs_log *obs) { (void)inst; (void)stamp; (void)step_end; (void)obs; }
uint32_t ds_irq_pending(const struct ds_instance *inst, uint64_t stamp) { (void)inst; (void)stamp; return 0u; }
void ds_obs_insn(struct ds_obs_log *log, const struct ds_instance *inst, uint32_t opcode) { (void)log; (void)inst; (void)opcode; }

/* ---- parsing ---- */

struct cursor {
    const uint8_t *p;
    size_t left;
    int bad;
};

static const uint8_t *take(struct cursor *c, size_t n)
{
    static const uint8_t zero[64];
    const uint8_t *r = c->p;

    if (c->bad || n > c->left) {
        c->bad = 1;
        return zero;
    }
    c->p += n;
    c->left -= n;
    return r;
}

static uint32_t u32(struct cursor *c)
{
    const uint8_t *b = take(c, 4u);

    return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

/* a sub-record that starts with its own size, the size field included */
static struct cursor record(struct cursor *c)
{
    uint32_t size = u32(c);
    struct cursor r = {0};

    if (c->bad || size < 4u || size - 4u > c->left) {
        c->bad = 1;
        r.bad = 1;
        return r;
    }
    r.left = size - 4u;
    r.p = take(c, r.left);
    return r;
}

struct state {
    uint8_t a, x, y, s, p;
    uint16_t pc;
    uint8_t mpr[8];
    uint32_t n;
    uint32_t addr[RAM_LIMIT];
    uint8_t val[RAM_LIMIT];
};

static void read_state(struct cursor *c, struct state *st)
{
    struct cursor r = record(c);
    const uint8_t *b = take(&r, 15u);
    uint32_t i;

    st->a = b[0];
    st->x = b[1];
    st->y = b[2];
    st->s = b[3];
    st->p = b[4];
    st->pc = (uint16_t)(b[5] | (b[6] << 8));
    memcpy(st->mpr, b + 7, 8u);
    st->n = u32(&r);
    if (st->n > RAM_LIMIT) {
        r.bad = 1;
        st->n = 0u;
    }
    for (i = 0u; i < st->n; i++) {
        st->addr[i] = u32(&r);
        st->val[i] = take(&r, 1u)[0];
        if (st->addr[i] >= FLAT) {
            r.bad = 1;
        }
    }
    if (r.bad || r.left != 0u) {
        c->bad = 1;
    }
}

/* ---- one vector ---- */

static struct ds_instance inst; /* only the CPU fields are used */

struct group {
    char name[96];
    uint32_t count;
};

static void add(char *out, size_t cap, const char *field)
{
    size_t n = strlen(out);

    snprintf(out + n, cap - n, "%s%s", n != 0u ? "," : "", field);
}

/* runs the vector and writes the differing fields into diff (empty = match) */
static void run_vector(const struct state *in, const struct state *want, uint32_t cycles, int judge_ram, char *diff, size_t cap)
{
    uint64_t mclk = 0u;
    uint32_t i, steps = 0u;
    int judge_axy;

    for (i = 0u; i < in->n; i++) {
        poke(in->addr[i], in->val[i]);
    }
    n_init = n_dirty;
    inst.machine_time = 0u;
    inst.a = in->a;
    inst.x = in->x;
    inst.y = in->y;
    inst.s = in->s;
    inst.p = in->p;
    inst.pc = in->pc;
    inst.speed = 0u;
    inst.mpr_latch = 0u;
    inst.blk_active = 0u;
    memcpy(inst.mpr, in->mpr, 8u);
    do {
        mclk += ds_cpu_step(&inst);
        steps++;
    } while (inst.blk_active != 0u && steps < 70000u);

    diff[0] = '\0';
    /* a block transfer saves Y, A and X with its first three writes and reads them back at the end; when the vector's lists are cut short and a byte of the transfer lands on one of those three cells, the restored values are unknowable */
    judge_axy = 1;
    for (i = n_init + 3u; !judge_ram && i < n_dirty; i++) {
        if (dirty[i] == dirty[n_init] || dirty[i] == dirty[n_init + 1u] || dirty[i] == dirty[n_init + 2u]) {
            judge_axy = 0;
            axy_unjudged++;
            break;
        }
    }
    if (judge_axy && inst.a != want->a) add(diff, cap, "a");
    if (judge_axy && inst.x != want->x) add(diff, cap, "x");
    if (judge_axy && inst.y != want->y) add(diff, cap, "y");
    if (inst.s != want->s) add(diff, cap, "s");
    if (inst.p != want->p) {
        char f[16];

        snprintf(f, sizeof f, "p^%02x", (unsigned)(inst.p ^ want->p));
        add(diff, cap, f);
    }
    if (inst.pc != want->pc) add(diff, cap, "pc");
    if (memcmp(inst.mpr, want->mpr, 8u) != 0) add(diff, cap, "mpr");
    if (mclk != (uint64_t)cycles * DS_MCLK_PER_CYCLE_LOW) add(diff, cap, "cycles");
    if (inst.blk_active != 0u) add(diff, cap, "unfinished");
    if (judge_ram) {
        static uint8_t listed[FLAT];

        for (i = 0u; i < want->n; i++) {
            listed[want->addr[i]] = 1u;
        }
        for (i = 0u; i < want->n; i++) {
            if (mem[want->addr[i]] != want->val[i]) {
                add(diff, cap, "ram");
                break;
            }
        }
        for (i = n_init; i < n_dirty; i++) {
            if (listed[dirty[i]] == 0u) {
                add(diff, cap, "stray_write");
                break;
            }
        }
        for (i = 0u; i < want->n; i++) {
            listed[want->addr[i]] = 0u;
        }
    }
    for (i = 0u; i < n_dirty; i++) {
        mem[dirty[i]] = 0u;
    }
    n_dirty = 0u;
}

/* ---- one file ---- */

static const char *const mnemonic[256] = {
#define DS_OP(opcode, mn, mode, nbytes, ncycles, cls, cite) [opcode] = #mn " " #mode,
#include "cpu_ops.def"
#undef DS_OP
};

static int fail_input(const char *path, const char *why)
{
    fprintf(stderr, "VECTOR_INPUT %s: %s\n", path, why);
    return 2;
}

static int run_file(const char *dir, unsigned op)
{
    static struct state in, want;
    static uint8_t failed[N_CAP];
    struct group groups[GROUPS + 1u];
    char path[4096];
    struct cursor c = {0};
    uint8_t *buf;
    FILE *f;
    size_t len;
    uint32_t n, i, g, ngroups = 0u, passed = 0u, unjudged = 0u;
    int first;

    snprintf(path, sizeof path, "%s/%02x.json.bin", dir, op);
    f = fopen(path, "rb");
    if (f == NULL) {
        return fail_input(path, "cannot open");
    }
    buf = malloc(FILE_CAP + 1u);
    if (buf == NULL) {
        fclose(f);
        return fail_input(path, "out of memory");
    }
    len = fread(buf, 1u, FILE_CAP + 1u, f);
    fclose(f);
    c.p = buf;
    c.left = len;
    n = u32(&c);
    if (len > FILE_CAP || c.bad || n > N_CAP) {
        free(buf);
        return fail_input(path, "bad size or count");
    }
    if (n == 0u) {
        free(buf);
        return fail_input(path, "zero vectors");
    }
    axy_unjudged = 0u;
    memset(groups, 0, sizeof groups);
    snprintf(groups[GROUPS].name, sizeof groups[0].name, "other");
    for (i = 0u; i < n; i++) {
        struct cursor t = record(&c);
        struct cursor cyc;
        uint32_t cycles;
        char diff[96];
        int judge_ram;

        (void)take(&t, 50u); /* the name: unused */
        if (u32(&t) != op) {
            t.bad = 1;
        }
        read_state(&t, &in);
        read_state(&t, &want);
        /* the cycle block has no size field of its own: the instruction's cycle count, the number of bus records that follow (at most 500), then the records, which are not compared */
        cyc = t;
        cycles = u32(&cyc);
        if (c.bad || t.bad || cyc.bad) {
            free(buf);
            return fail_input(path, "malformed vector");
        }
        judge_ram = in.n < RAM_TRUNCATED && want.n < RAM_TRUNCATED;
        unjudged += judge_ram ? 0u : 1u;
        run_vector(&in, &want, cycles, judge_ram, diff, sizeof diff);
        if (overflow) {
            free(buf);
            return fail_input(path, "too many writes");
        }
        failed[i] = diff[0] != '\0';
        if (!failed[i]) {
            passed++;
            continue;
        }
        for (g = 0u; g < ngroups && strcmp(groups[g].name, diff) != 0; g++) {
        }
        if (g == ngroups) {
            if (ngroups < GROUPS) {
                memcpy(groups[ngroups++].name, diff, sizeof diff);
            } else {
                g = GROUPS;
            }
        }
        groups[g].count++;
    }
    free(buf);
    if (c.left != 0u) {
        return fail_input(path, "trailing bytes");
    }
    printf("ROW\t%02x\t%s\t%u\t%u\t%u\t", op, mnemonic[op], (unsigned)n, (unsigned)passed, (unsigned)unjudged);
    first = 1;
    for (i = 0u; i < n; i++) {
        uint32_t end = i;

        if (!failed[i]) {
            continue;
        }
        while (end + 1u < n && failed[end + 1u]) {
            end++;
        }
        printf(end == i ? "%s%u" : "%s%u-%u", first ? "" : ",", (unsigned)i, (unsigned)end);
        first = 0;
        i = end;
    }
    printf("%s\t%u\n", first ? "-" : "", (unsigned)axy_unjudged);
    for (g = 0u; g <= GROUPS; g++) {
        if (groups[g].count != 0u) {
            printf("GROUP\t%02x\t%u\t%s\n", op, (unsigned)groups[g].count, groups[g].name);
        }
    }
    return 0;
}

/* ---- planted controls: hand-made vectors of LDA immediate, no upstream data ---- */

static uint8_t *put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
    return p + 4;
}

static uint8_t *put_state(uint8_t *p, uint8_t a, uint8_t flags, uint16_t pc, uint8_t operand)
{
    uint8_t *size = p;

    p += 4;
    *p++ = a;
    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
    *p++ = flags;
    *p++ = (uint8_t)pc;
    *p++ = (uint8_t)(pc >> 8);
    memset(p, 0, 8u);
    p += 8;
    p = put32(p, 2u);
    p = put32(p, 0x100u);
    *p++ = 0xA9;
    p = put32(p, 0x101u);
    *p++ = operand;
    put32(size, (uint32_t)(p - size));
    return p;
}

static int plant(const char *dir, const char *kind)
{
    uint8_t buf[512], *p, *test;
    uint8_t a = 0x80, flags = 0x80, operand_after = 0x80;
    uint32_t cycles = 2u, n = 1u;
    size_t len;
    char path[4096];
    FILE *f;

    if (strcmp(kind, "reg") == 0) a = 0x81;
    else if (strcmp(kind, "flags") == 0) flags = 0x00;
    else if (strcmp(kind, "cycles") == 0) cycles = 3u;
    else if (strcmp(kind, "ram") == 0) operand_after = 0x7F;
    else if (strcmp(kind, "empty") == 0) n = 0u;
    else if (strcmp(kind, "ok") != 0 && strcmp(kind, "short") != 0) return fail_input(kind, "unknown control");
    p = put32(buf, n);
    if (n != 0u) {
        test = p;
        p += 4;
        memset(p, ' ', 50u);
        p += 50;
        p = put32(p, 0xA9u);
        p = put_state(p, 0x00, 0x00, 0x100u, 0x80);
        p = put_state(p, a, flags, 0x102u, operand_after);
        p = put32(p, cycles);
        p = put32(p, 0u); /* no bus records: a reader that took the record count for the cycle count would fail the match control */
        put32(test, (uint32_t)(p - test));
    }
    len = (size_t)(p - buf) - (strcmp(kind, "short") == 0 ? 3u : 0u);
    snprintf(path, sizeof path, "%s/a9.json.bin", dir);
    f = fopen(path, "wb");
    if (f == NULL || fwrite(buf, 1u, len, f) != len || fclose(f) != 0) {
        return fail_input(path, "cannot write");
    }
    return 0;
}

int main(int argc, char **argv)
{
    int i, rc;

    if (argc == 4 && strcmp(argv[1], "--plant") == 0) {
        return plant(argv[2], argv[3]);
    }
    if (argc < 2) {
        fputs("usage: sst_run DIR [XX...] | sst_run --plant DIR KIND\n", stderr);
        return 2;
    }
    if (argc > 2) {
        for (i = 2; i < argc; i++) {
            char *end;
            unsigned long op = strtoul(argv[i], &end, 16);

            if (*end != '\0' || end == argv[i] || op > 255u) {
                return fail_input(argv[i], "not an opcode");
            }
            rc = run_file(argv[1], (unsigned)op);
            if (rc != 0) return rc;
        }
        return 0;
    }
    for (i = 0; i < 256; i++) {
        rc = run_file(argv[1], (unsigned)i);
        if (rc != 0) return rc;
    }
    return 0;
}
