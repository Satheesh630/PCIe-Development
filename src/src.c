#include"../include/header.h"


#include "../include/header.h"
void nvme_print_identify_namespace(struct pcie_ssd_dev *ssd)
{
    struct nvme_id_ns *id =
        (struct nvme_id_ns *)ssd->identify_buffer;

    struct device *dev = &ssd->pdev->dev;

    dev_info(dev, "========== NVMe Namespace Information ==========\n");

    dev_info(dev, "Namespace Size       : %llu blocks\n",
             (unsigned long long)le64_to_cpu(id->nsze));

    dev_info(dev, "Namespace Capacity   : %llu blocks\n",
             (unsigned long long)le64_to_cpu(id->ncap));

    dev_info(dev, "Namespace Utilization: %llu blocks\n",
             (unsigned long long)le64_to_cpu(id->nuse));

    dev_info(dev, "Number of LBA Formats: %u\n",
             id->nlbaf + 1);

    dev_info(dev, "Formatted LBA Format : %u\n",
             id->flbas & 0x0F);

    dev_info(dev, "=================================================\n");
}

int nvme_enable_controller(struct pcie_ssd_dev *ssd)
{
    u32 cc;
    u32 csts;
    int ret;

    /* Configure controller parameters */
    cc = NVME_CC_CONFIG;

    /* Set CC.EN = 1 */
    cc |= NVME_CC_EN;

    dev_info(&ssd->pdev->dev,
             "Writing CC = 0x%08x\n", cc);

    writel(cc, ssd->bar0 + NVME_REG_CC);

    /* Wait until CSTS.RDY becomes 1 */
    ret = readl_poll_timeout(
        ssd->bar0 + NVME_REG_CSTS,
        csts,
        (csts & NVME_CSTS_RDY),
        1000,
        10000000
    );

    if (ret) {
        dev_err(&ssd->pdev->dev,
                "Controller enable timeout, CSTS=0x%x\n",
                csts);
        return ret;
    }

    if (csts & NVME_CSTS_CFS) {
        dev_err(&ssd->pdev->dev,
                "Controller fatal status detected: CSTS=0x%x\n",
                csts);
        return -EIO;
    }

    dev_info(&ssd->pdev->dev,
             "Controller successfully enabled\n");

    return 0;
}
int nvme_disable_controller(struct pcie_ssd_dev *ssd)
{
    u32 cc;
    u32 csts;
    int ret;

    cc = readl(ssd->bar0 + NVME_REG_CC);

    dev_info(&ssd->pdev->dev,
             "Current CC = 0x%08x\n", cc);

    if (!(cc & NVME_CC_EN)) {
        dev_info(&ssd->pdev->dev,
                 "Controller already disabled\n");
    } else {
        /* Clear CC.EN */
        cc &= ~NVME_CC_EN;

        writel(cc, ssd->bar0 + NVME_REG_CC);

        dev_info(&ssd->pdev->dev,
                 "Controller disable requested\n");
    }

    /* Wait until CSTS.RDY becomes zero */
    ret = readl_poll_timeout(
        ssd->bar0 + NVME_REG_CSTS,
        csts,
        !(csts & NVME_CSTS_RDY),
        1000,
        10000000
    );

    if (ret) {
        dev_err(&ssd->pdev->dev,
                "Controller disable timeout, CSTS=0x%x\n",
                csts);
        return ret;
    }

    dev_info(&ssd->pdev->dev,
             "Controller successfully disabled\n");

    return 0;
}

void pcie_ssd_print_cap(struct pcie_ssd_dev *ssd)
{
// this function needs ssd already filled with whole 64 bit cap value
	ssd->max_queue_entries =ssd-> cap & 0xFFFF;

ssd->contiguous_queues = (ssd->cap >> 16) & 0x1;

ssd->arbitration_mechanisms = (ssd->cap >> 17) & 0x3;

ssd->controller_timeout_ms = ((ssd->cap >> 24) & 0xFF) * 500;

ssd->doorbell_stride = (ssd->cap >> 32) & 0xF;

ssd->command_sets_supported = (ssd->cap >> 37) & 0xFF;

ssd->mpsmin = (ssd->cap >> 48) & 0xF;

ssd->mpsmax = (ssd->cap >> 52) & 0xF;

dev_info(&ssd->pdev->dev, "========= NVMe CAPABILITIES =========\n");

    dev_info(&ssd->pdev->dev,
             "Maximum Queue Entries : %u\n",
             ssd->max_queue_entries + 1);

    dev_info(&ssd->pdev->dev,
             "Contiguous Queues     : %s\n",
             ssd->contiguous_queues ? "Required" : "Not Required");

    dev_info(&ssd->pdev->dev,
             "Arbitration Mechanisms: 0x%x\n",
             ssd->arbitration_mechanisms);

    dev_info(&ssd->pdev->dev,
             "Controller Timeout    : %u ms\n",
             ssd->controller_timeout_ms);

    dev_info(&ssd->pdev->dev,
             "Doorbell Stride       : %u bytes\n",
             4U << ssd->doorbell_stride);

    dev_info(&ssd->pdev->dev,
             "Command Sets Supported: 0x%x\n",
             ssd->command_sets_supported);

    dev_info(&ssd->pdev->dev,
             "Minimum Page Size     : %u bytes\n",
             1U << (12 + ssd->mpsmin));

    dev_info(&ssd->pdev->dev,
             "Maximum Page Size     : %u bytes\n",
             1U << (12 + ssd->mpsmax));

    dev_info(&ssd->pdev->dev,
             "====================================\n");
}


void pcie_ssd_init_struct(struct pcie_ssd_dev *ssd,struct pci_dev *pdev)
{
    /* Associate PCI device */
    ssd->pdev = pdev;

    /* Controller state */
    ssd->controller_ready = false;

    ssd->cap = 0;
    ssd->version = 0;
    ssd->csts = 0;

    /* BAR information */
    ssd->bar0 = NULL;
    ssd->bar0_len = 0;

    /* Doorbell stride */
    ssd->doorbell_stride = 0;

    /* Identify buffer */
    ssd->identify_buffer = NULL;
    ssd->identify_dma = 0;

    /* Namespace information */
    ssd->namespace_id = 0;
    ssd->lba_size = 0;
    ssd->namespace_size = 0;

    /* Interrupt */
    ssd->irq = -1;

    /* Initialize Admin Queue */
    ssd->admin_queue.qid = NVME_ADMIN_QID;
    ssd->admin_queue.depth = NVME_QUEUE_DEPTH;

    ssd->admin_queue.sq = NULL;
    ssd->admin_queue.cq = NULL;

    ssd->admin_queue.sq_dma = 0;
    ssd->admin_queue.cq_dma = 0;

    ssd->admin_queue.sq_tail = 0;
    ssd->admin_queue.cq_head = 0;

    ssd->admin_queue.next_cid = 1;
    ssd->admin_queue.phase = 1;

    mutex_init(&ssd->admin_queue.lock);

    /* Initialize I/O Queue */
    ssd->io_queue.qid = NVME_IO_QID;
    ssd->io_queue.depth = NVME_QUEUE_DEPTH;

    ssd->io_queue.sq = NULL;
    ssd->io_queue.cq = NULL;

    ssd->io_queue.sq_dma = 0;
    ssd->io_queue.cq_dma = 0;

    ssd->io_queue.sq_tail = 0;
    ssd->io_queue.cq_head = 0;

    ssd->io_queue.next_cid = 1;
    ssd->io_queue.phase = 1;

    mutex_init(&ssd->io_queue.lock);

    dev_info(&pdev->dev,
             "PCIe SSD structure initialized\n");
}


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

