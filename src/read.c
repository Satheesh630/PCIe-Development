// SPDX-License-Identifier: GPL-2.0
/*
 * nvme_read.c
 *
 * 1. Controller bring-up   : nvme_init_controller(), nvme_setup_io_path()
 * 2. LBA size from Identify: nvme_get_lba_size()
 * 3. The READ command      : nvme_read_blocks()
 * 4. Cleanup               : nvme_teardown()
 *
 * Requires the header fixes in header_changes.h.
 */
#include "../include/header.h"

#ifndef NVME_CMD_READ
#define NVME_CMD_READ            0x02   /* NVM command set: Read */
#endif
#ifndef NVME_ADMIN_SET_FEATURES
#define NVME_ADMIN_SET_FEATURES  0x09
#endif
#define NVME_FEAT_NUM_QUEUES     0x07

/* CC register: IOSQES = bits 19:16 (6 -> 64 B), IOCQES = bits 23:20 (4 -> 16 B) */
#define NVME_CC_IOSQES           (6U << 16)
#define NVME_CC_IOCQES           (4U << 20)
/* CC.MPS = 0 (4 KB pages), CC.CSS = 0 (NVM command set), CC.AMS = 0 */

#define NVME_PAGE_SIZE           4096
/* Without a PRP list we can describe at most 2 pages (PRP1 + PRP2) */
#define NVME_MAX_READ_BYTES      (2 * NVME_PAGE_SIZE)


/* ------------------------------------------------------------------ */
/* 1. Controller bring-up                                              */
/* ------------------------------------------------------------------ */

int nvme_init_controller(struct pcie_ssd_dev *ssd)
{
    u64 cap;
    u32 cc, timeout_ms;
    int ret;

    ret = nvme_read_cap(ssd, &cap);
    if (ret)
        return ret;

    /* CAP.DSTRD = bits 35:32 -> stride = 4 << DSTRD bytes */
    ssd->doorbell_stride = 4U << ((cap >> 32) & 0xf);

    /* CAP.TO = bits 31:24, in 500 ms units */
    timeout_ms = (((cap >> 24) & 0xff) + 1) * 500;

    /* Step 1: disable controller (CC.EN = 0) and wait for RDY = 0 */
    ret = pcie_ssd_write_reg(ssd, NVME_REG_CC, 0);
    if (ret)
        return ret;

    ret = nvme_wait_ready(ssd, false, timeout_ms);
    if (ret)
        return ret;

    /* Step 2: allocate admin queues and tell the controller where they are */
    ret = nvme_alloc_admin_queues(ssd);
    if (ret)
        return ret;

    ret = nvme_configure_admin_queue(ssd);
    if (ret)
        goto err_free;

    /* Step 3: enable controller and wait for RDY = 1 */
    cc = NVME_CC_ENABLE | NVME_CC_IOSQES | NVME_CC_IOCQES;

    ret = pcie_ssd_write_reg(ssd, NVME_REG_CC, cc);
    if (ret)
        goto err_free;

    ret = nvme_wait_ready(ssd, true, timeout_ms);
    if (ret)
        goto err_free;

    ret = nvme_validate_controller(ssd);
    if (ret)
        goto err_disable;

    ssd->controller_ready = true;
    return 0;

err_disable:
    pcie_ssd_write_reg(ssd, NVME_REG_CC, 0);
    nvme_wait_ready(ssd, false, timeout_ms);
err_free:
    nvme_free_queues(ssd);
    return ret;
}

/* Ask for 1 I/O SQ + 1 I/O CQ (values are zero-based, so 0 = one queue) */
static int nvme_set_num_queues(struct pcie_ssd_dev *ssd)
{
    struct nvme_command cmd = {};
    struct nvme_completion cqe;

    cmd.opcode = NVME_ADMIN_SET_FEATURES;
    cmd.cdw10 = cpu_to_le32(NVME_FEAT_NUM_QUEUES);
    cmd.cdw11 = cpu_to_le32(0);

    return nvme_submit_admin_cmd(ssd, &cmd, &cqe);
}

/* Disable the controller FIRST, then free DMA memory it might still touch */
void nvme_teardown(struct pcie_ssd_dev *ssd)
{
    if (!ssd)
        return;

    pcie_ssd_write_reg(ssd, NVME_REG_CC, 0);
    nvme_wait_ready(ssd, false, 5000);

    nvme_free_queues(ssd);

    if (ssd->identify_buffer) {
        dma_free_coherent(&ssd->pdev->dev, NVME_PAGE_SIZE,
                          ssd->identify_buffer, ssd->identify_dma);
        ssd->identify_buffer = NULL;
    }

    ssd->controller_ready = false;
}

/* Everything needed before the first I/O command can be sent */
int nvme_setup_io_path(struct pcie_ssd_dev *ssd)
{
    int ret;

    ret = nvme_init_controller(ssd);
    if (ret)
        return ret;

    ret = nvme_identify_controller(ssd);
    if (ret)
        goto err;

    ret = nvme_identify_namespace(ssd);
    if (ret)
        goto err;

    ret = nvme_set_num_queues(ssd);
    if (ret)
        goto err;

    ret = nvme_alloc_io_queues(ssd);
    if (ret)
        goto err;

    /* CQ must exist before the SQ that points to it */
    ret = nvme_create_io_cq(ssd);
    if (ret)
        goto err;

    ret = nvme_create_io_sq(ssd);
    if (ret)
        goto err;

    return 0;

err:
    nvme_teardown(ssd);
    return ret;
}


/* ------------------------------------------------------------------ */
/* 2. LBA size, read from the Identify Namespace data                  */
/* ------------------------------------------------------------------ */

/*
 * Identify Namespace layout (the buffer filled by nvme_identify_namespace):
 *   byte 26        FLBAS  - bits 3:0 = index of the LBA format in use
 *   byte 128 + 4*i LBAF[i] - bits 23:16 = LBADS (LBA size = 2^LBADS)
 */
int nvme_get_lba_size(struct pcie_ssd_dev *ssd, u32 *lba_size)
{
    u8 *ns = ssd->identify_buffer;
    u8 fmt, lbads;
    u32 lbaf;

    if (!ns || !lba_size)
        return -EINVAL;

    fmt = ns[26] & 0x0f;
    lbaf = le32_to_cpu(*(__le32 *)(ns + 128 + 4 * fmt));
    lbads = (lbaf >> 16) & 0xff;

    if (lbads < 9 || lbads > 16)
        return -EINVAL;

    *lba_size = 1U << lbads;
    return 0;
}


/* ------------------------------------------------------------------ */
/* 3. The READ command                                                 */
/* ------------------------------------------------------------------ */

/*
 * Read 'nblocks' logical blocks starting at 'slba' from namespace 'nsid'
 * into 'destination' (a normal kernel buffer of at least nblocks*lba_size).
 *
 * The controller can only DMA into memory we hand it as a DMA address, so
 * we use a coherent bounce buffer and memcpy into 'destination' afterwards.
 *
 * Limit: nblocks*lba_size <= 8 KB (PRP1 + PRP2). Larger reads need a PRP list.
 */
int nvme_read_blocks(struct pcie_ssd_dev *ssd, u32 nsid, u64 slba,
                     u16 nblocks, u32 lba_size, void *destination)
{
    struct nvme_command cmd = {};
    struct nvme_completion cqe;
    dma_addr_t dma;
    size_t len;
    void *buf;
    int ret;

    if (!ssd || !destination || !nblocks || !lba_size)
        return -EINVAL;

    if (!ssd->controller_ready || !ssd->io_queue.sq)
        return -ENODEV;

    len = (size_t)nblocks * lba_size;
    if (len > NVME_MAX_READ_BYTES)
        return -EINVAL;

    /*
     * dma_alloc_coherent() returns memory aligned to at least PAGE_SIZE
     * (rounded up), so PRP1 is page aligned and PRP2 = PRP1 + 4096 is valid.
     */
    buf = dma_alloc_coherent(&ssd->pdev->dev, len, &dma, GFP_KERNEL);
    if (!buf)
        return -ENOMEM;

    /* ---- fill the 64-byte submission entry ---- */
    cmd.opcode = NVME_CMD_READ;                       /* 0x02 */
    cmd.flags  = 0;                                   /* PRP, no fused ops */
    cmd.nsid   = cpu_to_le32(nsid);                   /* usually 1 */
    cmd.prp1   = cpu_to_le64(dma);                    /* first page */
    cmd.prp2   = (len > NVME_PAGE_SIZE) ?
                 cpu_to_le64(dma + NVME_PAGE_SIZE) :  /* second page */
                 cpu_to_le64(0);
    cmd.cdw10  = cpu_to_le32(lower_32_bits(slba));    /* SLBA low  */
    cmd.cdw11  = cpu_to_le32(upper_32_bits(slba));    /* SLBA high */
    cmd.cdw12  = cpu_to_le32(nblocks - 1);            /* NLB, zero-based */
    /* cdw13..15 = 0 (no dataset mgmt, no protection info) */

    /* copies to SQ, rings SQ doorbell, polls CQ, rings CQ doorbell */
    ret = nvme_submit_io_cmd(ssd, &cmd, &cqe);
    if (!ret)
        memcpy(destination, buf, len);

    dma_free_coherent(&ssd->pdev->dev, len, buf, dma);
    return ret;
}
