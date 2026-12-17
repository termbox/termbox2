#include <stdint.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stddef.h>
#include <string.h>
#include <limits.h>
#include <termbox2.h>

#define KITTY_EVENT (TB_EVENT_CUSTOM + 1)
#define KITTY_MAX_TEXT 16
#define KITTY_RELEASE 3
#define KITTY_TEXT16 "1:2:3:4:5:6:7:8:9:10:11:12:13:14:15:16"
#define KITTY_TEXT16_U32 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16

#define KITTY_TEST(in, rv, key, shift, base, mods, type, final, ntext, ...) { \
    in, sizeof(in) - 1, rv, {                                                 \
        .keycode = key,                                                       \
        .shifted_keycode = shift,                                             \
        .base_keycode = base,                                                 \
        .modifiers = mods,                                                    \
        .event_type = type,                                                   \
        .text = {__VA_ARGS__},                                                \
        .text_len = ntext,                                                    \
        .final_byte = final                                                   \
    }}

struct kitty_event {
    uint32_t keycode;
    uint32_t shifted_keycode;
    uint32_t base_keycode;
    uint32_t modifiers;
    uint32_t event_type;
    uint32_t text[KITTY_MAX_TEXT];
    size_t text_len;
    char final_byte;
};

struct kitty_test_case {
    const char *input;
    size_t ninput;
    int rv;
    struct kitty_event expected;
};

static struct kitty_test_case kitty_tests[] = {
    KITTY_TEST("\x1b",                           TB_ERR_NEED_MORE, 0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[",                          TB_ERR_NEED_MORE, 0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[97",                        TB_ERR_NEED_MORE, 0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[97:",                       TB_ERR_NEED_MORE, 0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[97;",                       TB_ERR_NEED_MORE, 0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[97;1:",                     TB_ERR_NEED_MORE, 0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[97;1;",                     TB_ERR_NEED_MORE, 0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[97;1;97:",                  TB_ERR_NEED_MORE, 0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[1;5",                       TB_ERR_NEED_MORE, 0,           0,  0,  0,   0, 0,   0,  0),

    KITTY_TEST("\x1b[97u",                       TB_OK,            97,          0,  0,  0,   1, 'u', 0,  0),
    KITTY_TEST("\x1b[97;5u",                     TB_OK,            97,          0,  0,  4,   1, 'u', 0,  0),
    KITTY_TEST("\x1b[97;255u",                   TB_OK,            97,          0,  0,  254, 1, 'u', 0,  0),
    KITTY_TEST("\x1b[97;;97u",                   TB_OK,            97,          0,  0,  0,   1, 'u', 1,  97),
    KITTY_TEST("\x1b[97;1:2;97u",                TB_OK,            97,          0,  0,  0,   2, 'u', 1,  97),
    KITTY_TEST("\x1b[97;1:3u",                   TB_OK,            97,          0,  0,  0,   3, 'u', 0,  0),
    KITTY_TEST("\x1b[97;:3u",                    TB_OK,            97,          0,  0,  0,   3, 'u', 0,  0),
    KITTY_TEST("\x1b[97:65;2;65u",               TB_OK,            97,          65, 0,  1,   1, 'u', 1,  65),
    KITTY_TEST("\x1b[97::98u",                   TB_OK,            97,          0,  98, 0,   1, 'u', 0,  0),
    KITTY_TEST("\x1b[1092::97;1;1092u",          TB_OK,            1092,        0,  97, 0,   1, 'u', 1,  1092),
    KITTY_TEST("\x1b[97;1;" KITTY_TEXT16 "u",    TB_OK,            97,          0,  0,  0,   1, 'u', 16, KITTY_TEXT16_U32),
    KITTY_TEST("\x1b[57441;2u",                  TB_OK,            57441,       0,  0,  1,   1, 'u', 0,  0),
    KITTY_TEST("\x1b[57441;1:3u",                TB_OK,            57441,       0,  0,  0,   3, 'u', 0,  0),
    KITTY_TEST("\x1b[27u",                       TB_OK,            27,          0,  0,  0,   1, 'u', 0,  0),
    KITTY_TEST("\x1b[4294967295u",               TB_OK,            4294967295u, 0,  0,  0,   1, 'u', 0,  0),
    KITTY_TEST("\x1b[;u",                        TB_OK,            0,           0,  0,  0,   1, 'u', 0,  0),
    KITTY_TEST("\x1b[u",                         TB_OK,            0,           0,  0,  0,   1, 'u', 0,  0),

    KITTY_TEST("\x1b[A",                         TB_OK,            1,           0,  0,  0,   1, 'A', 0,  0),
    KITTY_TEST("\x1b[1B",                        TB_OK,            1,           0,  0,  0,   1, 'B', 0,  0),
    KITTY_TEST("\x1b[1;5C",                      TB_OK,            1,           0,  0,  4,   1, 'C', 0,  0),
    KITTY_TEST("\x1b[1;5:3D",                    TB_OK,            1,           0,  0,  4,   3, 'D', 0,  0),
    KITTY_TEST("\x1b[E",                         TB_OK,            1,           0,  0,  0,   1, 'E', 0,  0),
    KITTY_TEST("\x1b[F",                         TB_OK,            1,           0,  0,  0,   1, 'F', 0,  0),
    KITTY_TEST("\x1b[H",                         TB_OK,            1,           0,  0,  0,   1, 'H', 0,  0),
    KITTY_TEST("\x1b[P",                         TB_OK,            1,           0,  0,  0,   1, 'P', 0,  0),
    KITTY_TEST("\x1b[1;1:3Q",                    TB_OK,            1,           0,  0,  0,   3, 'Q', 0,  0),
    KITTY_TEST("\x1b[S",                         TB_OK,            1,           0,  0,  0,   1, 'S', 0,  0),
    KITTY_TEST("\x1b[13~",                       TB_OK,            13,          0,  0,  0,   1, '~', 0,  0),
    KITTY_TEST("\x1b[21;1:3~",                   TB_OK,            21,          0,  0,  0,   3, '~', 0,  0),
    KITTY_TEST("\x1b[3;5~",                      TB_OK,            3,           0,  0,  4,   1, '~', 0,  0),

    KITTY_TEST("\x1b[97u\x1b[98u",               TB_OK,            97,          0,  0,  0,   1, 'u', 0,  0),
    KITTY_TEST("\x1b[97ux",                      TB_OK,            97,          0,  0,  0,   1, 'u', 0,  0),

    KITTY_TEST("\x1b[4294967296u",               TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[1:2:3:4u",                  TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[97;1:3:4u",                 TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[97;1;" KITTY_TEXT16 ":17u", TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[97;1;97;1u",                TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[1;5R",                      TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[97x",                       TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[97\0u",                     TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[?1u",                       TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1b[<0;1;1M",                   TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("\x1bOA",                         TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
    KITTY_TEST("a",                              TB_OK,            0,           0,  0,  0,   0, 0,   0,  0),
};

static int kitty_demo(void);
static int kitty_test(void);
static int kitty_test_one(struct kitty_test_case *t);
static int kitty_extract_esc(const char *buf, size_t nbuf, int is_post, struct tb_event *e, size_t *nconsumed, void *udata);
static int kitty_parse(const char *buf, size_t n, size_t *pos, struct kitty_event *k);
static int kitty_is_final(char c);
static int kitty_section(const char *buf, size_t n, size_t *pos, uint32_t *out, size_t max, size_t *count);
static int kitty_fields(const char *buf, size_t n, size_t *pos, uint32_t *out, size_t max, size_t *count);
static int kitty_number(const char *buf, size_t n, size_t *pos, uint32_t *value);
static int kitty_test_peek(struct kitty_test_case *t, struct kitty_event *observed);
static int kitty_test_event_eq(struct kitty_event *a, struct kitty_event *b);
static void kitty_test_print_input(struct kitty_test_case *t);
static void kitty_test_print_event(const char *label, struct kitty_event *k);

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "-t") == 0) {
        return kitty_test();
    }
    return kitty_demo();
}

static int kitty_demo(void) {
    struct kitty_event kitty_ev = {0};
    struct kitty_event *k = &kitty_ev;
    struct tb_init_opts opts = TB_INIT_OPTS_DEFAULT;
    struct tb_event e;
    uint64_t e_count = 0;
    int y = 0;

    opts.fn_extract_esc = kitty_extract_esc;
    opts.fn_extract_esc_udata = &kitty_ev;

    tb_init_ex(&opts);
    tb_set_input_mode(TB_INPUT_ALT);

    tb_sendf("\x1b[>31u"); // enable kitty protocol
    tb_present();

    while (1) {
        tb_poll_event(&e);

        ++e_count;

        if (e.type == TB_EVENT_KEY) {
            tb_printf(0, y++, 0, 0, "%5llu    key: key=%-5u ch=%-3u mod=%-2u (%c)", e_count, e.key, e.ch, e.mod, e.ch ? e.ch : '-');
            if (e.ch == 'q') break;
        } else if (e.type == TB_EVENT_RESIZE) {
            tb_printf(0, y++, 0, 0, "%5llu resize: w=%-4u h=%-4u", e_count, tb_width(), tb_height());
        } else if (e.type == KITTY_EVENT) {
            if (k->keycode == 'q' && k->event_type == KITTY_RELEASE) break;
            tb_printf(0, y++, 0, 0, "%5llu  kitty: key=%-5u mod=%-2u type=%-3u shifted=%-3u base=%-3u text_len=%-3d final=%c",
                e_count,
                k->keycode,
                k->modifiers,
                k->event_type,
                k->shifted_keycode,
                k->base_keycode,
                k->text_len,
                k->final_byte
            );
        } else {
            tb_printf(0, y++, 0, 0, "%5llu  other: type=%u", e_count, e.type);
        }

        tb_present();

        if (y >= tb_height()) {
            y = 0;
            tb_clear();
        }
    }

    tb_sendf("\x1b[<u"); // disable kitty protocol
    tb_present();

    tb_shutdown();

    return 0;
}

static int kitty_test(void) {
    size_t n = sizeof(kitty_tests) / sizeof(*kitty_tests);
    size_t nfail = 0;
    size_t i;
    for (i = 0; i < n; i++) {
        nfail += !kitty_test_one(&kitty_tests[i]);
    }
    printf("Passed %zu out of %zu tests\n", n - nfail, n);
    return nfail ? 1 : 0;
}

static int kitty_test_one(struct kitty_test_case *t) {
    struct kitty_event observed = {0};
    int rv = kitty_test_peek(t, &observed);
    int ok = rv == t->rv && kitty_test_event_eq(&observed, &t->expected);

    printf("%4s rv=%-2d ", ok ? "OK" : "FAIL", rv);
    kitty_test_print_input(t);
    printf("\n");
    if (ok) return 1;

    printf("    expected: rv=%d\n", t->rv);
    kitty_test_print_event("expected", &t->expected);
    kitty_test_print_event("observed", &observed);
    return 0;
}

static int kitty_extract_esc(const char *buf, size_t nbuf, int is_post, struct tb_event *e, size_t *nconsumed, void *udata) {
    struct kitty_event parsed = {0};
    struct kitty_event *k = udata;
    size_t pos = 2;
    int rv;

    if (is_post) return TB_ERR;
    if (memcmp(buf, "\x1b[", nbuf < 2 ? nbuf : 2)) return TB_ERR;
    if (nbuf < 2) return TB_ERR_NEED_MORE;
    if ((rv = kitty_parse(buf, nbuf, &pos, &parsed)) != TB_OK) return rv;

    *k = parsed;
    e->type = KITTY_EVENT;
    *nconsumed = pos;
    return TB_OK;
}

static int kitty_parse(const char *buf, size_t n, size_t *pos, struct kitty_event *k) {
    uint32_t keys[3] = {0};
    uint32_t mods[2] = {0};
    size_t nkeys = 0;
    size_t nmods = 0;
    int rv;

    if ((rv = kitty_fields(buf, n, pos, keys, 3, &nkeys)) != TB_OK) return rv;
    if ((rv = kitty_section(buf, n, pos, mods, 2, &nmods)) != TB_OK) return rv;
    rv = kitty_section(buf, n, pos, k->text, KITTY_MAX_TEXT, &k->text_len);
    if (rv != TB_OK) return rv;
    if (!kitty_is_final(buf[*pos])) return TB_ERR;

    k->final_byte = buf[(*pos)++];
    k->keycode = keys[0] || k->final_byte == 'u' ? keys[0] : 1;
    k->shifted_keycode = keys[1];
    k->base_keycode = keys[2];
    k->modifiers = mods[0] ? mods[0] - 1 : 0;
    k->event_type = mods[1] ? mods[1] : 1;

    return TB_OK;
}

static int kitty_is_final(char c) {
    static const char finals[] = "u~ABCDEFHPQS";
    return memchr(finals, c, sizeof(finals) - 1) != NULL;
}

static int kitty_section(const char *buf, size_t n, size_t *pos, uint32_t *out, size_t max, size_t *count) {
    if (buf[*pos] != ';') return TB_OK;
    ++*pos;
    return kitty_fields(buf, n, pos, out, max, count);
}

static int kitty_fields(const char *buf, size_t n, size_t *pos, uint32_t *out, size_t max, size_t *count) {
    int rv;

    for (*count = 0; *count < max; ++*pos) {
        rv = kitty_number(buf, n, pos, &out[(*count)++]);
        if (rv != TB_OK) return rv;
        if (buf[*pos] != ':') return TB_OK;
    }

    return TB_ERR;
}

static int kitty_number(const char *buf, size_t n, size_t *pos, uint32_t *value) {
    uint32_t digit;

    for (*value = 0; *pos < n; ++*pos) {
        digit = (uint32_t)(buf[*pos] - '0');
        if (digit > 9) return TB_OK;
        if (*value > (UINT32_MAX - digit) / 10) return TB_ERR;
        *value = *value * 10 + digit;
    }

    return TB_ERR_NEED_MORE;
}

static int kitty_test_peek(struct kitty_test_case *t, struct kitty_event *observed) {
    struct kitty_event k = {0};
    struct tb_init_opts opts = TB_INIT_OPTS_DEFAULT;
    struct tb_event e = {0};
    int in[2];
    int rv;

    opts.wfd = open("/dev/null", O_WRONLY);
    if (opts.wfd < 0) return TB_ERR;

    if (pipe(in) != 0) {
        close(opts.wfd);
        return TB_ERR;
    }

    write(in[1], t->input, t->ninput);

    opts.rfd = in[0];
    opts.fn_extract_esc = kitty_extract_esc;
    opts.fn_extract_esc_udata = &k;

    do {
        if ((rv = tb_init_ex(&opts)) != TB_OK) break;
        if ((rv = tb_set_input_mode(TB_INPUT_ALT)) != TB_OK) break;
        rv = tb_peek_event(&e, 0);
    } while (0);

    tb_shutdown();

    close(in[0]);
    close(in[1]);
    close(opts.wfd);

    if (e.type == KITTY_EVENT) *observed = k;
    return rv;
}

static int kitty_test_event_eq(struct kitty_event *a, struct kitty_event *b) {
    return a->keycode == b->keycode
        && a->shifted_keycode == b->shifted_keycode
        && a->base_keycode == b->base_keycode
        && a->modifiers == b->modifiers
        && a->event_type == b->event_type
        && a->final_byte == b->final_byte
        && a->text_len == b->text_len
        && !memcmp(a->text, b->text, a->text_len * sizeof(*a->text));
}

static void kitty_test_print_input(struct kitty_test_case *t) {
    size_t i;
    for (i = 0; i < t->ninput; i++) {
        unsigned char c = (unsigned char)t->input[i];
        printf(c > 0x20 && c < 0x7f ? "%c" : "\\x%02x", c);
    }
}

static void kitty_test_print_event(const char *label, struct kitty_event *k) {
    size_t i;
    printf("    %s: key=%u shifted=%u base=%u mod=%u type=%u final=%c text=",
        label,
        k->keycode,
        k->shifted_keycode,
        k->base_keycode,
        k->modifiers,
        k->event_type,
        k->final_byte ? k->final_byte : '-'
    );
    for (i = 0; i < k->text_len; i++) {
        printf(i ? ":%u" : "%u", k->text[i]);
    }
    printf("\n");
}
