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
#include<linux/nvme.h>
#include<linux/dma-mapping.h>
#include<linux/overflow.h>
#include<linux/slab.h>
#include<linux/string.h>
#include <linux/iopoll.h>
//#define NVME_REG_VS 0x08
//#define NVME_REG_CAP 0x00
//#define NVME_REG_AQA      0x0024
//#define NVME_REG_ASQ      0x0028
//#define NVME_REG_ACQ      0x0030
#define ADMIN_QUEUE_DEPTH 64


#define NVME_DOORBELL_BASE 0x1000
#define  NVME_READ_TIMEOUT_MS 5000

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
#define NVME_CC_EN     BIT(0)
#define NVME_CSTS_CFS BIT(1)
#define NVME_CC_IOSQES    (6 << 16)
#define NVME_CC_IOCQES    (4 << 20)
#define NVME_CC_CONFIG    (NVME_CC_IOSQES | NVME_CC_IOCQES)

struct nvme_queue
{
    u16 qid;
    u16 depth;

    /* Submission Queue */
    struct nvme_command *sq;
    dma_addr_t sq_dma;

    /* Completion Queue */
    struct nvme_completion *cq;
    dma_addr_t cq_dma;

    /* Queue management */
    u16 sq_tail;
    u16 cq_head;

    u16 next_cid;
    u8 phase;

    struct mutex lock;
};


struct pcie_ssd_dev
{
    /* PCI device */
    struct pci_dev *pdev;

    /* BAR0 */
    void __iomem *bar0;
    resource_size_t bar0_len;

    /* NVMe queues */
    struct nvme_queue admin_queue;
    struct nvme_queue io_queue;

    /* Identify buffer */
    void *identify_buffer;
    dma_addr_t identify_dma;

    /* Controller information */
    u64 cap;
    u32 version;
    u32 csts;
	u32 max_queue_entries;
    bool contiguous_queues;
    u8 arbitration_mechanisms;
    u32 controller_timeout_ms;
    u8 doorbell_stride;
    u8 command_sets_supported;
    u8 mpsmin;
    u8 mpsmax;
    
	u32 controller_status;
// Admin Queue

struct nvme_command *admin_sq;
struct nvme_completion *admin_cq;

dma_addr_t admin_sq_dma;
dma_addr_t admin_cq_dma;

u16 admin_sq_tail;
u16 admin_cq_head;

u16 admin_queue_depth;
u8 admin_cq_phase;

	bool controller_ready;
    /* Block layer - for future integration */
    struct blk_mq_tag_set tag_set;
    struct gendisk *disk;

    /* Interrupt */
    int irq;

    /* Namespace information */
    u32 namespace_id;
    u32 lba_size;
    u64 namespace_size;
};

//In src.c
void print_header(struct pci_dev *pdev);
void pcie_ssd_print_cap(struct pcie_ssd_dev *ssd);
int nvme_disable_controller(struct pcie_ssd_dev *ssd);
int nvme_enable_controller(struct pcie_ssd_dev *ssd);
void nvme_print_identify_namespace(struct pcie_ssd_dev *ssd);
// In dma.c
int nvme_alloc_admin_queues(struct pcie_ssd_dev *ssd);
void nvme_free_queues(struct pcie_ssd_dev *ssd);
//In admin_queue.c
int nvme_configure_admin_queue(struct pcie_ssd_dev *ssd);
int nvme_process_admin_cq(struct pcie_ssd_dev *ssd,u16 expected_cid,struct nvme_completion *result,unsigned long timeout_ms);
int nvme_submit_admin_cmd(struct pcie_ssd_dev *ssd,struct nvme_command *cmd,struct nvme_completion *result);

int pcie_ssd_enable_device(struct pcie_ssd_dev *ssd);
int pcie_ssd_map_bar(struct pcie_ssd_dev *ssd);
void pcie_ssd_set_master(struct pcie_ssd_dev *ssd);

int pcie_ssd_read_reg(struct pcie_ssd_dev *ssd,u32 offset, u32 *value);
int pcie_ssd_write_reg(struct pcie_ssd_dev *ssd,u32 offset, u32 value);
void pcie_ssd_init_struct(struct pcie_ssd_dev *ssd,struct pci_dev *pdev);
// In register.c
int nvme_read_cap(struct pcie_ssd_dev *ssd, u64 *cap);
int nvme_read_csts(struct pcie_ssd_dev *ssd, u32 *csts);
int nvme_read_version(struct pcie_ssd_dev *ssd, u32 *version);
int pcie_ssd_read_reg(struct pcie_ssd_dev *ssd,u32 offset, u32 *value);
int pcie_ssd_write_reg(struct pcie_ssd_dev *ssd,u32 offset, u32 value);
// In doorbell.c
int nvme_ring_doorbell(struct pcie_ssd_dev *ssd,u16 qid,bool completion,u16 value);

// In admin_command.c
int nvme_identify_controller(struct pcie_ssd_dev *ssd);
int nvme_identify_namespace(struct pcie_ssd_dev *ssd);
int nvme_create_io_cq(struct pcie_ssd_dev *ssd);
int nvme_create_io_sq(struct pcie_ssd_dev *ssd);
#endif
