
#include "../include/header.h"

#define NVME_DOORBELL_BASE 0x1000
/* int nvme_ring_doorbell(struct pcie_ssd_dev *ssd,
                              u16 qid,
                              bool completion,
                              u16 value)
{
    u32 offset;

    offset = NVME_DOORBELL_BASE +
             ((2 * qid + (completion ? 1 : 0)) *
              ssd->doorbell_stride);

    if (offset > ssd->bar0_len ||
        ssd->bar0_len - offset < sizeof(u32))
        return -EINVAL;

    writel(value, ssd->bar0 + offset);

    return 0;
}*/
int nvme_ring_doorbell(struct pcie_ssd_dev *ssd,
                       u16 qid,
                       bool completion,
                       u16 value)
{
    u32 offset;

    offset = NVME_DOORBELL_BASE +
             ((2 * qid + (completion ? 1 : 0)) *
              ssd->doorbell_stride);

    if (offset > ssd->bar0_len ||
        ssd->bar0_len - offset < sizeof(u32)) {

        dev_err(&ssd->pdev->dev,
                "Invalid doorbell offset: 0x%x BAR length: 0x%llx\n",
                offset,
                (unsigned long long)ssd->bar0_len);

        return -EINVAL;
    }

    dev_info(&ssd->pdev->dev,
             "Doorbell: QID=%u Type=%s Offset=0x%x Value=%u\n",
             qid,
             completion ? "CQ" : "SQ",
             offset,
             value);

    writel(value, ssd->bar0 + offset);

    return 0;
}
