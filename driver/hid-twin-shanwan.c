// SPDX-License-Identifier: GPL-2.0-only

#include <linux/module.h>
#include <linux/hid.h>
#include <linux/input.h>

#define USB_VENDOR_ID_SHANWAN 0x2563
#define USB_DEVICE_ID_TWIN_JOYSTICK 0x0555

#define BUTTON_A 3
#define BUTTON_B 2
#define BUTTON_X 4
#define BUTTON_Y 1
#define BUTTON_L1 5
#define BUTTON_R1 6
#define BUTTON_L2 7
#define BUTTON_R2 8
#define BUTTON_SELECT 9
#define BUTTON_START 10
#define BUTTON_L3 11
#define BUTTON_R3 12

static int twin_input_mapping(
    struct hid_device *hdev,
    struct hid_input *hi,
    struct hid_field *field,
    struct hid_usage *usage,
    unsigned long **bit,
    int *max
)
{
    unsigned int button;

    if ((usage->hid & HID_USAGE_PAGE) == HID_UP_GENDESK) {
        switch (usage->hid) {
        case HID_GD_Z:
            hid_map_usage_clear(
                hi,
                usage,
                bit,
                max,
                EV_ABS,
                ABS_RX
            );

            input_set_abs_params(
                hi->input,
                ABS_RX,
                field->logical_minimum,
                field->logical_maximum,
                0,
                15
            );

            return 1;

        case HID_GD_RZ:
            hid_map_usage_clear(
                hi,
                usage,
                bit,
                max,
                EV_ABS,
                ABS_RY
            );

            input_set_abs_params(
                hi->input,
                ABS_RY,
                field->logical_minimum,
                field->logical_maximum,
                0,
                15
            );

            return 1;

        default:
            return 0;
        }
    }

    if ((usage->hid & HID_USAGE_PAGE) != HID_UP_BUTTON)
        return 0;

    button = usage->hid & HID_USAGE;

    switch (button) {
    case BUTTON_A:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_KEY,
            BTN_SOUTH
        );
        return 1;

    case BUTTON_B:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_KEY,
            BTN_EAST
        );
        return 1;

    case BUTTON_X:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_KEY,
            BTN_WEST
        );
        return 1;

    case BUTTON_Y:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_KEY,
            BTN_NORTH
        );
        return 1;

    case BUTTON_L1:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_KEY,
            BTN_TL
        );
        return 1;

    case BUTTON_R1:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_KEY,
            BTN_TR
        );
        return 1;

    case BUTTON_L2:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_ABS,
            ABS_Z
        );

        input_set_abs_params(
            hi->input,
            ABS_Z,
            0,
            255,
            0,
            0
        );

        return 1;

    case BUTTON_R2:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_ABS,
            ABS_RZ
        );

        input_set_abs_params(
            hi->input,
            ABS_RZ,
            0,
            255,
            0,
            0
        );

        return 1;

    case BUTTON_SELECT:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_KEY,
            BTN_SELECT
        );
        return 1;

    case BUTTON_START:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_KEY,
            BTN_START
        );
        return 1;

    case BUTTON_L3:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_KEY,
            BTN_THUMBL
        );
        return 1;

    case BUTTON_R3:
        hid_map_usage_clear(
            hi,
            usage,
            bit,
            max,
            EV_KEY,
            BTN_THUMBR
        );
        return 1;

    default:
        return 0;
    }
}

static int twin_event(
    struct hid_device *hdev,
    struct hid_field *field,
    struct hid_usage *usage,
    __s32 value
)
{
    struct input_dev *input;
    unsigned int button;

    if (!(hdev->claimed & HID_CLAIMED_INPUT))
        return 0;

    if (!field->hidinput)
        return 0;

    if ((usage->hid & HID_USAGE_PAGE) != HID_UP_BUTTON)
        return 0;

    button = usage->hid & HID_USAGE;
    input = field->hidinput->input;

    switch (button) {
    case BUTTON_L2:
        input_report_abs(
            input,
            ABS_Z,
            value ? 255 : 0
        );
        return 1;

    case BUTTON_R2:
        input_report_abs(
            input,
            ABS_RZ,
            value ? 255 : 0
        );
        return 1;

    default:
        return 0;
    }
}

static int twin_probe(
    struct hid_device *hdev,
    const struct hid_device_id *id
)
{
    int ret;

    hdev->quirks |= HID_QUIRK_MULTI_INPUT;

    ret = hid_parse(hdev);
    if (ret)
        return ret;

    ret = hid_hw_start(
        hdev,
        HID_CONNECT_DEFAULT
    );

    if (ret)
        return ret;

    return 0;
}

static void twin_remove(
    struct hid_device *hdev
)
{
    hid_hw_stop(hdev);
}

static const struct hid_device_id twin_devices[] = {
    {
        HID_USB_DEVICE(
            USB_VENDOR_ID_SHANWAN,
            USB_DEVICE_ID_TWIN_JOYSTICK
        )
    },
    { }
};

MODULE_DEVICE_TABLE(
    hid,
    twin_devices
);

static struct hid_driver twin_driver = {
    .name = "hid-twin-shanwan",
    .id_table = twin_devices,
    .input_mapping = twin_input_mapping,
    .event = twin_event,
    .probe = twin_probe,
    .remove = twin_remove,
};

module_hid_driver(twin_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Alexis Sauer");
MODULE_DESCRIPTION(
    "ShanWan 2563:0555 Twin USB Joystick HID driver"
);