"""One-DAP updater for the paired C boards. SWD on lower, CAN1 to upper."""
import argparse
import re
import struct
import subprocess
import sys
import time
import zlib

import can_update as iap

BUILD = iap.ROOT / ".pio/auto-build"
OUT = iap.ROOT / ".pio/auto-images"
ENTER, RUN, CHECK = 0x41555434, 0x52554E34, 0x43484B34


def build_pair():
    subprocess.run(["pio", "run", "-s", "-j", "2", "-c", "CanUpdate/auto.ini"],
                   cwd=iap.ROOT, timeout=240, check=True)
    iap.pack(BUILD, OUT)
    image = iap.load(OUT / "upper.iap")
    if image[0x1f8:0x1fc] != b"AUT4":
        raise ValueError("上板应用不支持自动升级，已停止")
    return image


def probe(ports, serial, preferred=None):
    matches = [p for p in ports if (p.vid, p.pid) == (0xfaed, 0x4870)]
    if not matches:
        raise OSError("未检测到 Horco DAP 串口，请检查 USB 连接")
    available = ", ".join(p.serial_number or "无序列号" for p in matches)
    if serial is None and len(matches) > 1:
        serial = preferred
    if serial is not None:
        matches = [p for p in matches if p.serial_number == serial]
        if not matches:
            raise OSError(f"找不到 DAP {serial}，已连接 {available}，可用 --serial 指定")
    if len(matches) != 1:
        raise OSError(f"检测到多只 DAP（{available}），请用 --serial 指定目标")
    dap = matches[0]
    if not re.fullmatch(r"[A-Za-z0-9_-]+", dap.serial_number or ""):
        raise ValueError("DAP 序列号无效")
    return dap


def swd(dap, commands):
    subprocess.run(["openocd", "-f", "interface/cmsis-dap.cfg", "-c",
                    f"adapter serial {dap.serial_number}; transport select swd",
                    "-f", "target/stm32f4x.cfg", "-c",
                    "stm32f4x.cpu configure -event examine-end {}; "
                    "gdb_port disabled; tcl_port disabled; telnet_port disabled; "
                    "init; " + commands + "; shutdown"],
                   cwd=OUT, check=True, timeout=180)


def guard(upper):
    # Require an existing role-specific bootloader. Never provision a blank board.
    tags = (b"BUP3", b"BUP4") if upper else (b"BLO2",)
    wrong = " && ".join(f"$tag != {int.from_bytes(t, 'little'):#x}" for t in tags)
    return ("set tag [lindex [read_memory 0x080001fc 32 1] 0]; "
            f"if {{{wrong}}} {{error \"Wrong board or bootloader, stopped\"}}; "
            "if {[lindex [read_memory 0x1fff7a22 16 1] 0] != 1024} "
            "{error \"Unexpected flash size\"}; ")


def setup_upper(dap, image):
    # Only touch the boot and active sectors. Leave staging and the entire tail alone.
    raw = (OUT / "upper-factory.bin").read_bytes()[:0x10200 + len(image)]
    if raw[0x10200:] != image or raw[:0x10000] != (
            BUILD / "boot_upper/firmware.bin").read_bytes().ljust(0x10000, b"\xff"):
        raise ValueError("上板安装包与本次构建不匹配")
    (OUT / "upper-setup.bin").write_bytes(raw)
    swd(dap, guard(True) +
        "if {[lindex [read_memory 0x0808000c 32 1] 0] == 0x31444e50 && "
        "[lindex [read_memory 0x08080010 32 1] 0] == 0xffffffff} "
        "{error \"Pending install, reset upper before setup\"}; "
        "reset halt; flash write_image erase upper-setup.bin 0x08000000 bin; "
        "verify_image upper-setup.bin 0x08000000 bin; reset run")
    print("上板安装并校验完成。下一步请用下板 DAP 运行 ./flash。")


def update_upper(port, image):
    # Wait out the SWD reset transient, then use only fresh beacons.
    time.sleep(0.30)
    port.reset_input_buffer()
    try:
        iap.wait_ready(port, seconds=3)
    except TimeoutError as exc:
        raise TimeoutError("下板未发出就绪信号，请检查下板 UART1 和串口占用") from exc
    crc = zlib.crc32(image)
    print("下板已就绪，正在通过 CAN1 唤起上板…", flush=True)
    try:
        iap.request(port, iap.HELLO, ENTER, iap.BASE)
    except OSError as exc:
        raise OSError(f"未收到自动升级握手，请检查 CAN1 和上板 setup。{exc}") from exc
    changed = iap.upload(port, image)
    print("上板安装已校验" if changed else "上板版本相同，已跳过擦写", flush=True)
    try:
        iap.request(port, iap.HELLO, RUN, crc)
    except TimeoutError:
        # The final reset may have raced its ACK. Only the running app can pass CHECK.
        print("未收到重启确认，正在核对上板应用…", flush=True)
    time.sleep(3.6)  # Upper bootloader waits 3 s before starting the application.
    try:
        iap.request(port, iap.HELLO, CHECK, crc)
    except OSError as exc:
        raise OSError(f"上板应用尚未确认运行，下板未擦写。{exc}") from exc
    print(f"上板应用已响应，CRC32 {crc:08x}", flush=True)


def finish_lower(dap):
    raw = (OUT / "lower-app.bin").read_bytes()
    tag, n, crc = struct.unpack_from("<III", raw)
    if tag != iap.TAGS["lower"] or len(raw) != 512 + n or zlib.crc32(raw[512:]) != crc:
        raise ValueError("下板应用包损坏")
    iap.validate(raw[512:], "lower")
    # The bootloader is already installed. Never include it in a daily write.
    swd(dap, guard(False) +
        "reset halt; set hdr [read_memory 0x08010000 32 3]; "
        f"if {{[lindex $hdr 0] != {tag:#x} || [lindex $hdr 1] != {n} || "
        f"[lindex $hdr 2] != {crc:#x}}} {{"
        "flash write_image erase lower-app.bin 0x08010000 bin"
        "} else {echo LOWER_ALREADY_CURRENT}; "
        "verify_image lower-app.bin 0x08010000 bin; reset run; sleep 3200; "
        "if {[lindex [read_memory 0xe000ed08 32 1] 0] != 0x08010200} "
        "{error \"Lower application did not start\"}")
    print(f"下板应用校验完成，已跳转，CRC32 {crc:08x}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", nargs="?", default="update",
                        choices=("setup", "update", "check"))
    parser.add_argument("--serial", help="CMSIS-DAP serial number")
    args = parser.parse_args()
    image = build_pair()
    if args.action == "check":
        return
    import serial
    from serial.tools.list_ports import comports
    config = iap.ROOT / ".flash-lower"
    preferred = None
    if args.action == "update" and args.serial is None and config.is_file():
        preferred = config.read_text().strip() or None
    dap = probe(comports(), args.serial, preferred)
    print(f"DAP {dap.serial_number}  {dap.device}", flush=True)
    if args.action == "setup":
        setup_upper(dap, image)
        return
    with serial.Serial(dap.device, 115200, timeout=0.05, write_timeout=1,
                       exclusive=True) as port:
        swd(dap, guard(False) + "reset run")
        update_upper(port, image)
    finish_lower(dap)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.SubprocessError, ImportError) as exc:
        sys.exit(f"升级未完成，请保持执行机构断电。{exc}")
