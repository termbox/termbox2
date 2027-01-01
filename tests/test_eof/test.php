<?php
declare(strict_types=1);

$libc = FFI::cdef(
    'struct winsize { uint16_t ws_row, ws_col, ws_xpixel, ws_ypixel };' .
    'int openpty(int *m, int *s, char *n, void *t, struct winsize *w);' .
    'int pipe(int fd[2]);' .
    'int raise(int signum);' .
    'int write(int fd, void *b, size_t n);' .
    'int close(int fd);'
);

$rvs = [];

$master = $test->ffi->new('int');
$slave = $test->ffi->new('int');
$pipe = $test->ffi->new('int[2]');
$wsize = $libc->new('struct winsize');
$wsize->ws_row = 24;
$wsize->ws_col = 80;
$event = $test->ffi->new('struct tb_event');

// Make a pipe
$rvs['make_pipe'] = $libc->pipe($pipe);

// Init termbox with a pty
$rvs['make_pty'] = $libc->openpty(FFI::addr($master), FFI::addr($slave), null, null, FFI::addr($wsize));
$rvs['tb_init_rwfd'] = $test->ffi->tb_init_rwfd($pipe[0], $slave->cdata);

// Expect no event here
$rvs['read0_none'] = $test->ffi->tb_peek_event(FFI::addr($event), 10);

// Write "AB" to the pty, then close it
$rvs['write_to_pty'] = $libc->write($pipe[1], "AB", 2);
$rvs['close_pty'] = $libc->close($pipe[1]);

// First two reads should be key events
$rvs['read1_ok'] = $test->ffi->tb_peek_event(FFI::addr($event), 2000);
$rvs['read1_A'] = "type={$event->type} ch={$event->ch}";
$rvs['read2_ok'] = $test->ffi->tb_peek_event(FFI::addr($event), 2000);
$rvs['read2_B'] = "type={$event->type} ch={$event->ch}";

// These should return EOF errors
$rvs['read3_eof'] = $test->ffi->tb_peek_event(FFI::addr($event), 2000);
$rvs['read4_eof'] = $test->ffi->tb_peek_event(FFI::addr($event), 2000);

// Resize should still work
$rvs['raise'] = $libc->raise(28); // SIGWINCH (resize)
$rvs['read5_ok'] = $test->ffi->tb_peek_event(FFI::addr($event), 2000);
$rvs['read5_resize'] = "type={$event->type}";

// Cleanup
$test->ffi->tb_shutdown();
$libc->close($pipe[0]);
$libc->close($slave->cdata);
$libc->close($master->cdata);

// Render `rvs`
$test->ffi->tb_init();
$y = 0;
foreach ($rvs as $what => $rv) {
    $test->ffi->tb_printf(0, $y++, 0, 0, "%16s: %s", $what, "$rv");
}
$test->ffi->tb_present();
$test->screencap();
