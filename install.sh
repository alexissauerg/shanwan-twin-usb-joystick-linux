#!/usr/bin/env bash

set -euo pipefail

PACKAGE_NAME="hid-twin-shanwan"
PACKAGE_VERSION="1.0"
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MODULES_LOAD_FILE="/etc/modules-load.d/hid-twin-shanwan.conf"
OLD_QUIRK_FILE="/etc/modprobe.d/twin-usb-joystick.conf"

if [ "${EUID}" -ne 0 ]; then
    exec sudo "$0" "$@"
fi

if [ ! -f "${PROJECT_DIR}/dkms.conf" ]; then
    echo "Error: dkms.conf was not found in ${PROJECT_DIR}"
    exit 1
fi

if [ ! -f "${PROJECT_DIR}/driver/hid-twin-shanwan.c" ]; then
    echo "Error: driver/hid-twin-shanwan.c was not found"
    exit 1
fi

if [ ! -f "${PROJECT_DIR}/driver/Makefile" ]; then
    echo "Error: driver/Makefile was not found"
    exit 1
fi

if ! command -v apt-get >/dev/null 2>&1; then
    echo "Error: this installer currently requires a Debian/Ubuntu-based distribution."
    exit 1
fi

MISSING_PACKAGES=()

dpkg -s build-essential >/dev/null 2>&1 || MISSING_PACKAGES+=("build-essential")
dpkg -s dkms >/dev/null 2>&1 || MISSING_PACKAGES+=("dkms")
dpkg -s "linux-headers-$(uname -r)" >/dev/null 2>&1 || MISSING_PACKAGES+=("linux-headers-$(uname -r)")

if [ "${#MISSING_PACKAGES[@]}" -gt 0 ]; then
    echo "Installing missing dependencies: ${MISSING_PACKAGES[*]}"

    if ! apt-get install -y "${MISSING_PACKAGES[@]}"; then
        echo
        echo "Failed to install required dependencies."
        echo "Your package repositories may need to be fixed before continuing."
        exit 1
    fi
else
    echo "All required dependencies are already installed."
fi

if dkms status "${PACKAGE_NAME}/${PACKAGE_VERSION}" 2>/dev/null | grep -q .; then
    echo "Removing existing DKMS installation..."
    dkms remove "${PACKAGE_NAME}/${PACKAGE_VERSION}" --all || true
fi

cd "${PROJECT_DIR}"

echo "Adding module to DKMS..."
dkms add .

echo "Building module..."
dkms build "${PACKAGE_NAME}/${PACKAGE_VERSION}"

echo "Installing module..."
dkms install "${PACKAGE_NAME}/${PACKAGE_VERSION}"

echo "Configuring automatic module loading..."
printf '%s\n' "${PACKAGE_NAME}" > "${MODULES_LOAD_FILE}"

if [ -f "${OLD_QUIRK_FILE}" ]; then
    echo "Removing old usbhid quirk configuration..."
    rm -f "${OLD_QUIRK_FILE}"
fi

echo "Updating module dependencies..."
depmod -a

if lsmod | grep -q '^hid_twin_shanwan'; then
    echo "Reloading driver..."
    modprobe -r "${PACKAGE_NAME}" || true
fi

echo "Loading driver..."
modprobe "${PACKAGE_NAME}"

echo
echo "Installation completed successfully."
echo "Driver: ${PACKAGE_NAME}"
echo "Supported device: 2563:0555"
echo
echo "Reconnect the Twin USB Joystick if it is already connected."
echo "A system restart is recommended to verify automatic loading."