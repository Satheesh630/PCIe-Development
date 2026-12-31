
#include "../include/header.h"


int nvme_process_io_cq(struct pcie_ssd_dev *ssd,
                       u16 expected_cid,
                       struct nvme_completion *result,
                       unsigned long timeout_ms)
{
    struct nvme_queue *q = &ssd->io_queue;
    struct nvme_completion *cqe;
    unsigned long timeout;
    u16 status;
    u16 cid;
    u16 sq_id;
    u16 status_code;
    int ret;

    timeout = jiffies + msecs_to_jiffies(timeout_ms);

    do {
        cqe = &q->cq[q->cq_head];

        status = le16_to_cpu(READ_ONCE(cqe->status));

        /* Check whether this CQ entry belongs to the current phase. */
        if ((status & 1) == q->phase) {

            /* Ensure the rest of the CQE is visible after phase check. */
            dma_rmb();

            cid = le16_to_cpu(cqe->cid);
            sq_id = le16_to_cpu(cqe->sq_id);

            if (cid != expected_cid) {
                dev_err(&ssd->pdev->dev,
                        "CID mismatch: expected %u, received %u\n",
                        expected_cid, cid);
                return -EIO;
            }

            if (sq_id != q->qid) {
                dev_err(&ssd->pdev->dev,
                        "SQID mismatch: expected %u, received %u\n",
                        q->qid, sq_id);
                return -EIO;
            }

            if (result)
                memcpy(result, cqe, sizeof(*result));

            /*
             * Advance completion queue head.
             */
            q->cq_head++;

            if (q->cq_head == q->depth) {
                q->cq_head = 0;
                q->phase ^= 1;
            }

            /*
             * Notify controller that host consumed this CQ entry.
             */
            ret = nvme_ring_doorbell(ssd,
                                     q->qid,
                                     true,
                                     q->cq_head);

            if (ret)
                return ret;

            /*
             * NVMe completion status:
             * Bits [15:1] = Status Code Type + Status Code
             * Bit 0      = Phase Tag
             */
            status_code = status & 0xFFFE;

            if (status_code) {
                dev_err(&ssd->pdev->dev,
                        "NVMe I/O command failed: status=0x%04x\n",
                        status_code);
                return -EIO;
            }

            return 0;
        }

        usleep_range(100, 200);

    } while (time_before(jiffies, timeout));

    dev_err(&ssd->pdev->dev,
            "I/O completion timeout for CID %u\n",
            expected_cid);

    return -ETIMEDOUT;
}


int nvme_submit_io_cmd(struct pcie_ssd_dev *ssd,
                       struct nvme_command *cmd,
                       struct nvme_completion *result)
{
    struct nvme_queue *q = &ssd->io_queue;
    struct nvme_command *entry;

    u16 cid;
    int ret;

    if (!q->sq || !q->cq || !cmd)
        return -EINVAL;

    mutex_lock(&q->lock);

    cid = q->next_cid++;

    cmd->cid = cpu_to_le16(cid);

    entry = &q->sq[q->sq_tail];

    memcpy(entry, cmd, sizeof(*cmd));

    dma_wmb();

    q->sq_tail++;

    if (q->sq_tail == q->depth)
        q->sq_tail = 0;

    ret = nvme_ring_doorbell(
        ssd, q->qid, false, q->sq_tail);

    if (!ret) {
        ret = nvme_process_io_cq(
            ssd, cid, result, 5000);
    }

    mutex_unlock(&q->lock);

    return ret;
}
