
#include "../include/header.h"

#define NVME_DOORBELL_BASE 0x1000

static int nvme_ring_doorbell(struct pcie_ssd_dev *ssd,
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
}

