
#include "../include/header.h"

/* Wait for controller ready/not-ready */
int nvme_wait_ready(struct pcie_ssd_dev *ssd,
                    bool ready,
                    unsigned long timeout_ms)
{
    u32 csts;
    unsigned long timeout;

    timeout = jiffies +
              msecs_to_jiffies(timeout_ms);

    do {
        if (nvme_read_csts(ssd, &csts))
            return -EIO;

        if (!!(csts & NVME_CSTS_RDY) == ready)
            return 0;

        usleep_range(1000, 2000);

    } while (time_before(jiffies, timeout));

    dev_err(&ssd->pdev->dev,
            "Controller readiness timeout\n");

    return -ETIMEDOUT;
}

/* Validate controller status */
int nvme_validate_controller(struct pcie_ssd_dev *ssd)
{
    u32 csts;
    int ret;

    ret = nvme_read_csts(ssd, &csts);

    if (ret)
        return ret;

    if (csts & BIT(1)) {
        dev_err(&ssd->pdev->dev,
                "NVMe controller fatal status\n");
        return -EIO;
    }

    return 0;
}

