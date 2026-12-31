
#include "../include/header.h"

/* Read 32-bit register */
int pcie_ssd_read_reg(struct pcie_ssd_dev *ssd,
                      u32 offset, u32 *value)
{
    if (!ssd || !ssd->bar0 || !value)
        return -EINVAL;

    if (offset > ssd->bar0_len ||
        ssd->bar0_len - offset < sizeof(u32))
        return -EINVAL;

    *value = readl(ssd->bar0 + offset);

    return 0;
}

/* Write 32-bit register */
int pcie_ssd_write_reg(struct pcie_ssd_dev *ssd,
                       u32 offset, u32 value)
{
    if (!ssd || !ssd->bar0)
        return -EINVAL;

    if (offset > ssd->bar0_len ||
        ssd->bar0_len - offset < sizeof(u32))
        return -EINVAL;

    writel(value, ssd->bar0 + offset);

    return 0;
}

/* Read 64-bit CAP register */
/* Read NVMe version */
int nvme_read_cap(struct pcie_ssd_dev *ssd, u64 *cap)
{
    if (!ssd || !ssd->bar0 || !cap)
        return -EINVAL;

    /* Check whether the complete 64-bit register fits in BAR0 */
    if (ssd->bar0_len < NVME_REG_CAP + sizeof(u64))
        return -EINVAL;

    /* Read 64-bit CAP register */
    *cap = readq(ssd->bar0 + NVME_REG_CAP);

    /* Store the raw register value */
    ssd->cap = *cap;

    return 0;
}
int nvme_read_version(struct pcie_ssd_dev *ssd, u32 *version)
{
    int ret;

    ret = pcie_ssd_read_reg(ssd, NVME_REG_VS, version);

    if (!ret)
        ssd->version = *version;

    return ret;
}

/* Read controller status */
int nvme_read_csts(struct pcie_ssd_dev *ssd, u32 *csts)
{
    int ret;

    ret = pcie_ssd_read_reg(ssd, NVME_REG_CSTS, csts);

    if (!ret)
        ssd->csts = *csts;
u32 status=*csts;

dev_info(&ssd->pdev->dev,
         "CSTS raw       : 0x%08x\n", status);

dev_info(&ssd->pdev->dev,
         "Controller RDY : %u\n", !!(status & BIT(0)));

dev_info(&ssd->pdev->dev,
         "Controller CFS : %u\n", !!(status & BIT(1)));

dev_info(&ssd->pdev->dev,
         "Subsystem Reset: %u\n", !!(status & BIT(3)));
    return ret;
}

