#include"../include/header.h"

void print_header(struct pci_dev *pdev)
{
    u16 vendor, device, command, status;
    u32 class_rev;
    u8 header_type, cap_ptr;
    int i;
    u32 bar;

    pci_read_config_word(pdev, 0x00, &vendor);
    pci_read_config_word(pdev, 0x02, &device);
    pci_read_config_word(pdev, 0x04, &command);
    pci_read_config_word(pdev, 0x06, &status);
    pci_read_config_dword(pdev, 0x08, &class_rev);
    pci_read_config_byte(pdev, 0x0E, &header_type);
    pci_read_config_byte(pdev, 0x34, &cap_ptr);

    dev_info(&pdev->dev, "Vendor ID    : 0x%04x\n", vendor);
    dev_info(&pdev->dev, "Device ID    : 0x%04x\n", device);
    dev_info(&pdev->dev, "Command      : 0x%04x\n", command);
    dev_info(&pdev->dev, "Status       : 0x%04x\n", status);
    dev_info(&pdev->dev, "Header Type  : 0x%02x\n",
             header_type);
    dev_info(&pdev->dev, "Capability Ptr: 0x%02x\n",
             cap_ptr);

    if ((header_type & 0x7f) == PCI_HEADER_TYPE_NORMAL) {
        for (i = 0; i < 6; i++) {
            pci_read_config_dword(pdev, 0x10 + (i * 4), &bar);

            dev_info(&pdev->dev,
                     "BAR%d raw value: 0x%08x\n", i, bar);
        }
    }
}

