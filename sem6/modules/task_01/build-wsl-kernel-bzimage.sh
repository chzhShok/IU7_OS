#!/usr/bin/env bash
set -euo pipefail
# Сборка своего ядра WSL с CONFIG_DETECT_HUNG_TASK=y (поля last_switch_* в task_struct).
# После сборки: скопируйте arch/x86/boot/bzImage в Windows и укажите в %USERPROFILE%\.wslconfig
# (kernel=C:\\...\\bzImage), затем wsl --shutdown. См. README репозитория WSL2-Linux-Kernel.

KERNEL_HOME="${WSL_KERNEL_HOME:-$HOME/wsl2-linux-kernel-msft}"
JOBS="${WSL_KERNEL_BUILD_JOBS:-$(nproc)}"

if [[ ! -d "$KERNEL_HOME" ]]; then
  echo "Нет дерева ядра: $KERNEL_HOME. Сначала запустите ./setup-wsl-kernel.sh" >&2
  exit 1
fi

cd "$KERNEL_HOME"
echo ">>> CONFIG_DETECT_HUNG_TASK=y в Microsoft/config-wsl" >&2
./scripts/config --file Microsoft/config-wsl -e DETECT_HUNG_TASK

echo ">>> modules_prepare (-j$JOBS)" >&2
make KCONFIG_CONFIG=Microsoft/config-wsl modules_prepare -j"$JOBS"

echo ">>> bzImage (-j$JOBS) — может занять 20–60+ минут" >&2
make KCONFIG_CONFIG=Microsoft/config-wsl bzImage -j"$JOBS"

echo "Готово: $KERNEL_HOME/arch/x86/boot/bzImage" >&2
ls -la arch/x86/boot/bzImage
