<?php
declare(strict_types=1);

$libc = FFI::cdef(
    'int memfd_create(const char *name, unsigned int flags);' .
    'int close(int fd);'
);
$ttyin = $libc->memfd_create('ttyin', 0);
$ttyout = $libc->memfd_create('ttyout', 0);

$fttyin = fopen("php://fd/$ttyin", 'w');
$fttyin_write = function ($s) use (&$fttyin) {
    $nbytes = fwrite($fttyin, $s);
    fseek($fttyin, $nbytes * -1, SEEK_END);
};

$esc2str = function($str) {
    return preg_replace_callback(
        '/[^\x21-\x7e]/',
        fn ($m) => sprintf('<%s>', dechex(ord($m[0]))),
        $str
    );
};

$o = $test->ffi->new('struct tb_init_opts');
$size = FFI::sizeof($o);
FFI::memset($o, 0, $size);
$o->size = $size;
$o->rfd = $ttyin;
$o->wfd = $ttyout;
$o->fn_extract_esc = function ($buf, $nbuf, $is_post, $e, $nconsumed, $udata) use ($test, $esc2str) {
    $err = $test->defines['TB_ERR'];
    if (!$is_post) return $err;

    //         0      1      2      3      4      5      6      7
    //         \x1b   [      4      ;      <h>    ;      <w>    t
    $tokens = [false, false, false, false, false, false, false, false];
    $token_i = 0;

    for ($i = 0; $i < $nbuf && $token_i < count($tokens); $i++) {
        $c = substr($buf, $i, 1);
        $n = ord($c);
        $init_token_i = $token_i;
        switch ($token_i) {
            case 0: if (!($tokens[$token_i++] = $n === 0x1b)) return $err; break;
            case 1: if (!($tokens[$token_i++] = $c === '['))  return $err; break;
            case 2: if (!($tokens[$token_i++] = $c === '4'))  return $err; break;
            case 3:
            case 5: if (!($tokens[$token_i++] = $c === ';'))  return $err; break;
            case 7: if (!($tokens[$token_i++] = $c === 't'))  return $err; break;
            case 4:
            case 6: if (!($n >= 0x30 && $n <= 0x39)) {
                        if ($tokens[$token_i] === false) return $err;
                        $i--; // Rewind
                        $token_i++;
                    } else {
                        $tokens[$token_i] = ((int)$tokens[$token_i] * 10) + ($n - 0x30);
                    }
                    break;
        }
    }

    if ($tokens[7]) {
        $nconsumed[0] = $i;
        $e->type = $test->defines['TB_EVENT_CUSTOM'];
        $e->h = (int)$tokens[4];
        $e->w = (int)$tokens[6];
        return $test->defines['TB_OK'];
    }

    return $test->defines['TB_ERR_NEED_MORE'];
};

$test->ffi->tb_init_ex(FFI::addr($o));
$test->ffi->tb_set_input_mode($test->defines['TB_INPUT_ALT']);

// Test custom event
$esc = "\x1b[4;768;1024t";
$esc_len = strlen($esc);
$event = $test->ffi->new('struct tb_event');
$results = [];
for ($i = 0; $i < $esc_len; $i++) {
    $esc_byte = substr($esc, $i, 1);
    $fttyin_write($esc_byte);

    FFI::memset(FFI::addr($event), 0, FFI::sizeof($event));
    $rv = $test->ffi->tb_peek_event(FFI::addr($event), 1000);

    $esc_so_far = substr($esc, 0, $i + 1);
    $is_full = $i == $esc_len - 1;

    $result = sprintf(
        '%20s %-5s rv=%-2d w=%-4d h=%-4d type=%-6s',
        $esc2str($esc_so_far),
        $is_full ? 'full' : '-',
        $rv,
        $event->w,
        $event->h,
        ($event->type & $test->defines['TB_EVENT_CUSTOM']) ? 'custom' : "{$event->type}"
    );

    fwrite(STDERR, "{$result}\n");
    $results[] = $result;
}

// Ensure we can read something after the custom event
$fttyin_write('x');
FFI::memset(FFI::addr($event), 0, FFI::sizeof($event));
$rv = $test->ffi->tb_peek_event(FFI::addr($event), 1000);
$results[] = sprintf(
    '%20s %-5s rv=%-2d ch=%s',
    'read_x', ' ',
    $rv,
    $esc2str(chr($event->ch))
);

// Shutdown
fclose($fttyin);
$libc->close($ttyin);
$libc->close($ttyout);
$test->ffi->tb_shutdown();

// Render
$test->ffi->tb_init();
$y = 0;
foreach ($results as $result) {
    $test->ffi->tb_printf(0, $y++, 0, 0, "%s", $result);
}
$test->ffi->tb_present();
$test->screencap();
