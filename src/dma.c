
#include "../include/header.h"

#define ADMIN_QUEUE_SIZE  4096

/* Allocate Admin Submission and Completion Queues */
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

