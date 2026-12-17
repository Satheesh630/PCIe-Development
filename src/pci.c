
#include "../include/header.h"

/* Enable PCIe device */
int pcie_ssd_enable_device(struct pcie_ssd_dev *ssd)
{
    int ret;
	// we also can use pci_endble_device() for that we are responsible for realising allocated resources 
	// where as pcim is manged pci , so subsystem responsible for releasing  resources 
    ret = pcim_enable_device(ssd->pdev);

    if (ret) {
        dev_err(&ssd->pdev->dev,
                "PCI device enable failed\n");
        return ret;
    }

    return 0;
}

/* Map BAR0 */
int pcie_ssd_map_bar(struct pcie_ssd_dev *ssd)
{
    int ret;
	// pcim is manages pci api 
    ret = pcim_iomap_regions(ssd->pdev, BIT(0), DRV_NAME);
	// BIT(0) means BAR 0 enable BAR 0 expansion is (1<<0) = 0x01
	
    if (ret) {
        dev_err(&ssd->pdev->dev,
                "BAR0 mapping failed\n");
        return ret;
    }
	// In BAR table get the iomapped BAR 0 address space
	// for BAR 1 pci_iomap_table(ssd->pdev)[1]
    ssd->bar0 = pcim_iomap_table(ssd->pdev)[0];

    if (!ssd->bar0)
        return -ENOMEM;
	// bar0 length
	// 1 for BAR1 length
    ssd->bar0_len = pci_resource_len(ssd->pdev, 0);

    return 0;
}

/* Enable bus mastering */
void pcie_ssd_set_master(struct pcie_ssd_dev *ssd)
{
   	//  enable bus master in control register 
	 pci_set_master(ssd->pdev);
}

