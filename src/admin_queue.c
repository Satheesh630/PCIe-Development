
#include "../include/header.h"
/*The three registers tell the NVMe controller:
These are the location spaces in NVMe controller
Register	Information
AQA	Admin queue Attributes register  32 bit register 0x24  it is devided into 2 parts 0-15 for Admission submision queue and from 16-31 ACSQ
we have to write depth-1 in that field i.e aqa=((64-1)<<16)|(64-1) for bots ASQS, ACSQ
 
ASQ	Holds Base Address of Admin submission queue DMA address
ACQ	Base Of Admin completion queue DMA address
ASQ and ACQ are device-visible DMA addresses, not CPU virtual addresses.*/

int nvme_configure_admin_queue(struct pcie_ssd_dev *ssd)
{
    struct nvme_queue *q = &ssd->admin_queue;
    u32 aqa;

    dev_info(&ssd->pdev->dev,
             "SQ pointer = %p\n", q->sq);

    dev_info(&ssd->pdev->dev,
             "CQ pointer = %p\n", q->cq);

    dev_info(&ssd->pdev->dev,
             "Queue depth = %u\n", q->depth);

    if (!q->sq || !q->cq) {
        dev_err(&ssd->pdev->dev,
                "Invalid SQ or CQ pointer\n");
        return -EINVAL;
    }

    if (!q->depth) {
        dev_err(&ssd->pdev->dev,
                "Queue depth is zero\n");
        return -EINVAL;
    }

    aqa = ((q->depth - 1) << 16) |
          (q->depth - 1);

    writel(aqa, ssd->bar0 + NVME_REG_AQA);

    writeq((u64)q->sq_dma,
           ssd->bar0 + NVME_REG_ASQ);

    writeq((u64)q->cq_dma,
           ssd->bar0 + NVME_REG_ACQ);

    dev_info(&ssd->pdev->dev,
             "Admin queue configured: depth=%u AQA=0x%x\n",
             q->depth, aqa);

    return 0;
}
/*
int nvme_configure_admin_queue(struct pcie_ssd_dev *ssd)
{
    struct nvme_queue *q = &ssd->admin_queue;
    u32 aqa;
	q->depth=ADMIN_QUEUE_DEPTH;
    if (!q->sq || !q->cq){
	pr_err("Invalid queue depth\n");
	return -EINVAL;  
	}
    
     * AQA:
     * Bits 11:0  = Admin SQ size - 1
     * Bits 27:16 = Admin CQ size - 1
    
    aqa = ((q->depth - 1) << 16) |
          (q->depth - 1);

    
     * Controller must be disabled and ready
     * state must be zero before configuring.
     *
     * This function assumes that precondition.
     

    writel(aqa, ssd->bar0 + NVME_REG_AQA);

    writeq((u64)q->sq_dma,
           ssd->bar0 + NVME_REG_ASQ);

    writeq((u64)q->cq_dma,
           ssd->bar0 + NVME_REG_ACQ);
	pr_info("admin queue successfull \n");

    return 0;
}
*/
int nvme_process_admin_cq(struct pcie_ssd_dev *ssd,
                          u16 expected_cid,
                          struct nvme_completion *result,
                          unsigned long timeout_ms)
{
    struct nvme_queue *q = &ssd->admin_queue;
    struct nvme_completion *cqe;
    unsigned long timeout;
    u16 status;

    timeout = jiffies + msecs_to_jiffies(timeout_ms);

    do {
        cqe = &q->cq[q->cq_head];

        status = le16_to_cpu(READ_ONCE(cqe->status));

        if ((status & 1) == q->phase) {
	dev_info(&ssd->pdev->dev,
         "CQ status raw = 0x%04x, phase = %u, head = %u\n",
         status, q->phase, q->cq_head);

            dma_rmb();

            if (le16_to_cpu(cqe->command_id) != expected_cid)
                return -EIO;

            if (le16_to_cpu(cqe->sq_id) != q->qid)
                return -EIO;

            if (result)
                memcpy(result, cqe, sizeof(*result));

            q->cq_head++;

            if (q->cq_head == q->depth) {
                q->cq_head = 0;
                q->phase ^= 1;
            }

            return nvme_ring_doorbell(
                ssd, q->qid, true, q->cq_head);
        }

        usleep_range(100, 200);

    } while (time_before(jiffies, timeout));

    return -ETIMEDOUT;
}

int nvme_submit_admin_cmd(struct pcie_ssd_dev *ssd,
                          struct nvme_command *cmd,
                          struct nvme_completion *result)
{
    struct nvme_queue *q = &ssd->admin_queue;
    struct nvme_command *entry;
    u16 cid;
    int ret;
dev_info(&ssd->pdev->dev,
         "Admin SQ: %p, Admin CQ: %p, CMD: %p\n",
         q->sq, q->cq, cmd);

dev_info(&ssd->pdev->dev,
         "Admin depth: %u, QID: %u\n",
         q->depth, q->qid);


if (!q->sq || !q->cq || !cmd) {
    dev_err(&ssd->pdev->dev,
            "Invalid Admin Queue pointers\n");
    return -EINVAL;
}
    mutex_lock(&q->lock);

    cid = q->next_cid++;

    cmd->common.command_id = cpu_to_le16(cid);

    entry = &q->sq[q->sq_tail];

    memcpy(entry, cmd, sizeof(*cmd));

    /*
     * Ensure command is visible before
     * notifying the controller.
     */
    dma_wmb();

    q->sq_tail++;

    if (q->sq_tail == q->depth)
        q->sq_tail = 0;
dev_info(&ssd->pdev->dev,
         "Admin command opcode = 0x%x\n",
         cmd->common.opcode);

dev_info(&ssd->pdev->dev,
         "Admin command CID = %u\n", cid);

dev_info(&ssd->pdev->dev,
         "SQ tail = %u\n", q->sq_tail);

dev_info(&ssd->pdev->dev,
         "SQ DMA = %pad\n", &q->sq_dma);


    ret = nvme_ring_doorbell(
        ssd, q->qid, false, q->sq_tail);

	dev_info(&ssd->pdev->dev,"SQ doorbell returned: %d\n", ret);
    if (!ret) {
        ret = nvme_process_admin_cq(ssd, cid, result, 5000);
	dev_info(&ssd->pdev->dev,
         "Admin CQ processing returned: %d\n", ret);
	}

    mutex_unlock(&q->lock);

    return ret;
}

