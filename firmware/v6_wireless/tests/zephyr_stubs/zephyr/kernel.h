#pragma once
#include <zephyr/test_stub_common.h>

struct k_msgq { int dummy; };
#define K_MSGQ_DEFINE(name, msg_size, max_msgs, align) struct k_msgq name
#define K_NO_WAIT 0
#define K_MSEC(ms) (ms)

int k_msgq_put(struct k_msgq *queue, const void *data, int timeout);
int k_msgq_get(struct k_msgq *queue, void *data, int timeout);
void k_sleep(int milliseconds);
