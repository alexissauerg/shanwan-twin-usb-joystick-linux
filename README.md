# ShanWan Twin USB Joystick Linux Driver

Linux HID driver for the **ShanWan Twin USB Joystick (2563:0555)**.

This driver fixes compatibility issues with dual USB joystick adapters that are detected as a single controller under Linux.

## Features

* Splits the Twin USB Joystick into two independent gamepads
* Creates separate `js0` and `js1` devices
* Maps generic HID buttons to standard Linux gamepad buttons
* Supports A/B/X/Y layout
* Supports L1/L2/R1/R2
* Supports Select and Start
* Supports L3/R3
* Uses the Linux HID subsystem directly
* No background daemon or userspace remapper required
* DKMS support for automatic rebuilds after kernel updates
* Automatically loads at boot

## Supported Device

Currently tested with:

```text
Vendor ID:  2563
Product ID: 0555
Product:     Twin USB Joystick
Manufacturer: ShenZhen ShanWan Technology Co., Ltd.
```

You can check your adapter with:

```bash
lsusb
```

The supported device should appear similar to:

```text
ID 2563:0555 ShenZhen ShanWan Technology Co., Ltd. Twin USB Joystick
```

## The Problem

By default, Linux may detect this adapter as a single joystick:

```text
/dev/input/js0
```

even though two controllers are physically connected.

The device HID descriptor actually contains two joystick reports:

```text
Report ID 1 -> Controller 1
Report ID 2 -> Controller 2
```

The driver applies `HID_QUIRK_MULTI_INPUT`, allowing the Linux HID subsystem to expose them independently:

```text
Twin USB Joystick
├── /dev/input/js0
└── /dev/input/js1
```

## Button Mapping

The adapter normally exposes generic joystick button names. This driver remaps them to the standard Linux gamepad layout.

| Physical button | Linux input button |
| --------------- | ------------------ |
| A               | `BTN_SOUTH`        |
| B               | `BTN_EAST`         |
| X               | `BTN_WEST`         |
| Y               | `BTN_NORTH`        |
| L1              | `BTN_TL`           |
| L2              | `BTN_TL2`          |
| R1              | `BTN_TR`           |
| R2              | `BTN_TR2`          |
| Select          | `BTN_SELECT`       |
| Start           | `BTN_START`        |
| L3              | `BTN_THUMBL`       |
| R3              | `BTN_THUMBR`       |

The same mapping is applied to both controllers.

## Installation

Clone the repository:

```bash
git clone https://github.com/YOUR_USERNAME/shanwan-twin-usb-joystick-linux.git
cd shanwan-twin-usb-joystick-linux
```

Make the installer executable:

```bash
chmod +x install.sh
```

Run it:

```bash
./install.sh
```

The installer will:

1. Check the required build dependencies.
2. Install missing dependencies when necessary.
3. Register the driver with DKMS.
4. Build the module for the current kernel.
5. Install the kernel module.
6. Configure the module to load automatically at boot.

Reconnect the adapter after installation.

A system restart is recommended after the first installation.

The installer builds the new version before installing it and does not remove
previous DKMS versions. Existing modprobe and customized modules-load
configuration files are preserved. Review any warnings printed during installation.

If the loaded module cannot be unloaded, installation stops with an error rather
than reporting that the new driver is active. Close applications using the
gamepads, disconnect the adapter and rerun the installer, or reboot.

When changing driver sources after a version has been registered with DKMS,
increase `PACKAGE_VERSION` in both `install.sh` and `dkms.conf`. The installer
refuses to replace different sources registered under the same version.

## Verify Installation

Check that the module is loaded:

```bash
lsmod | grep hid_twin_shanwan
```

Check the detected joysticks:

```bash
ls -l /dev/input/js*
```

You should see two devices:

```text
/dev/input/js0
/dev/input/js1
```

You can also inspect them with:

```bash
cat /proc/bus/input/devices
```

or test individual input devices using:

```bash
sudo evtest
```

## DKMS

The driver uses DKMS so it can automatically be rebuilt when a new Linux kernel is installed.

Check its status with:

```bash
dkms status
```

You should see an entry similar to:

```text
hid-twin-shanwan/1.1, <kernel-version>, x86_64: installed
```

## Project Structure

```text
shanwan-twin-usb-joystick-linux/
├── driver/
│   ├── hid-twin-shanwan.c
│   └── Makefile
├── dkms.conf
├── install.sh
└── README.md
```

## How It Works

The adapter exposes a single USB HID interface containing two joystick reports.

The driver registers specifically for USB device `2563:0555` and applies:

```c
HID_QUIRK_MULTI_INPUT
```

This causes the Linux HID input layer to create an independent input device for each report.

The driver also provides a custom HID input mapping to translate the adapter's generic button usages into the standard Linux gamepad button definitions.

Everything happens inside the Linux HID/input subsystem. No background process, Python script, virtual gamepad or userspace input remapper is required.

## Compatibility

Currently intended for Debian/Ubuntu-based distributions.

The driver itself may work on other Linux distributions, but the installation script currently handles Debian/Ubuntu dependencies.

Tested device:

```text
2563:0555 Twin USB Joystick
```

Other VID/PID variants are not currently supported.

## License

GPL-2.0

This driver integrates with the Linux HID subsystem and is distributed under the GNU General Public License.
