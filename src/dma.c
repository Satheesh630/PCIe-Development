#include "../include/header.h"
#define ADMIN_QUEUE_SIZE  4096
#define ADMIN_CQ 1024
int nvme_alloc_admin_queues(struct pcie_ssd_dev *ssd)
{
    struct device *dev = &ssd->pdev->dev;

    /* Allocate Admin Submission Queue */
    ssd->admin_sq = dma_alloc_coherent(
        dev,
        ADMIN_QUEUE_SIZE,
        &ssd->admin_sq_dma,
        GFP_KERNEL
    );

    if (!ssd->admin_sq)
        return -ENOMEM;

    /* Allocate Admin Completion Queue */
    ssd->admin_cq = dma_alloc_coherent(
        dev,
        ADMIN_CQ,
        &ssd->admin_cq_dma,
        GFP_KERNEL
    );

    if (!ssd->admin_cq) {
        dma_free_coherent(
            dev,
            ADMIN_CQ,
            ssd->admin_sq,
            ssd->admin_sq_dma
        );

        ssd->admin_sq = NULL;
        return -ENOMEM;
    }
ssd->admin_queue.cq = ssd->admin_cq;
ssd->admin_queue.cq_dma = ssd->admin_cq_dma;

ssd->admin_queue.sq = ssd->admin_sq;
ssd->admin_queue.sq_dma = ssd->admin_sq_dma;
    /* Initialize queue memory */
    memset(ssd->admin_sq, 0, ADMIN_QUEUE_SIZE);
    memset(ssd->admin_cq, 0, ADMIN_CQ);

    /* Initialize queue tracking */
    ssd->admin_sq_tail = 0;
    ssd->admin_cq_head = 0;
    ssd->admin_queue_depth = 64;
    ssd->admin_cq_phase = 1;

    dev_info(dev, "Admin SQ allocated\n");
    dev_info(dev, "Admin SQ CPU address: %p\n",
             ssd->admin_sq);
    dev_info(dev, "Admin SQ DMA address: %pad\n",
             &ssd->admin_sq_dma);

    dev_info(dev, "Admin CQ allocated\n");
    dev_info(dev, "Admin CQ CPU address: %p\n",
             ssd->admin_cq);
    dev_info(dev, "Admin CQ DMA address: %pad\n",
             &ssd->admin_cq_dma);

    return 0;
}
/*


int nvme_alloc_admin_queues(struct pcie_ssd_dev *ssd)
{
    struct device *dev = &ssd->pdev->dev;

    ssd->admin_sq = dma_alloc_coherent(
        dev,
        ADMIN_QUEUE_SIZE,
        &ssd->admin_sq_dma,
        GFP_KERNEL
    );

    if (!ssd->admin_sq)
        return -ENOMEM;

    ssd->admin_cq = dma_alloc_coherent(
        dev,
        ADMIN_QUEUE_SIZE,
        &ssd->admin_cq_dma,
        GFP_KERNEL
    );

    if (!ssd->admin_cq) {
        dma_free_coherent(
            dev,
            ADMIN_QUEUE_SIZE,
            ssd->admin_sq,
            ssd->admin_sq_dma
        );

        ssd->admin_sq = NULL;
        return -ENOMEM;
    }

    memset(ssd->admin_sq, 0, ADMIN_QUEUE_SIZE);
    memset(ssd->admin_cq, 0, ADMIN_QUEUE_SIZE);

    return 0;
}
*/
/* Free queue memory */
void nvme_free_queues(struct pcie_ssd_dev *ssd)
{
    struct device *dev = &ssd->pdev->dev;

    if (ssd->admin_sq) {
        dma_free_coherent(
            dev,
            ADMIN_QUEUE_SIZE,
            ssd->admin_sq,
            ssd->admin_sq_dma
        );

        ssd->admin_sq = NULL;
    }

    if (ssd->admin_cq) {
        dma_free_coherent(
            dev,
            ADMIN_QUEUE_SIZE,
            ssd->admin_cq,
            ssd->admin_cq_dma
        );

        ssd->admin_cq = NULL;
    }
}

