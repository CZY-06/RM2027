"""两种烧录方式共用的 OpenOCD 定位和探针序列号校验。"""
import os
import re
import shutil
from pathlib import Path


def validate_serial(serial):
    if not re.fullmatch(r"[A-Za-z0-9_-]+", serial or ""):
        raise ValueError("DAP 序列号无效")
    return serial


def openocd_command():
    """优先使用 PATH 中的 OpenOCD，其次使用 PlatformIO 随附的程序和脚本。"""
    system = shutil.which("openocd")
    if system:
        return [system]
    core = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio"))
    packages = Path(os.environ.get("PLATFORMIO_PACKAGES_DIR", core / "packages"))
    tool = packages / "tool-openocd"
    program, scripts = tool / "bin/openocd", tool / "openocd/scripts"
    if os.access(program, os.X_OK) and (scripts / "target/stm32f4x.cfg").is_file():
        return [str(program), "-s", str(scripts)]
    raise OSError("未找到 OpenOCD，请安装 PlatformIO 的 tool-openocd 或将 openocd 加入 PATH")
