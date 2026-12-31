
#include "../include/header.h"

#define NVME_IDENTIFY_SIZE 4096

/* Identify Controller */
static void nvme_print_identify_controller(struct pcie_ssd_dev *ssd)
{
    struct nvme_id_ctrl *id =(struct nvme_id_ctrl *)ssd->identify_buffer;
    struct device *dev = &ssd->pdev->dev;
    dev_info(dev, "========== NVMe Controller Information ==========\n");

    dev_info(dev, "Vendor ID          : 0x%04X\n",
             le16_to_cpu(id->vid));

    dev_info(dev, "Subsystem Vendor ID : 0x%04X\n",
             le16_to_cpu(id->ssvid));

    dev_info(dev, "Serial Number      : %.*s\n",
             (int)sizeof(id->sn), id->sn);

    dev_info(dev, "Model Number       : %.*s\n",
             (int)sizeof(id->mn), id->mn);

    dev_info(dev, "Firmware Revision  : %.*s\n",
             (int)sizeof(id->fr), id->fr);

    dev_info(dev, "Controller ID      : %u\n",
             le16_to_cpu(id->cntlid));

    dev_info(dev, "NVMe Version       : %u.%u.%u\n",
             (le32_to_cpu(id->ver) >> 16) & 0xFFFF,
             (le32_to_cpu(id->ver) >> 8) & 0xFF,
             le32_to_cpu(id->ver) & 0xFF);

    dev_info(dev, "Max Data Transfer  : %u\n", id->mdts);

    dev_info(dev, "Admin Cmd Support  : 0x%04X\n",
             le16_to_cpu(id->oacs));

    dev_info(dev, "Namespace Count    : %u\n",
             le32_to_cpu(id->nn));

    dev_info(dev, "Optional Features  : 0x%02X\n",
             id->lpa);

    dev_info(dev, "Power States       : %u\n",
             id->npss + 1);

    dev_info(dev, "=================================================\n");
}

int nvme_identify_controller(struct pcie_ssd_dev *ssd)
{
    struct nvme_command cmd = {};
    struct nvme_completion cqe;
    int ret;

    ssd->identify_buffer = dma_alloc_coherent(
        &ssd->pdev->dev,
        NVME_IDENTIFY_SIZE,
        &ssd->identify_dma,
        GFP_KERNEL
    );

    if (!ssd->identify_buffer)
        return -ENOMEM;

    memset(ssd->identify_buffer, 0,
           NVME_IDENTIFY_SIZE);
cmd.identify.opcode = NVME_ADMIN_IDENTIFY;
cmd.identify.nsid = cpu_to_le32(0);

cmd.identify.dptr.prp1 = cpu_to_le64(ssd->identify_dma);

cmd.identify.cns = NVME_IDENTIFY_CTRL;

/*

    cmd.common.nsid = cpu_to_le32(0);

    cmd.common.prp1 = cpu_to_le64(ssd->identify_dma);
    cmd.common.prp2 = cpu_to_le64(0);

    // CNS = 1: Identify Controller 
    cmd.common.cdw10 = cpu_to_le32(NVME_IDENTIFY_CTRL);
*/
    ret = nvme_submit_admin_cmd(ssd, &cmd, &cqe);

    if (ret) {
        dev_err(&ssd->pdev->dev,
                "Identify Controller failed: %d\n", ret);
        goto free_buffer;
    }

    dev_info(&ssd->pdev->dev,
             "Identify Controller successful\n");
	nvme_print_identify_controller(ssd);
    return 0;

free_buffer:
    dma_free_coherent(&ssd->pdev->dev,
                      NVME_IDENTIFY_SIZE,
                      ssd->identify_buffer,
                      ssd->identify_dma);

    ssd->identify_buffer = NULL;

    return ret;
}


/* Identify Namespace */
int nvme_identify_namespace(struct pcie_ssd_dev *ssd)
{
    struct nvme_command cmd = {};
    struct nvme_completion cqe;
    int ret;

    ssd->identify_buffer = dma_alloc_coherent(
        &ssd->pdev->dev,
        NVME_IDENTIFY_SIZE,
        &ssd->identify_dma,
        GFP_KERNEL
    );
    if (!ssd->identify_buffer)
        return -EINVAL;

    memset(ssd->identify_buffer, 0,
           NVME_IDENTIFY_SIZE);
/*
    cmd.common.opcode = NVME_ADMIN_IDENTIFY;

    // Identify Namespace ID 1 
    cmd.common.nsid = cpu_to_le32(1);

    cmd.common.prp1 = cpu_to_le64(ssd->identify_dma);
    cmd.common.prp2 = cpu_to_le64(0);

    //  CNS = 0: Identify Namespace 
    cmd.common.cdw10 = cpu_to_le32(NVME_IDENTIFY_NS);
*/

cmd.identify.opcode = NVME_ADMIN_IDENTIFY;
cmd.identify.nsid = cpu_to_le32(1);

cmd.identify.dptr.prp1 = cpu_to_le64(ssd->identify_dma);

cmd.identify.cns = NVME_IDENTIFY_NS;    

ret = nvme_submit_admin_cmd(ssd, &cmd, &cqe);

    if (ret) {
        dev_err(&ssd->pdev->dev,
                "Identify Namespace failed: %d\n", ret);
        goto free_buf;
    }

    dev_info(&ssd->pdev->dev,
             "Identify Namespace successful\n");
	nvme_print_identify_controller(ssd);
free_buf: 
    dma_free_coherent(&ssd->pdev->dev,
                      NVME_IDENTIFY_SIZE,
                      ssd->identify_buffer,
                      ssd->identify_dma);
return 0;
}

int nvme_create_io_cq(struct pcie_ssd_dev *ssd)
{
    struct nvme_queue *q = &ssd->io_queue;

    struct nvme_command cmd = {};
    struct nvme_completion cqe;

    int ret;

    if (!q->cq)
        return -EINVAL;

//    cmd.common.opcode = NVME_ADMIN_CREATE_IO_CQ;

    /* CDW10:
     * Bits 15:0  = Queue Identifier
     * Bits 31:16 = Queue Size - 1
     */
  //  cmd.command.dw10 = cpu_to_le32(
    //    NVME_IO_QID |
      //  ((q->depth - 1) << 16)
   // );

    /*
     * CDW11:
     * Bit 0 = Physically Contiguous
     * Bit 1 = Interrupts Enabled
     *
     * IEN = 0 because this example uses polling.
     */
   // cmd.command.cdw11 = cpu_to_le32(BIT(0));

    /* Completion Queue DMA address */
   // cmd.command.prp1 = cpu_to_le64(q->cq_dma);
cmd.create_cq.opcode = NVME_ADMIN_CREATE_IO_CQ;

cmd.create_cq.prp1 = cpu_to_le64(q->cq_dma);

cmd.create_cq.cqid = cpu_to_le16(q->qid);

cmd.create_cq.qsize = cpu_to_le16(q->depth - 1);

cmd.create_cq.cq_flags = cpu_to_le16(BIT(0));

cmd.create_cq.irq_vector = cpu_to_le16(0);

    ret = nvme_submit_admin_cmd(ssd, &cmd, &cqe);

    if (ret) {
        dev_err(&ssd->pdev->dev,
                "Create I/O CQ failed: %d\n", ret);
        return ret;
    }

    dev_info(&ssd->pdev->dev,
             "I/O Completion Queue created\n");

    return 0;
}



int nvme_create_io_sq(struct pcie_ssd_dev *ssd)
{
    struct nvme_queue *q = &ssd->io_queue;

    struct nvme_command cmd = {};
    struct nvme_completion cqe;

    int ret;

    if (!q->sq || !q->cq)
        return -EINVAL;

//    cmd.common.opcode = NVME_ADMIN_CREATE_IO_SQ;

    /*
     * CDW10:
     * Bits 15:0  = Queue ID
     * Bits 31:16 = Queue Size - 1
     */
  /*  cmd.common.cdw10 = cpu_to_le32(
        NVME_IO_QID |
        ((q->depth - 1) << 16)
    );*/

    /*
     * CDW11:
     * Bit 0      = Physically Contiguous
     * Bits 2:1   = Queue Priority
     * Bits 31:16 = Associated CQ ID
     */
   /* cmd.common.cdw11 = cpu_to_le32(
        BIT(0) |
        (NVME_IO_QID << 16)
    );*/

    /* Submission Queue DMA address */
//    cmd.common.prp1 = cpu_to_le64(q->sq_dma);

cmd.create_sq.opcode = NVME_ADMIN_CREATE_IO_SQ;

cmd.create_sq.prp1 = cpu_to_le64(q->sq_dma);

cmd.create_sq.sqid = cpu_to_le16(q->qid);

cmd.create_sq.qsize = cpu_to_le16(q->depth - 1);

cmd.create_sq.sq_flags = cpu_to_le16(BIT(0));

cmd.create_sq.cqid = cpu_to_le16(q->qid);

    ret = nvme_submit_admin_cmd(ssd, &cmd, &cqe);

    if (ret) {
        dev_err(&ssd->pdev->dev,
                "Create I/O SQ failed: %d\n", ret);
        return ret;
    }

    dev_info(&ssd->pdev->dev,
             "I/O Submission Queue created\n");

    return 0;
}

