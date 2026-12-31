#include <assert.h>
#include <pty.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>

#include "termbox2.h"

static int peek(struct tb_event *event) {
    return tb_peek_event(event, 5000);
}

static void test_eof(int (*next)(struct tb_event *)) {
    int input[2], master, slave;
    struct winsize size = {.ws_row = 24, .ws_col = 80};
    struct tb_event event;

    assert(pipe(input) == 0);
    assert(openpty(&master, &slave, NULL, NULL, &size) == 0);
    assert(tb_init_rwfd(input[0], slave) == TB_OK);
    assert(tb_peek_event(&event, 10) == TB_ERR_NO_EVENT);

    assert(write(input[1], "AB", 2) == 2);
    close(input[1]);
    assert(next(&event) == TB_OK);
    assert(event.type == TB_EVENT_KEY && event.ch == 'A');
    assert(next(&event) == TB_OK);
    assert(event.type == TB_EVENT_KEY && event.ch == 'B');

    int rv = next(&event);
    assert(rv == TB_ERR_EOF);
    assert(strcmp(tb_strerror(rv), "End of input") == 0);
    assert(next(&event) == TB_ERR_EOF);

    raise(SIGWINCH);
    assert(next(&event) == TB_OK);
    assert(event.type == TB_EVENT_RESIZE);

    tb_shutdown();
    close(input[0]);
    close(slave);
    close(master);
}

int main(void) {
    test_eof(tb_poll_event);
    test_eof(peek);
    return 0;
}
