
#ifndef NVME_COMMANDS_H
#define NVME_COMMANDS_H

#include"header.h"

#include <linux/types.h>

/* NVMe Submission Queue Entry: 64 bytes */
struct nvme_command {
    __u8  opcode;
    __u8  flags;
    __le16 cid;

    __le32 nsid;
    __le32 cdw2;
    __le32 cdw3;

    __le64 mptr;
    __le64 prp1;
    __le64 prp2;

    __le32 cdw10;
    __le32 cdw11;
    __le32 cdw12;
    __le32 cdw13;
    __le32 cdw14;
    __le32 cdw15;
} __attribute__((packed));

/* NVMe Completion Queue Entry: 16 bytes */
struct nvme_completion {
    __le32 result;
    __le32 rsvd;
    __le16 sq_head;
    __le16 sq_id;
    __le16 cid;
    __le16 status;
} __attribute__((packed));

/* NVMe opcodes */
#define NVME_ADMIN_IDENTIFY          0x06
#define NVME_ADMIN_CREATE_IO_SQ      0x01
#define NVME_ADMIN_CREATE_IO_CQ      0x05

#define NVME_IDENTIFY_NS             0x00
#define NVME_IDENTIFY_CTRL           0x01

/* Queue settings */
#define NVME_ADMIN_QID               0
#define NVME_IO_QID                  1

#define NVME_QUEUE_DEPTH             64

#define NVME_ADMIN_SQ_SIZE \
    (NVME_QUEUE_DEPTH * sizeof(struct nvme_command))

#define NVME_ADMIN_CQ_SIZE \
    (NVME_QUEUE_DEPTH * sizeof(struct nvme_completion))

#define NVME_IO_SQ_SIZE \
    (NVME_QUEUE_DEPTH * sizeof(struct nvme_command))

#define NVME_IO_CQ_SIZE \
    (NVME_QUEUE_DEPTH * sizeof(struct nvme_completion))

#endif

