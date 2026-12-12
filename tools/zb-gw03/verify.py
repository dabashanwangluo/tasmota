"""Compile selected production functions with offline mocks. No firmware or serial I/O."""
import os
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

if len(sys.argv) != 2:
    raise SystemExit("python3 verify.py /path/to/Tasmota")
root = Path(sys.argv[1]).resolve()
driver = root / 'tasmota' / 'tasmota_xdrv_driver'
here = Path(__file__).resolve().parent

def source(suffix):
    return (driver / ('xdrv_23_zigbee_' + suffix + '.ino')).read_text(encoding='utf-8')

def between(src, start, stop):
    i = src.index(start)
    return src[i:src.index(stop, i) + len(stop)]

dev, parser, serial = map(source, ('2_devices', '8_parsers', '9_serial'))
impl = source('2a_devices_impl')
clock = (root / 'tasmota/tasmota_support/support.ino').read_text(encoding='utf-8')
support = (here / 'harness.cpp').read_text(encoding='utf-8')
for marker, part in {
    'GW_TIMER_TYPES': between(dev, 'typedef void (*Z_DeviceTimer)', '} Z_Deferred;'),
    'GW_TIMER_DEFS': between(impl, 'void Z_Devices::resetTimersForDevice(', '\n}') + '\n' +
                      between(impl, 'void Z_Devices::setTimer(', '\n}') + '\n' +
                      between(impl, 'void Z_Devices::runTimer(', '\n}') + '\n' +
                      between(parser, 'void Z_PublishAttributes(uint16_t shortaddr', '\n}'),
    'GW_CLOCK': between(clock, 'inline int32_t TimeDifference(uint32_t prev', 'return TimePassedSince(timer) >= 0;\n}'),
    'GW_PENDING': between(dev, '#ifdef FIRMWARE_ZB_GW03\n  // Only keep', '\n#endif'),
    'GW_INCOMING': between(parser, 'void Z_IncomingMessage(class ZCLFrame &zcl_received) {', '\n}'),
    'GW_PUBLISH_NOW': between(impl, 'void Z_Devices::jsonPublishNow(', '\n}'),
    'GW_PUBLISH_FLUSH': between(impl, 'void Z_Devices::jsonPublishFlush(', '\n}'),
    'GW_SERIAL_CONST': between(serial, '#ifdef USE_ZIGBEE_EZSP\nconst uint32_t ZIGBEE_BUFFER_SIZE', 'escape byte'),
    'GW_SERIAL_READ': between(serial, 'void ZigbeeInputLoop(void) {', '\n}'),
    'GW_SERIAL_INIT': between(serial, 'void ZigbeeInitSerial(void)', '\n}'),
}.items():
    assert support.count('//' + marker) == 1
    support = support.replace('//' + marker, part)
with TemporaryDirectory(prefix='gw03-test-', dir=here) as tmp:
    path = Path(tmp)
    unit = path / 'test.cpp'
    unit.write_text(support, encoding='utf-8')
    for custom in (False, True):
        args = [os.environ.get('CXX', 'c++'), '-std=c++17', '-Wall', '-Wextra',
                '-Werror', '-Wno-unused-parameter', '-DESP32', '-DUSE_ZIGBEE_EZSP',
                '-I', str(root / 'lib/default/TasmotaLList/src')]
        if custom:
            args.append('-DFIRMWARE_ZB_GW03')
        exe = path / 'test'
        subprocess.run(args + [str(unit), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
