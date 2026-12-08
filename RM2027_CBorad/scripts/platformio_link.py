"""Keep the C board's PlatformIO link compatible with CubeMX and GNU ld 2.29."""
from pathlib import Path

Import("env")

# PlatformIO's bare-metal builder passes build_flags to the C compiler.
# The GCC link driver also needs the ABI flags to select hard-float libraries.
env.AppendUnique(LINKFLAGS=["-mfpu=fpv4-sp-d16", "-mfloat-abi=hard"])

# Old GNU ld cannot parse CubeMX's optional READONLY section attribute.
# Derive the compatible script from the current CubeMX memory map on each build.
project = Path(env.subst("$PROJECT_DIR"))
build = Path(env.subst("$BUILD_DIR"))
source = project / "STM32F407IGHX_FLASH.ld"
target = build / "STM32F407IGHX_FLASH.pio.ld"
script = source.read_text().replace(" (READONLY) :", " :")
build.mkdir(parents=True, exist_ok=True)
if not target.exists() or target.read_text() != script:
    target.write_text(script)
env.Replace(LDSCRIPT_PATH=str(target))
env.BoardConfig().update("build.ldscript", str(target))
env.Depends("$BUILD_DIR/${PROGNAME}.elf", str(source))
