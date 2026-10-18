#!/usr/bin/env bash

set -euo pipefail

PACKAGE_NAME="hid-twin-shanwan"
PACKAGE_VERSION="1.1"
KERNEL_VERSION="$(uname -r)"
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MODULES_LOAD_FILE="/etc/modules-load.d/hid-twin-shanwan.conf"
OLD_QUIRK_FILE="/etc/modprobe.d/twin-usb-joystick.conf"

if [ "${EUID}" -ne 0 ]; then
    exec sudo bash "${PROJECT_DIR}/install.sh" "$@"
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
dpkg -s "linux-headers-${KERNEL_VERSION}" >/dev/null 2>&1 || MISSING_PACKAGES+=("linux-headers-${KERNEL_VERSION}")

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
    for file in dkms.conf driver/Makefile driver/hid-twin-shanwan.c; do
        if ! cmp -s "${PROJECT_DIR}/${file}" "/var/lib/dkms/${PACKAGE_NAME}/${PACKAGE_VERSION}/source/${file}"; then
            echo "Error: DKMS already contains different sources for ${PACKAGE_NAME}/${PACKAGE_VERSION}."
            echo "Increase PACKAGE_VERSION in install.sh and dkms.conf before installing changed sources."
            exit 1
        fi
    done
else
    echo "Adding module to DKMS..."
    dkms add "${PROJECT_DIR}"
fi

echo "Building module..."
dkms build "${PACKAGE_NAME}/${PACKAGE_VERSION}" -k "${KERNEL_VERSION}"

echo "Installing module..."
dkms install "${PACKAGE_NAME}/${PACKAGE_VERSION}" -k "${KERNEL_VERSION}" --force

echo "Configuring automatic module loading..."
if [ -L "${MODULES_LOAD_FILE}" ]; then
    echo "Error: refusing to overwrite symbolic link ${MODULES_LOAD_FILE}."
    exit 1
elif [ -e "${MODULES_LOAD_FILE}" ]; then
    if ! cmp -s "${MODULES_LOAD_FILE}" <(printf '%s\n' "${PACKAGE_NAME}"); then
        echo "Warning: preserving existing ${MODULES_LOAD_FILE}; check automatic loading manually."
    fi
else
    printf '%s\n' "${PACKAGE_NAME}" > "${MODULES_LOAD_FILE}"
fi

if [ -e "${OLD_QUIRK_FILE}" ] || [ -L "${OLD_QUIRK_FILE}" ]; then
    echo "Warning: preserving ${OLD_QUIRK_FILE}. Review any old usbhid quirks manually."
fi

echo "Updating module dependencies..."
depmod -a "${KERNEL_VERSION}"

if [ -d /sys/module/hid_twin_shanwan ]; then
    echo "Reloading driver..."
    if ! modprobe -r "${PACKAGE_NAME}"; then
        echo "Error: the new module is installed, but the old module could not be unloaded."
        echo "Close applications using the gamepads, disconnect the adapter and rerun this installer, or reboot."
        exit 1
    fi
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
