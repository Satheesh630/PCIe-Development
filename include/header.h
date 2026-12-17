#ifndef HEADER_H
#define HEADER_H
#include"nvme_commands.h"
#include <linux/module.h>
#include <linux/pci.h>
#include<linux/types.h>
#include<linux/kernel.h>
#include <linux/blk-mq.h>
#include<linux/jiffies.h>
#include<linux/delay.h>
#include <linux/byteorder/generic.h>
#include <asm/byteorder.h>

#define DRV_NAME " PCIe NVMe driver"
/* Controller Capability register 64 bit
	tells the host what capabilities does NVMe controller supports
	- Maximum Queue Entries (MQES)
- Contiguous Queues Required (CQR)
- Arbitration Mechanism Supported (AMS)
- Timeout (TO)
- Doorbell Stride (DSTRD)
- NVM Subsystem Reset Supported (NSSRS)
- Command Sets Supported (CSS)
- Memory Page Size Minimum/Maximum (MPSMIN/MPSMAX)
*/
#define NVME_REG_CAP       0x00

//Tells which NVMe specification version the controller implements
#define NVME_REG_VS        0x08
/*Interrupt mask set 32 bit register
	- Writing 1 to a bit masks the corresponding interrupt vector.
- Writing 0 does not change that bit.
*/
#define NVME_REG_INTMS     0x0C
/* interrupt mask clear */
#define NVME_REG_INTMC     0x10
/* controller configuration 32 bit register
	The host uses this register to configure and enable the NVMe controller.
Bits	Field	Purpose
0	EN	Enable controller
3:1	CSS	I/O command set selection
6:4	MPS	Memory Page Size
10:7	AMS	Arbitration mechanism
13:11	SHN	Shutdown notification
14	IOSQES	I/O Submission Queue Entry Size
17:15	IOCQES	I/O Completion Queue Entry Size
*/
#define NVME_REG_CC        0x14
/* Controller status 32 bit register
This register tells the host the current state of the NVMe controller.
Bit	Field	Meaning
0	RDY	Controller Ready
1	CFS	Controller Fatal Status
2	SHST[0]	Shutdown Status bit 0
3	SHST[1]	Shutdown Status bit 1
4	NSSRO	NVM Subsystem Reset Occurred
5	PP	Processing Paused
*/
#define NVME_REG_CSTS      0x1C
/* Admin queue register 32 bit
	This register configures the sizes of the Admin Submission Queue and Admin Completion Queue.
Bits	Field	Meaning
11:0	ASQS	Admin Submission Queue Size
27:16	ACQS	Admin Completion Queue Size
These fields use zero-based queue sizes.
*/
#define NVME_REG_AQA       0x24
/* Admin queue base address 64 bit address
This register contains the physical address (DMA address) of the Admin Submission Queue in host memory.

The host allocates memory for the queue and provides its DMA address to the controller.*/
#define NVME_REG_ASQ       0x28
/* Admin completion queue Base Address
	This register contains the DMA address of the Admin Completion Queue in host memory.

The controller writes command completion entries into this queue.
*/
#define NVME_REG_ACQ       0x30

#define NVME_CSTS_RDY      BIT(0)
#define NVME_CC_ENABLE     BIT(0)


struct pcie_ssd_dev {

    struct pci_dev *pdev;

    void __iomem *bar0;
    resource_size_t bar0_len;

    /* Admin queue memory */
    void *admin_sq;
    void *admin_cq;

    dma_addr_t admin_sq_dma;
    dma_addr_t admin_cq_dma;

    /* I/O queue memory */
    void *io_sq;
    void *io_cq;

    dma_addr_t io_sq_dma;
    dma_addr_t io_cq_dma;

    /* Block layer */
    struct blk_mq_tag_set tag_set;
    struct gendisk *disk;

    /* Interrupt */
    int irq;

    /* Controller information */
    u64 cap;
    u32 version;
    u32 csts;

    bool controller_ready;

 struct nvme_command *sq;
    struct nvme_completion *cq;

    dma_addr_t sq_dma;
    dma_addr_t cq_dma;

    u16 qid;
    u16 depth;

    u16 sq_tail;
    u16 cq_head;

    u16 next_cid;

    u8 phase;
    struct mutex lock;
};

void print_header(struct pci_dev *pdev);
int pcie_ssd_enable_device(struct pcie_ssd_dev *ssd);
int pcie_ssd_map_bar(struct pcie_ssd_dev *ssd);
void pcie_ssd_set_master(struct pcie_ssd_dev *ssd);

int pcie_ssd_read_reg(struct pcie_ssd_dev *ssd,u32 offset, u32 *value);
int pcie_ssd_write_reg(struct pcie_ssd_dev *ssd,u32 offset, u32 value);
int nvme_read_cap(struct pcie_ssd_dev *ssd, u64 *cap);
int nvme_read_version(struct pcie_ssd_dev *ssd, u32 *version);
int nvme_read_csts(struct pcie_ssd_dev *ssd, u32 *csts);


int nvme_wait_ready(struct pcie_ssd_dev *ssd,bool ready,unsigned long timeout_ms);
int nvme_validate_controller(struct pcie_ssd_dev *ssd);

int nvme_alloc_admin_queues(struct pcie_ssd_dev *ssd);
void nvme_free_queues(struct pcie_ssd_dev *ssd);
#endif
