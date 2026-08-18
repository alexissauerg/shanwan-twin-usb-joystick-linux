#include <linux/module.h>
#include <linux/hid.h>
#include <linux/input.h>

#define USB_VENDOR_ID_SHANWAN 0x2563
#define USB_DEVICE_ID_TWIN_JOYSTICK 0x0555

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
    unsigned int key;

    if ((usage->hid & HID_USAGE_PAGE) != HID_UP_BUTTON)
        return 0;

    button = usage->hid & HID_USAGE;

    switch (button) {
    case 1:
        key = BTN_NORTH;
        break;
    case 2:
        key = BTN_EAST;
        break;
    case 3:
        key = BTN_SOUTH;
        break;
    case 4:
        key = BTN_WEST;
        break;
    case 5:
        key = BTN_TL;
        break;
    case 6:
        key = BTN_TR;
        break;
    case 7:
        key = BTN_TL2;
        break;
    case 8:
        key = BTN_TR2;
        break;
    case 9:
        key = BTN_SELECT;
        break;
    case 10:
        key = BTN_START;
        break;
    case 11:
        key = BTN_THUMBL;
        break;
    case 12:
        key = BTN_THUMBR;
        break;
    default:
        return 0;
    }

    hid_map_usage_clear(hi, usage, bit, max, EV_KEY, key);

    return 1;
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

    ret = hid_hw_start(hdev, HID_CONNECT_DEFAULT);
    if (ret)
        return ret;

    return 0;
}

static void twin_remove(struct hid_device *hdev)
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

MODULE_DEVICE_TABLE(hid, twin_devices);

static struct hid_driver twin_driver = {
    .name = "hid-twin-shanwan",
    .id_table = twin_devices,
    .input_mapping = twin_input_mapping,
    .probe = twin_probe,
    .remove = twin_remove,
};

module_hid_driver(twin_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Alexis Sauer");
MODULE_DESCRIPTION("ShanWan 2563:0555 Twin USB Joystick HID driver");