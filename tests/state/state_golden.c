/* SPDX-License-Identifier: Apache-2.0 */
/* SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors */
/*
 * state_golden.c - print the reference rows that tests/state/golden.tsv records (SLOT-02); scripts/state-golden compares them.
 * Each digest depends only on what its key names (tests/state/README.md). The "output" and "state" rows come from an instance this
 * tool boots and runs itself, with its own binding table, mapper and frame length (deliberately not the ones of libretro.c) and no
 * adapter function or constant, so an adapter or envelope change cannot strand them. The "fields" row covers the names, offsets
 * and widths of the header and carry field lists of ds_state.h. E0: repeatability, not accuracy.
 * It also prints one GOLDEN_FLOOR observation line per fixture times console, computed from the same video and PCM buffers the
 * "output" row hashes; scripts/state-golden judges those observations against tests/state/floors.tsv. The tool never judges a floor.
 * usage: state_golden consumer-io.pce spr-basic.pce
 * exit : 0 rows printed | 2 harness error
 */
#include "state_host.h"

#include "ds_serial.h"
#include "ds_snapshot.h"
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#define GOLD_FRAME_MCLK UINT64_C(358995)
#define GOLD_FRAMES 8u
#define GOLD_VIDEO_CAP (1024u * 1024u)
#define GOLD_PCM_FRAMES 2048u
#define GOLD_GUEST_OFFSET 0x0411u

/* the floor observation of one fixture times console, accumulated from the exact buffers the "output" row hashes */
struct gold_floor {
    uint64_t nonblack;
    uint64_t distinct;
    uint64_t pcm_nonzero;
    uint32_t pcm_min;
    uint32_t pcm_max;
    int pcm_seen;
};

static uint32_t gold_le16(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u);
}

static uint32_t gold_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) | ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

/* the DSVR v1 records of one frame: count non-black colours and the most distinct colours in one display record; 0 on a malformed record */
static int gold_observe_video(const uint8_t *bytes, uint64_t len, struct gold_floor *f)
{
    uint64_t off = 0u;

    while (off < len) {
        uint32_t rec;
        uint32_t aw;

        if (len - off < 64u) {
            return 0;
        }
        rec = gold_le16(bytes + off + 16u);
        aw = gold_le16(bytes + off + 24u);
        if (rec < 64u || (uint64_t)rec > len - off || (uint64_t)rec < 64u + 4u * (uint64_t)aw) {
            return 0;
        }
        if (aw > 0u) {
            uint8_t seen[64];
            uint32_t distinct = 0u;
            uint32_t j;

            memset(seen, 0, sizeof seen);
            for (j = 0u; j < aw; j++) {
                uint32_t colour = gold_le16(bytes + off + 64u + 2u * (uint64_t)aw + 2u * (uint64_t)j);

                if (colour != 0u) {
                    f->nonblack++;
                }
                if (colour < 512u) {
                    uint8_t bit = (uint8_t)(1u << (colour & 7u));

                    if ((seen[colour >> 3u] & bit) == 0u) {
                        seen[colour >> 3u] = (uint8_t)(seen[colour >> 3u] | bit);
                        distinct++;
                    }
                }
            }
            if ((uint64_t)distinct > f->distinct) {
                f->distinct = (uint64_t)distinct;
            }
        }
        off += (uint64_t)rec;
    }
    return off == len ? 1 : 0;
}

/* the 8-byte PCM frames of one frame: count frames with a non-zero channel and track the peak-to-peak over both channels */
static void gold_observe_pcm(const uint8_t *bytes, uint64_t len, struct gold_floor *f)
{
    uint64_t frames = len / DUOSPOOL_PCM_FRAME_BYTES;
    uint64_t i;

    for (i = 0u; i < frames; i++) {
        uint32_t l = gold_le32(bytes + (size_t)i * DUOSPOOL_PCM_FRAME_BYTES);
        uint32_t r = gold_le32(bytes + (size_t)i * DUOSPOOL_PCM_FRAME_BYTES + 4u);

        if (l != 0u || r != 0u) {
            f->pcm_nonzero++;
        }
        if (l < f->pcm_min) {
            f->pcm_min = l;
        }
        if (l > f->pcm_max) {
            f->pcm_max = l;
        }
        if (r < f->pcm_min) {
            f->pcm_min = r;
        }
        if (r > f->pcm_max) {
            f->pcm_max = r;
        }
    }
    f->pcm_seen = frames > 0u ? 1 : 0;
}

static const char *const fixtures[2] = {"consumer-io", "spr-basic"};
static const struct {
    const char *key;
    const char *label;
    const char *d6;
} consoles[2] = {{"tg16", "TurboGrafx-16", "0"}, {"pce", "PC Engine", "1"}};

static void hash_u64(struct ds_sha256 *s, uint64_t value)
{
    uint8_t bytes[8];
    unsigned i;

    for (i = 0u; i < 8u; i++) {
        bytes[i] = (uint8_t)(value >> (8u * i));
    }
    ds_sha256_update(s, bytes, sizeof bytes);
}

static void hex(const uint8_t digest[DS_SHA256_BYTES], char out[2u * DS_SHA256_BYTES + 1u])
{
    size_t i;

    for (i = 0u; i < DS_SHA256_BYTES; i++) {
        (void)snprintf(out + 2u * i, 3u, "%02x", (unsigned)digest[i]);
    }
}

/* the content and binding identity of the instance that produced a row */
static void identity(const struct ds_instance *inst, char out[2u * DS_SHA256_BYTES + 1u])
{
    struct ds_sha256 s;
    uint8_t profile[DS_DIGEST_BYTES];
    uint8_t digest[DS_SHA256_BYTES];

    ds_profile_hash(&inst->profile, profile);
    ds_sha256_init(&s);
    ds_sha256_update(&s, inst->content_id, sizeof inst->content_id);
    ds_sha256_update(&s, profile, sizeof profile);
    ds_sha256_final(&s, digest);
    hex(digest, out);
}

static void row(const char *kind, const char *fixture, const char *console, const char *id, int envelope, int serial, int epoch,
                struct ds_sha256 *s)
{
    uint8_t digest[DS_SHA256_BYTES];
    char text[2u * DS_SHA256_BYTES + 1u];
    char columns[3][16] = {"-", "-", "-"};

    ds_sha256_final(s, digest);
    hex(digest, text);
    if (envelope) {
        (void)snprintf(columns[0], sizeof columns[0], "%u", (unsigned)DS_STATE_ENVELOPE_VERSION);
    }
    if (serial) {
        (void)snprintf(columns[1], sizeof columns[1], "%u", (unsigned)DS_SERIAL_VERSION);
    }
    if (epoch) {
        (void)snprintf(columns[2], sizeof columns[2], "%u", (unsigned)(DS_BEHAVIOUR_EPOCH));
    }
    (void)printf("%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n", kind, fixture, console, id, columns[0], columns[1], columns[2], text);
}

struct field {
    const char *name;
    uint64_t offset;
    uint64_t width;
};

static void hash_fields(struct ds_sha256 *s, const char *list, const struct field *fields, size_t count)
{
    size_t i;

    ds_sha256_update(s, (const uint8_t *)list, strlen(list) + 1u);
    for (i = 0u; i < count; i++) {
        ds_sha256_update(s, (const uint8_t *)fields[i].name, strlen(fields[i].name) + 1u);
        hash_u64(s, fields[i].offset);
        hash_u64(s, fields[i].width);
    }
}

/* the "fields" row: every field list, by name, so two entries of equal width cannot trade places unseen */
static void fields_row(void)
{
#define FIELD(name, offset, width) {#name, (offset), (width)},
    static const struct field header[] = {DS_STATE_HEADER_FIELDS(FIELD)};
    static const struct field carry[] = {DS_STATE_CARRY_FIELDS(FIELD)};
    static const struct field filter[] = {DS_STATE_FILTER_FIELDS(FIELD)};
#undef FIELD
    struct ds_sha256 s;

    ds_sha256_init(&s);
    hash_fields(&s, "header", header, sizeof header / sizeof header[0]);
    hash_fields(&s, "carry", carry, sizeof carry / sizeof carry[0]);
    hash_fields(&s, "filter", filter, sizeof filter / sizeof filter[0]);
    row("fields", "-", "-", "-", 1, 0, 0, &s);
}

/* the "output" and "state" rows: boot, run over successive frame boundaries, hash what left the core */
static int core_rows(const uint8_t *rom, size_t size, size_t fixture, size_t console)
{
    const duospool_binding bindings[7] = {
        {"io_1000_d6_value", consoles[console].d6}, {"io_1000_d7_value", "1"}, {"lines_per_frame", "263"},
        {"psg_tick_divisor", "6"}, {"content_byte_order", "pce"}, {"content_copier_header", "refuse"}, {"powerup_policy", "zero"},
    };
    duospool_boot_request boot_request;
    duospool_boot_result boot;
    const struct ds_instance *inst;
    struct ds_sha256 output;
    struct ds_sha256 state;
    char id[2u * DS_SHA256_BYTES + 1u];
    size_t align = duospool_machine_align();
    size_t rounded = ((duospool_machine_size() + align - 1u) / align) * align;
    void *memory = ds_aligned_alloc(align, rounded);
    uint8_t *video = malloc(GOLD_VIDEO_CAP);
    uint8_t *pcm = malloc((size_t)GOLD_PCM_FRAMES * DUOSPOOL_PCM_FRAME_BYTES);
    uint8_t *snapshot = malloc(ds_snapshot_size());
    struct gold_floor floor;
    uint64_t machine_time = 0u;
    uint32_t held = 0u;
    uint32_t frame;
    int ok = 0;

    if (memory == NULL || video == NULL || pcm == NULL || snapshot == NULL) {
        goto done;
    }
    memset(memory, 0, rounded);
    memset(&floor, 0, sizeof floor);
    floor.pcm_min = UINT32_MAX;
    memset(&boot_request, 0, sizeof boot_request);
    boot_request.struct_size = (uint32_t)sizeof boot_request;
    boot_request.profile_id = "pce-hucard-2btn";
    boot_request.profile_rev = 1u;
    boot_request.binding_count = (uint32_t)(sizeof bindings / sizeof bindings[0]);
    boot_request.bindings = bindings;
    boot_request.mapper = "plain";
    boot_request.byte_order = DUOSPOOL_BYTE_ORDER_PCE;
    boot_request.header = DUOSPOOL_HEADER_NONE;
    boot_request.content = rom;
    boot_request.length = size;
    memset(&boot, 0, sizeof boot);
    if (duospool_boot(memory, rounded, &boot_request, &boot) != DUOSPOOL_OK || boot.machine == NULL) {
        goto done;
    }
    inst = (const struct ds_instance *)(const void *)boot.machine;
    ds_sha256_init(&output);
    for (frame = 0u; frame < GOLD_FRAMES; frame++) {
        /* the same pad script as the adapter rows: two frames released, three with Button I, then released */
        uint32_t mask = frame >= 2u && frame < 5u ? 1u : 0u;
        duospool_run_request request;
        duospool_run_result result;
        duospool_sink sinks[2];
        uint8_t guest = 0u;

        if (mask != held) {
            duospool_input_event event;

            memset(&event, 0, sizeof event);
            event.at = machine_time;
            event.port = 1u;
            event.mask = mask;
            if (duospool_input_push(boot.machine, &event, 1u) != DUOSPOOL_OK) {
                goto done;
            }
            held = mask;
        }
        memset(sinks, 0, sizeof sinks);
        sinks[0].struct_size = (uint32_t)sizeof sinks[0];
        sinks[0].kind = DUOSPOOL_SINK_VIDEO;
        sinks[0].capacity = GOLD_VIDEO_CAP;
        sinks[0].data = video;
        sinks[1].struct_size = (uint32_t)sizeof sinks[1];
        sinks[1].kind = DUOSPOOL_SINK_PCM;
        sinks[1].capacity = GOLD_PCM_FRAMES;
        sinks[1].data = pcm;
        memset(&request, 0, sizeof request);
        request.struct_size = (uint32_t)sizeof request;
        request.until_mclk = (uint64_t)(frame + 1u) * GOLD_FRAME_MCLK + UINT64_C(1);
        request.sink_count = 2u;
        request.sinks = sinks;
        memset(&result, 0, sizeof result);
        if (duospool_run(boot.machine, &request, &result) != DUOSPOOL_OK || result.reason != DUOSPOOL_RUN_UNTIL ||
            sinks[0].lost != 0u || sinks[1].lost != 0u || sinks[0].bytes == 0u || sinks[1].bytes == 0u ||
            duospool_peek_ram(boot.machine, GOLD_GUEST_OFFSET, &guest, 1u) != DUOSPOOL_OK) {
            goto done;
        }
        machine_time = result.machine_time;
        if (!gold_observe_video(video, (uint64_t)sinks[0].bytes, &floor)) {
            goto done;
        }
        gold_observe_pcm(pcm, (uint64_t)sinks[1].bytes, &floor);
        hash_u64(&output, sinks[0].bytes);
        ds_sha256_update(&output, video, (size_t)sinks[0].bytes);
        hash_u64(&output, sinks[1].bytes);
        ds_sha256_update(&output, pcm, (size_t)sinks[1].bytes);
        hash_u64(&output, machine_time);
        hash_u64(&output, guest);
    }
    if (ds_snapshot(inst, snapshot, ds_snapshot_size(), NULL) != (uint32_t)DS_SNAPREF_NONE) {
        goto done;
    }
    (void)printf("GOLDEN_FLOOR fixture=%s console=%s video_nonblack=%llu video_distinct=%llu pcm_nonzero=%llu pcm_peak_to_peak=%llu\n",
                 fixtures[fixture], consoles[console].key, (unsigned long long)floor.nonblack, (unsigned long long)floor.distinct,
                 (unsigned long long)floor.pcm_nonzero,
                 (unsigned long long)(floor.pcm_seen ? (uint64_t)floor.pcm_max - (uint64_t)floor.pcm_min : UINT64_C(0)));
    identity(inst, id);
    row("output", fixtures[fixture], consoles[console].key, id, 0, 0, 1, &output);
    ds_sha256_init(&state);
    ds_sha256_update(&state, snapshot, ds_snapshot_size());
    row("state", fixtures[fixture], consoles[console].key, id, 0, 1, 1, &state);
    ok = 1;
done:
    free(snapshot);
    free(pcm);
    free(video);
    ds_aligned_free(memory);
    return ok;
}

/*
 * The layout of a serialized state: the header, the sizes, the offsets and the region table; no carry or core payload. A header
 * field that legitimately differs between builds or instances is zeroed only when it holds the expected value, so a misplaced
 * field still moves the digest.
 */
static int layout_row(size_t console)
{
    const struct ds_instance *inst = ds_live_instance();
    size_t size = retro_serialize_size();
    uint8_t *file = malloc(size);
    uint8_t header[DS_STATE_HEADER_BYTES];
    uint8_t profile[DS_DIGEST_BYTES];
    uint8_t expected[4];
    struct ds_sha256 s;
    const char *tag;
    uint32_t length;
    uint32_t i;

    if (file == NULL || size < DS_STATE_HEADER_BYTES || !retro_serialize(file, size)) {
        free(file);
        return 0;
    }
    memcpy(header, file, sizeof header);
    free(file);
    for (i = 0u; i < 4u; i++) {
        expected[i] = (uint8_t)((uint32_t)(DS_BEHAVIOUR_EPOCH) >> (8u * i));
    }
    if (memcmp(header + DS_STATE_OFF_EPOCH, expected, sizeof expected) == 0) {
        memset(header + DS_STATE_OFF_EPOCH, 0, sizeof expected);
    }
    ds_profile_hash(&inst->profile, profile);
    if (memcmp(header + DS_STATE_OFF_PROFILE, profile, sizeof profile) == 0) {
        memset(header + DS_STATE_OFF_PROFILE, 0, sizeof profile);
    }
    if (memcmp(header + DS_STATE_OFF_CONTENT, inst->content_id, sizeof inst->content_id) == 0) {
        memset(header + DS_STATE_OFF_CONTENT, 0, sizeof inst->content_id);
    }
    for (i = 0u; i < 4u; i++) {
        expected[i] = (uint8_t)((uint32_t)g.carry_len >> (8u * i));
    }
    if (memcmp(header + DS_STATE_OFF_CARRY_LEN, expected, sizeof expected) == 0) {
        memset(header + DS_STATE_OFF_CARRY_LEN, 0, sizeof expected);
    }
    ds_sha256_init(&s);
    ds_sha256_update(&s, header, sizeof header);
    hash_u64(&s, size);
    hash_u64(&s, DS_STATE_OFF_CARRY);
    hash_u64(&s, DS_STATE_OFF_FILTER);
    hash_u64(&s, DS_STATE_OFF_CORE);
    for (i = 0u; ds_region_frame(i, &tag, &length) != 0u; i++) {
        ds_sha256_update(&s, (const uint8_t *)tag, strlen(tag) + 1u);
        hash_u64(&s, length);
    }
    row("layout", "-", consoles[console].key, "-", 1, 1, 0, &s);
    return 1;
}

/* the "adapter" row (and, from consumer-io, the "layout" row): five frames through retro_load_game and retro_run */
static int adapter_rows(const uint8_t *rom, size_t size, size_t fixture, size_t console)
{
    struct ds_sha256 s;
    char id[2u * DS_SHA256_BYTES + 1u];
    int ok = 0;

    if (!host_boot(rom, size, consoles[console].label)) {
        return 0;
    }
    if (host_warm_up()) {
        identity(ds_live_instance(), id);
        ds_sha256_init(&s);
        hash_u64(&s, g.carry_len);
        ds_sha256_update(&s, g.carry, g.carry_len);
        hash_u64(&s, g.frame_index);
        hash_u64(&s, g.machine_time);
        hash_u64(&s, g.last_mask);
        hash_u64(&s, (uint64_t)(uint32_t)g.dc_l.acc);
        hash_u64(&s, (uint64_t)(uint16_t)g.dc_l.prev);
        hash_u64(&s, (uint64_t)(uint32_t)g.dc_r.acc);
        hash_u64(&s, (uint64_t)(uint16_t)g.dc_r.prev);
        row("adapter", fixtures[fixture], consoles[console].key, id, 1, 1, 1, &s);
        ok = fixture != 0u || layout_row(console);
    }
    retro_deinit();
    return ok;
}

int main(int argc, char **argv)
{
    size_t fixture;
    size_t console;

    if (argc != 3) {
        (void)fprintf(stderr, "usage: state_golden consumer-io.pce spr-basic.pce\n");
        return 2;
    }
#ifdef _WIN32
    /* lines end in LF on every platform: the scripts that read them compare bytes */
    (void)_setmode(_fileno(stdout), _O_BINARY);
#endif
    fields_row();
    for (fixture = 0u; fixture < 2u; fixture++) {
        size_t size = 0u;
        uint8_t *rom = host_read_file(argv[fixture + 1u], &size);

        if (rom == NULL || size == 0u) {
            (void)fprintf(stderr, "HARNESS_ERROR cannot read the fixture %s\n", fixtures[fixture]);
            free(rom);
            return 2;
        }
        for (console = 0u; console < 2u; console++) {
            if (!core_rows(rom, size, fixture, console) || !adapter_rows(rom, size, fixture, console)) {
                (void)fprintf(stderr, "HARNESS_ERROR no rows for %s %s: %s\n", fixtures[fixture], consoles[console].key,
                              host_last_log);
                free(rom);
                return 2;
            }
        }
        free(rom);
    }
    return 0;
}
