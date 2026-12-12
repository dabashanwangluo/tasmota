#!/usr/bin/env python3
"""使用固件的设备表、读写路径和定时维护逻辑做主机离线回归。"""
import argparse
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

here = Path(__file__).resolve().parent


def source(suffix):
    return (driver / f"xdrv_23_zigbee_{suffix}.ino").read_text(encoding="utf-8")


def section(src, first, last="\n}"):
    pos = src.index(first)
    return src[pos:src.index(last, pos) + len(last)]


def before(src, first, last):
    return section(src, first, last)[:-len(last)]


def unit():
    dev, impl, data, storage, parser = map(source, (
        "2_devices", "2a_devices_impl", "4b_data", "4c_devices", "8_parsers"))
    harness = (here / "devices_harness.cpp").read_text(encoding="utf-8")
    parts = {
        "GW_CLASSES": (
            section(dev, "#ifndef ZIGBEE_SAVE_DELAY_SECONDS", "kZigbeeSaveDelaySeconds = ZIGBEE_SAVE_DELAY_SECONDS;"),
            section(dev, "enum class Z_no_advertize", "\n};"),
            before(dev, "class Z_EP_Name {", "  // Publish endpoint names") + "};",
            before(dev, "const size_t endpoints_max", "  // If light, returns"),
            section(dev, "  static void setStringAttribute(", "\n};"),
            section(dev, "typedef void (*Z_DeviceTimer)", "} Z_Deferred;"),
            section(dev, "class Z_Devices {", "\n};").replace("private:", "public:"),
            section(dev, "Z_Devices zigbee_devices{};", "uint16_t localShortAddr = 0;")),
        "GW_IMPL": (
            before(impl, "Z_Device & Z_Devices::devicesAt(", "// Clear the router flag"),
            before(impl, "void Z_Device::clearEndpoints(", "void Z_Devices::deviceHasNoBattery"),
            section(impl, "void Z_Devices::resetTimersForDevice("),
            section(impl, "void Z_Devices::setTimer("),
            section(impl, "void Z_Devices::dirty("),
            section(impl, "void Z_Devices::clean("),
            section(impl, "#ifdef FIRMWARE_ZB_GW03\nvoid Z_SendIEEEAddrReq(", "\n#endif")),
        "GW_STORAGE": (
            section(data, "int32_t hydrateDeviceWideData("),
            section(data, "bool hydrateDeviceData("),
            section(data, "int32_t hydrateSingleDeviceData("),
            section(data, "void Gw03TagSnapshot("),
            section(storage, "bool hibernateDeviceConfiguration("),
            section(storage, "SBuffer hibernateDevice("),
            section(storage, "bool hibernateDevices(Univ_Write_File & write_data) {"),
            section(storage, "void saveZigbeeDevices("),
            section(impl, "void Z_Devices::runTimer("),
            section(storage, "const char * hydrateSingleString("),
            section(storage, "void hydrateSingleDevice("),
            section(storage, "bool loadZigbeeDevices(")),
        "GW_REPLY": (
            before(parser, "int32_t Z_ReceiveIEEEAddr(", "    // Ping response") + "} return -1; }",),
    }
    for key, lines in parts.items():
        assert harness.count("//" + key) == 1
        harness = harness.replace("//" + key, "\n".join(lines))
    return harness


if __name__ == "__main__":
    options = argparse.ArgumentParser(description=__doc__)
    options.add_argument("root", nargs="?", type=Path, default=here.parents[1], help="含 tasmota 子目录的源码路径")
    options.add_argument("--sanitize", action="store_true")
    args = options.parse_args()
    root = args.root.resolve()
    driver = root / "tasmota/tasmota_xdrv_driver"
    flags = [os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
             "-Wno-unused-parameter", "-Wno-unused-const-variable", "-DUSE_ZIGBEE_EZSP",
             "-I", str(root / "lib/default/TasmotaLList/src"),
             "-I", str(root / "lib/default/Ext-printf/src")]
    if args.sanitize:
        flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                  "-fno-omit-frame-pointer", "-g"]
    with TemporaryDirectory(prefix="gw03-devices-", dir=here) as tmp:
        cpp, binary = Path(tmp) / "test.cpp", Path(tmp) / "test"
        cpp.write_text(unit(), encoding="utf-8")
        for custom in (False, True):
            extra = ["-DFIRMWARE_ZB_GW03", "-DUSE_UFILESYS", "-DUSE_ZIGBEE_EEPROM"] if custom else []
            subprocess.run(flags + extra + [str(cpp), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
