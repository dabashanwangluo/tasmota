"""Validate a ZB-GW03 OTA build and export it under 发布/<upstream>-rN/."""
from hashlib import md5, sha256
from pathlib import Path
import re
import struct

ROOT = Path(__file__).resolve().parents[2]
TARGET = 'tasmota32-zb-gw03-cn'
BUILD = ROOT / '.pio/build' / TARGET
SOURCE = ROOT / 'tasmota'
BIN = ROOT / 'build_output/firmware' / (TARGET + '.bin')


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def version():
    header = (SOURCE / 'include/tasmota_version.h').read_text(encoding='utf-8')
    value = int(re.search(r'TASMOTA_VERSION\s*=\s*(0x[\da-fA-F]+)', header)[1], 16)
    values = list(value.to_bytes(4, 'big'))
    base = '.'.join(map(str, values if values[3] else values[:3]))
    config = (SOURCE / 'include/tasmota_configurations_ESP32.h').read_text(encoding='utf-8')
    suffix = re.search(r'#define\s+ZB_GW03_REVISION\s+"(-r[1-9]\d*)"', config)[1]
    return base + suffix, suffix


def app_limit():
    table = (BUILD / 'partitions.bin').read_bytes()
    entries = {}
    for i in range(0, len(table), 32):
        magic, kind, sub, offset, size, name, _ = struct.unpack_from('<HBBII16sI', table, i)
        if magic == 0xebeb:
            require(md5(table[:i]).digest() == table[i + 16:i + 32], '分区表 MD5 错误')
            break
        require(magic == 0x50aa, '分区表标志错误')
        entries[name.rstrip(b'\0')] = (kind, sub, offset, size)
    else:
        raise SystemExit('缺少分区表校验记录')
    require(entries.get(b'app0') == (0, 16, 0xe0000, 0x2d0000) and
            entries.get(b'safeboot') == (0, 0, 0x10000, 0xd0000) and
            entries.get(b'spiffs') == (1, 130, 0x3b0000, 0x50000), '请核对 4 MB SafeBoot 分区')
    # Match the page alignment and one-sector reserve in HandleUploadLoop.
    return (entries[b'app0'][3] - 0x1000) & ~0xfff


def validate(data, suffix, limit):
    require(32 < len(data) <= limit, '升级包超过本版分区的网页上传上限，或文件不完整')
    require(data[0] == 0xe9 and data[12:14] == b'\0\0' and data[23] == 1,
            '需要 ESP32 应用镜像，请勿使用 factory 镜像')
    require(sha256(data[:-32]).digest() == data[-32:], '镜像内置 SHA-256 不匹配')
    require(data == (BUILD / 'firmware.bin').read_bytes(), '编译目录和导出文件不一致')
    for marker in (suffix, 'zb-gw03-cn', 'ZB-GW03-V1.2', 'gw-state', 'gm-graph', '最近上报',
                   'DBS-IOT-%06X-%08X', 'dabashan_%06X', 'dabashans', '切换主题并重启',
                   '打开网关管理', '已保存，连接尚未确认', 'gw-mesh',
                   'ntp.aliyun.com', 'ntp.tencent.com', 'ntp1.aliyun.com'):
        require(marker.encode() in data, '缺少固件标记 ' + marker)
    for endpoint in (b'unpkg.com', b'vis-network', b'thelastoutpostworkshop.github.io',
                     b'cdn.jsdelivr.net', b'cdnjs.cloudflare.com', b'www.gstatic.com/charts'):
        require(endpoint not in data, '检测到远程页面依赖 ' + endpoint.decode())
    css = (SOURCE / 'html_compressed/HTTP_HEAD_STYLE_GW03.h').read_text(encoding='utf-8')
    payload = bytes.fromhex(''.join(re.findall(r'\\x([0-9a-fA-F]{2})', css)))
    require(payload and payload in data, '网页资源与本次构建不一致')


def main():
    release, suffix = version()
    data, limit = BIN.read_bytes(), app_limit()
    validate(data, suffix, limit)
    folder = ROOT / '发布' / release
    dest = folder / f'{TARGET}-{release}.bin'
    require(not dest.exists() or dest.read_bytes() == data, '同名发布已存在且内容不同，请先递增修订号')
    folder.mkdir(parents=True, exist_ok=True)
    dest.write_bytes(data)
    digest = sha256(data).hexdigest()
    (folder / 'SHA256SUMS.txt').write_bytes(f'{digest}  {dest.name}\n'.encode('ascii'))
    print(dest.relative_to(ROOT))
    print(f'文件 {len(data):,} 字节，网页上限 {limit:,} 字节，余量 {limit-len(data):,} 字节')
    print(digest)


if __name__ == '__main__':
    main()
