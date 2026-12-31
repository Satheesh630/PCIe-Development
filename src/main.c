#include"../include/header.h"

#define VENDOR_ID  0x15b7  
#define DEVICE_ID  0x5019  
struct pcie_ssd_dev *ssd;
static const struct pci_device_id pcie_ssd_ids[] = {
	{ PCI_DEVICE(VENDOR_ID, DEVICE_ID) },
	{ }
};
MODULE_DEVICE_TABLE(pci, pcie_ssd_ids);

static int pcie_ssd_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
	int ret;
//	struct pcie_ssd_dev ssd; 

	ssd = devm_kzalloc(&pdev->dev,
                   sizeof(*ssd),
                   GFP_KERNEL);

	if (!ssd)
 	   return -ENOMEM;
	pcie_ssd_init_struct(ssd,pdev);	
	ssd->pdev = pdev;
	ssd->pdev=pdev;
	pci_set_drvdata(pdev, ssd);
	dev_info(&pdev->dev, "%s: probe called for %04x:%04x (bus %02x, slot %02x, func %x)\n", DRV_NAME, pdev->vendor, pdev->device,pdev->bus->number, PCI_SLOT(pdev->devfn), PCI_FUNC(pdev->devfn));
	//Using managed api's
/*	ret=pcie_ssd_enable_device(ssd);
	if(ret)
	{
		dev_info(&pdev->dev,"PCIe enable failed\n");	
		return ret;
	}*/
	ret=nvme_enable_controller(ssd);	
	if(ret)
	{
		pr_err("failed to enable device returned %d\n",ret);
		return ret;
	}
	ret=pcie_ssd_map_bar(ssd);
	if(ret)
	{	dev_info(&pdev->dev,"Failed to map BAR0 register\n");	
		return ret;
	}
	pcie_ssd_set_master(ssd);
	/* Disable NVMe controller */

	
	dev_info(&pdev->dev, "%s: device enabled, BAR0 start=0x%llx len=%llu\n",
		 DRV_NAME, (unsigned long long)pci_resource_start(pdev, 0),
		 (unsigned long long)pci_resource_len(pdev, 0));
	pr_info("BAR0 mapping successfull BAR0 Virt address:%p\n",ssd->bar0);
// printing configuration space detatils 
u16 vendor_id, device_id;
pci_read_config_word(pdev,PCI_VENDOR_ID,&vendor_id);
pci_read_config_word(pdev,PCI_DEVICE_ID,&device_id);
	print_header(pdev); 	
	u32 version;
	ssd->version=version;
	pcie_ssd_read_reg(ssd,NVME_REG_VS,&version);
	u64 cap;
	nvme_read_cap(ssd,& cap);		
	ssd->cap=cap;
	pcie_ssd_print_cap(ssd);	
 	nvme_read_csts(ssd,&ssd->controller_status);
	pr_info("Controller CSTS:%x\n",ssd->controller_status);	

	// Allocating Admin queues
//	nvme_identify_namespace(ssd);

	ret = nvme_disable_controller(ssd);
	if (ret) {
    		dev_err(&pdev->dev, "Failed to disable NVMe controller\n");
    		return ret;
	}
	ret=nvme_alloc_admin_queues(ssd);
	if(ret)
	{
		pr_err("Failed to allocate admin queue\n");
		return ret;
	}
	ret=nvme_configure_admin_queue(ssd);
	if(ret)
	{
		pr_err("Failed to configure admin queue\n");
		return ret;
	}
	ret = nvme_enable_controller(ssd);
    if (ret) {
        dev_err(&pdev->dev,
                "Failed to enable NVMe controller\n");
    		return ret;
	}

	nvme_identify_controller(ssd);
//	nvme_print_identify_namespace(ssd);
	return 0;
}

static void pcie_ssd_remove(struct pci_dev *pdev)
{
	dev_info(&pdev->dev, "%s: remove called\n", DRV_NAME);
	nvme_free_queues(ssd);

}

static struct pci_driver pcie_ssd_driver = {
	.name     = DRV_NAME,
	.id_table = pcie_ssd_ids,
	.probe    = pcie_ssd_probe,
	.remove   = pcie_ssd_remove,
};

module_pci_driver(pcie_ssd_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Satheesh Namala");
MODULE_DESCRIPTION("PCI driver for an SSD endpoint");
