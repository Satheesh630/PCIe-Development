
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
int nvme_read_cap(struct pcie_ssd_dev *ssd, u64 *cap)
{
    if (!ssd || !ssd->bar0 || !cap)
        return -EINVAL;

    if (ssd->bar0_len < sizeof(u64))
        return -EINVAL;

    *cap = readq(ssd->bar0 + NVME_REG_CAP);

    ssd->cap = *cap;

    return 0;
}

/* Read NVMe version */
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

    return ret;
}

