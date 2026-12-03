#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IDE="${STM32CUBEIDE_DIR:-/c/ST/STM32CubeIDE_1.13.0/STM32CubeIDE}"
GCC_DIR="$(ls -d "$IDE"/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin 2>/dev/null | head -n1)"
if [ -z "$GCC_DIR" ] && command -v arm-none-eabi-gcc >/dev/null 2>&1; then
  GCC_DIR="$(dirname "$(command -v arm-none-eabi-gcc)")"
fi
if [ -z "$GCC_DIR" ]; then
  echo "arm-none-eabi-gcc not found. Set STM32CUBEIDE_DIR." >&2
  exit 1
fi

CC="$GCC_DIR/arm-none-eabi-gcc"
SIZE="$GCC_DIR/arm-none-eabi-size"
OBJCOPY="$GCC_DIR/arm-none-eabi-objcopy"
OUT="$ROOT/build"
mkdir -p "$OUT/obj"

ARCH=(-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard --specs=nano.specs)
DEFS=(-DDEBUG -DUSE_HAL_DRIVER -DSTM32L4S5xx)
INCS=(-I"$ROOT/Core/Inc" -I"$ROOT/Drivers/STM32L4xx_HAL_Driver/Inc" -I"$ROOT/Drivers/STM32L4xx_HAL_Driver/Inc/Legacy"
      -I"$ROOT/Drivers/CMSIS/Device/ST/STM32L4xx/Include" -I"$ROOT/Drivers/CMSIS/Include"
      -I"$ROOT/app" -I"$ROOT/devices")
CFLAGS=("${ARCH[@]}" "${DEFS[@]}" "${INCS[@]}" -std=gnu11 -g3 -O0 -ffunction-sections -fdata-sections -Wall)
STRICT=(-Wextra -Wshadow -Wno-unused-parameter)

OBJS=()
compile() {
  local src="$1"; shift
  local obj="$OUT/obj/$(echo "${src#$ROOT/}" | tr '/' '_' ).o"
  "$CC" "${CFLAGS[@]}" "$@" -c "$src" -o "$obj"
  OBJS+=("$obj")
}

for f in "$ROOT"/Core/Src/*.c "$ROOT"/Drivers/STM32L4xx_HAL_Driver/Src/*.c; do
  compile "$f"
done
for f in "$ROOT"/app/*.c "$ROOT"/devices/*.c; do
  compile "$f" "${STRICT[@]}"
done
"$CC" "${ARCH[@]}" "${DEFS[@]}" -g3 -x assembler-with-cpp -c "$ROOT/Core/Startup/startup_stm32l4s5vitx.s" -o "$OUT/obj/startup.o"
OBJS+=("$OUT/obj/startup.o")

"$CC" "${ARCH[@]}" -T"$ROOT/STM32L4S5VITX_FLASH.ld" --specs=nosys.specs -Wl,-Map="$OUT/DoseSense.map" \
  -Wl,--gc-sections -static -Wl,--start-group -lc -lm -Wl,--end-group "${OBJS[@]}" -o "$OUT/DoseSense.elf"
"$OBJCOPY" -O ihex "$OUT/DoseSense.elf" "$OUT/DoseSense.hex"
"$SIZE" "$OUT/DoseSense.elf"
echo "OK: $OUT/DoseSense.elf"
