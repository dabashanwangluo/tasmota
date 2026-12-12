#!/usr/bin/env python3
"""Check the GW03 styles using the firmware's decoder. Requires Python 3.8+ and C++17."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory


def require(valid, message):
    if not valid:
        raise SystemExit(message)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path, help='Tasmota source root')
    cli.add_argument('--firmware', type=Path, help='also locate each compressed payload in a local .bin')
    args = cli.parse_args()
    root = args.root.resolve()
    src = root / 'tasmota'
    decoder = root / 'lib/default/Unishox-Tasmota-1.0/src'
    web = (src / 'tasmota_xdrv_driver/xdrv_01_9_webserver.ino').read_text(encoding='utf-8')
    image = args.firmware.read_bytes() if args.firmware else None
    pattern = 'HTTP_HEAD_STYLE_GW03*.h'
    raw = {p.name for p in (src / 'html_uncompressed').glob(pattern)}
    compressed = {p.name for p in (src / 'html_compressed').glob(pattern)}
    require(raw and raw == compressed, f'Missing or unmatched GW03 headers {raw ^ compressed}')
    includes, tests = [], []
    for name in sorted(raw):
        key = Path(name).stem
        require(re.fullmatch(r'\w+', key, re.ASCII), f'Invalid header name {name}')
        for folder in ('html_uncompressed', 'html_compressed'):
            path = f'{folder}/{name}'
            require(re.search(r'^\s*#\s*include\s+"(?:\./)?' + re.escape(path) + '"', web, re.M),
                    f'Web server missing include {path}')
            includes.append(f'#include "{path}"')
        require(re.search(r'\bWSContentSendRaw_P\(\s*' + key + r'\s*\)', web),
                f'Web server missing raw send for {key}')
        # compress_html hashes the UTF-8 header after normalizing CRLF.
        plain = (src / 'html_uncompressed' / name).read_text(encoding='utf-8')
        header = (src / 'html_compressed' / name).read_text(encoding='utf-8')
        require('// input sha256: ' + sha256(plain.encode()).hexdigest() in header,
                f'Stale compressed header {name}')
        require(re.search(r'^#define\s+' + key + r'\s+Decompress\(' + key +
                          r'_COMPRESSED,\s*' + key + r'_SIZE\)\.c_str\(\)', header, re.M),
                f'Missing decoder macro {key}')
        if image is not None:
            data = bytes.fromhex(''.join(re.findall(r'\\x([0-9A-Fa-f]{2})', header)))
            require(data and data in image, f'Firmware missing {key}')
        # The macro shadows the plain C++ string. Expose it for the byte comparison.
        includes.append(f'#undef {key}')
        tests.append(f'  ok &= check("{key}", {key}, {key}_COMPRESSED, {key}_SIZE);')

    with TemporaryDirectory(prefix='gw03-css-') as d:
        tmp = Path(d)
        (tmp / 'pgmspace.h').write_text(
            '#define PROGMEM\n#define pgm_read_byte(p) (*(const uint8_t*)(p))\n'
            '#define pgm_read_word(p) (*(const uint16_t*)(p))\n', encoding='utf-8')
        (tmp / 'styles.inc').write_text('\n'.join(includes) + '\n', encoding='utf-8')
        (tmp / 'checks.inc').write_text('\n'.join(tests) + '\n', encoding='utf-8')
        test = Path(__file__).resolve().with_name('styles_harness.cpp')
        env = dict(os.environ, TMPDIR=d, CLANG_MODULE_CACHE_PATH=str(tmp / 'modules'))
        exe = tmp / 'styles_test'
        subprocess.run([env.get('CXX', 'c++'), '-std=c++17', '-I', d, '-I', str(src),
                        '-I', str(decoder), str(test), str(decoder / 'unishox.cpp'),
                        '-o', str(exe)], check=True, cwd=d, env=env)
        require(subprocess.run([str(exe)], cwd=d, env=env).returncode == 0,
                'GW03 style round trip failed')
    print(f'PASS {len(raw)} GW03 style blocks' + (' and firmware payloads' if image is not None else ''))


if __name__ == '__main__':
    main()
