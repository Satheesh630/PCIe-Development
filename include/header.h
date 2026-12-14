#ifndef HEADER_H
#define HEADER_H

#include <linux/module.h>
#include <linux/pci.h>
#include<linux/types.h>
#include<linux/kernel.h>
struct dev_info
{
	struct pci_dev *pdev;
	void __iomem *bar0,*bar1,*bar2,*bar3,*bar4,*bar5;

};
void print_header(struct pci_dev *pdev);


#endif
