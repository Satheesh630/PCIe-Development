
#include "../include/header.h"

static int nvme_alloc_queue(struct pcie_ssd_dev *ssd,
                            struct nvme_queue *q,
                            u16 qid)
{
    struct device *dev = &ssd->pdev->dev;

    q->qid = qid;
    q->depth = NVME_QUEUE_DEPTH;

    q->sq = dma_alloc_coherent(dev, NVME_IO_SQ_SIZE,
                               &q->sq_dma, GFP_KERNEL);
    if (!q->sq)
        return -ENOMEM;

    q->cq = dma_alloc_coherent(dev, NVME_IO_CQ_SIZE,
                               &q->cq_dma, GFP_KERNEL);
    if (!q->cq) {
        dma_free_coherent(dev, NVME_IO_SQ_SIZE,
                          q->sq, q->sq_dma);
        q->sq = NULL;
        return -ENOMEM;
    }

    memset(q->sq, 0, NVME_IO_SQ_SIZE);
    memset(q->cq, 0, NVME_IO_CQ_SIZE);

    q->sq_tail = 0;
    q->cq_head = 0;
    q->next_cid = 1;

    /*
     * Initial expected phase is 1.
     * Newly allocated CQ entries have phase 0.
     */
    q->phase = 1;

    mutex_init(&q->lock);

    return 0;
}

/* Allocate Admin SQ and CQ */
int nvme_alloc_admin_queues(struct pcie_ssd_dev *ssd)
{
    int ret;

    ret = nvme_alloc_queue(ssd, &ssd->admin_queue,
                           NVME_ADMIN_QID);
    if (ret)
        return ret;

    return 0;
}

/* Allocate I/O SQ and CQ */
int nvme_alloc_io_queues(struct pcie_ssd_dev *ssd)
{
    return nvme_alloc_queue(ssd, &ssd->io_queue,
                            NVME_IO_QID);
}

/* Release all queue memory */
void nvme_free_queues(struct pcie_ssd_dev *ssd)
{
    struct device *dev = &ssd->pdev->dev;
    struct nvme_queue *q;
    int i;

    for (i = 0; i < 2; i++) {
        q = (i == 0) ? &ssd->admin_queue :
                       &ssd->io_queue;

        if (q->sq) {
            dma_free_coherent(dev, NVME_IO_SQ_SIZE,
                              q->sq, q->sq_dma);
            q->sq = NULL;
        }

        if (q->cq) {
            dma_free_coherent(dev, NVME_IO_CQ_SIZE,
                              q->cq, q->cq_dma);
            q->cq = NULL;
        }
    }
}

