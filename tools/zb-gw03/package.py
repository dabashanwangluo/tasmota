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
    for marker in (suffix, '关于项目', '人在旅途', 'GPL-3.0-only', 'gw-about',
                   "href='https://github.com/dabashanwangluo/tasmota'", "href='https://github.com/arendst/tasmota'",
                   'zb-gw03-cn', 'ZB-GW03-V1.4', 'gw-state', 'gm-graph', '最近上报',
                   'DBS-IOT-%06X-%08X', 'dabashan_%06X', 'DBS_%06X', 'Dabashan', '设备列表', '设备加入', 'gwModel', 'gw-up', '设备管理', 'IEEE', '确认删除', '启用并重启', 'gw-records', 'gw-credit', 'gwReview', 'gwDelay', 'gwSignal', 'gwFresh', 'gwEdit', '语言播报器', '电源开关', 'gw-pres', '在线', '离线', 'data:image/svg+xml;base64,', '正在刷新网络拓扑', '已移除本地记录', '切换主题并重启',
                   '打开网关管理', '已保存，连接尚未确认', 'gw-rail', 'gw-tabs', 'gwFind', '网关概览', 'gw-mqtt', 'gwpart', 'gw-tools', '保存连接并重启', '推荐设备主题',
                   'ntp.aliyun.com', 'ntp.tencent.com', 'ntp1.aliyun.com'):
        require(marker.encode() in data, '缺少固件标记 ' + marker)
    for endpoint in (b'unpkg.com', b'vis-network', b'thelastoutpostworkshop.github.io',
                     b'cdn.jsdelivr.net', b'cdnjs.cloudflare.com', b'www.gstatic.com/charts'):
        require(endpoint not in data, '检测到远程页面依赖 ' + endpoint.decode())
    headers = sorted((SOURCE / 'html_uncompressed').glob('HTTP_HEAD_STYLE_GW03*.h'))
    require(len(headers) >= 14, '网关样式分块缺失')
    for header in headers:
        css = (SOURCE / 'html_compressed' / header.name).read_text(encoding='utf-8')
        digest = sha256(header.read_text(encoding='utf-8').encode()).hexdigest()
        require(digest in css, f'请重新压缩 {header.name}')
        payload = bytes.fromhex(''.join(re.findall(r'\\x([0-9a-fA-F]{2})', css)))
        require(payload and payload in data, f'固件缺少样式 {header.name}')



def main():
    release, suffix = version()
    data, limit = BIN.read_bytes(), app_limit()
    validate(data, suffix, limit)
    require(b'web_r11' not in data, '包含本机管理密码的专用包不得放入发布目录')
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
