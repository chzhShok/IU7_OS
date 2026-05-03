#!/usr/bin/env bash
set -euo pipefail

# Prepare microsoft/WSL2-Linux-Kernel for building out-of-tree modules on WSL2
# (no linux-headers-* package for -microsoft-standard-WSL2 kernels).

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_URL="${WSL_KERNEL_REPO:-https://github.com/microsoft/WSL2-Linux-Kernel.git}"
KERNEL_HOME="${WSL_KERNEL_HOME:-$HOME/wsl2-linux-kernel-msft}"

unamer="$(uname -r)"
# 5.15.167.4-microsoft-standard-WSL2 -> 5.15.167.4
ver="${unamer%%-microsoft-*}"
if [[ "$ver" == "$unamer" ]]; then
  echo "uname -r is '$unamer'; expected suffix '-microsoft-standard-WSL2'." >&2
  exit 1
fi

tag="linux-msft-wsl-${ver}"
path_file="${SCRIPT_DIR}/wsl-kernel.path"

echo "Detected kernel version: $ver (uname -r=$unamer)"
echo "Using git tag: $tag"
echo "Kernel tree: $KERNEL_HOME"

if [[ "${WSL_KERNEL_SKIP_APT:-}" != "1" ]]; then
  if ! command -v git >/dev/null 2>&1; then
    echo "Installing git..." >&2
    sudo apt-get update -qq
    sudo apt-get install -y git
  fi

  echo "Installing build dependencies (needs sudo)..." >&2
  sudo apt-get update -qq
  sudo apt-get install -y build-essential flex bison dwarves libssl-dev libelf-dev bc
else
  echo "WSL_KERNEL_SKIP_APT=1: skipping apt; ensure build-essential, flex, bison, dwarves, libssl-dev, libelf-dev, bc are installed." >&2
fi

if [[ -d "$KERNEL_HOME/.git" ]] && git -C "$KERNEL_HOME" checkout -qf "$tag" 2>/dev/null; then
  echo "Reusing kernel tree at $KERNEL_HOME (tag $tag)..." >&2
else
  echo "Cloning kernel (shallow, tag $tag)..." >&2
  rm -rf "$KERNEL_HOME"
  git clone --depth 1 -b "$tag" "$REPO_URL" "$KERNEL_HOME"
fi

echo "Microsoft/config-wsl: CONFIG_DETECT_HUNG_TASK=y (для last_switch_* в модуле)" >&2
(cd "$KERNEL_HOME" && ./scripts/config --file Microsoft/config-wsl -e DETECT_HUNG_TASK)
echo "Если ядро WSL стоковое: insmod с last_switch_* небезоперен — соберите bzImage: ./build-wsl-kernel-bzimage.sh" >&2

echo "Running modules_prepare (this can take several minutes)..." >&2
make -C "$KERNEL_HOME" KCONFIG_CONFIG=Microsoft/config-wsl modules_prepare "-j$(nproc)"

printf '%s\n' "$KERNEL_HOME" >"$path_file"
echo "Wrote KDIR path to wsl-kernel.path"
echo "Now run: cd \"$SCRIPT_DIR\" && make"
