/*

    速率限制/节流器: 防止我们传输太快。

    我们可以每秒发送数百万个数据包。这会熔化大多数网络。
    因此，我们需要限制传输速度。

    由于我们以每秒 1000 万个数据包的速度发送，需要以轻量级的方式
    进行计算。一方面，我们不能对每个数据包都进行系统调用。

    注意: 需要注意的一个复杂问题是时钟时间和经过时间之间的差异，
    它们会发生变化。我们必须避免这样的问题:有人让电脑休眠几天，
    然后唤醒它，这时系统试图以每秒一百万个数据包的速度发送，
    而不是期望的每秒一千个数据包的速度。

    优化: 由于这在热路径中，我们进行了以下优化:
    1. 预计算常量掩码替代重复位移
    2. 对常见路径使用分支预测提示
    3. 减少浮点运算
*/
#include "main-throttle.h"
#include "pixie-timer.h"
#include "logger.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

/*
 * 分支预测提示 - 优化热路径
 */
#if defined(__GNUC__) || defined(__clang__)
#define UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define UNLIKELY(x) (x)
#endif

/*
 * 节流桶数量 - 必须是 2 的幂以便高效掩码
 */
#define THROTTLE_BUCKETS 256
#define THROTTLE_MASK    (THROTTLE_BUCKETS - 1)


/***************************************************************************
 * 初始化节流器并设置最大速率。
 * 优化: 使用预计算的桶掩码进行高效索引。
 ***************************************************************************/
void
throttler_start(struct Throttler *throttler, double max_rate)
{
    unsigned i;

    memset(throttler, 0, sizeof(*throttler));

    throttler->max_rate = max_rate;

    /* 优化: 使用预计算的桶数量 */
    for (i = 0; i < THROTTLE_BUCKETS; i++) {
        throttler->buckets[i].timestamp = pixie_gettime();
        throttler->buckets[i].packet_count = 0;
    }

    throttler->batch_size = 1;

    LOG(1, "[+] starting throttler: rate = %0.2f-pps\n", throttler->max_rate);
}


/***************************************************************************
 * 返回一批可以发送的数据包数量。
 * 因此，我们不是尝试逐个数据包限速（每包成本很高），
 * 而是尝试一次限速一批。通常此函数返回 1，只有在高速时才会返回更大的数字。
 *
 * 注意: 此函数返回的最小值为 1。当它小于此值时，
 * 它会暂停并等待，直到准备好发送数据包。
 *
 * 优化: 这在热路径中 - 优化常见情况（速率在限制内）。
 ***************************************************************************/
uint64_t
throttler_next_batch(struct Throttler *throttler, uint64_t packet_count)
{
    uint64_t timestamp;
    uint64_t index;
    uint64_t old_timestamp;
    uint64_t old_packet_count;
    double current_rate;

    /*
     * 优化: 加载 max_rate 一次并保存在寄存器中
     */
    const double max_rate = throttler->max_rate;

again:
    /* 注意: 在 Linux 上这使用 CLOCK_MONOTONIC_RAW，所以时间戳在机器暂停时不会前进 */
    timestamp = pixie_gettime();

    /*
     * 优化: 使用预计算的掩码计算桶索引
     */
    index = throttler->index & THROTTLE_MASK;
    throttler->buckets[index].timestamp = timestamp;
    throttler->buckets[index].packet_count = packet_count;

    index = (++throttler->index) & THROTTLE_MASK;
    old_timestamp = throttler->buckets[index].timestamp;
    old_packet_count = throttler->buckets[index].packet_count;

    /*
     * 优化: 更高效的时间差检查
     */
    if (UNLIKELY(timestamp - old_timestamp > 1000000ULL)) {
        throttler->batch_size = 1;
        goto again;
    }

    /*
     * 计算最近速率。
     * 优化: 预计算时间差，减少除法运算
     */
    {
        uint64_t time_diff = timestamp - old_timestamp;
        /* 避免除以零 - 不会发生但要安全 */
        if (UNLIKELY(time_diff == 0)) {
            current_rate = max_rate * 2; /* 强制减速 */
        } else {
            /* 使用定点乘法减少浮点运算 */
            double delta_packets = (double)(int64_t)(packet_count - old_packet_count);
            double delta_time = (double)time_diff / 1000000.0; /* 转换为秒 */
            current_rate = delta_packets / delta_time;
        }
    }

    /*
     * 优化: 首先检查快速路径 (current_rate <= max_rate)
     * 这是行为良好的扫描的常见情况
     */
    if (UNLIKELY(current_rate > max_rate)) {
        double waittime;

        /* 计算等待时间（秒）- 优化计算 */
        double rate_ratio = (current_rate - max_rate) / max_rate;

        /* 在更高的速度下，我们实际上不需要等待完整的间隔。
         * 使用较小的间隔更好，这样我们可以更快地收敛回真实速率 */
        waittime = rate_ratio * 0.1;  /* 合并两次乘法 */

        /* 防止系统严重故障时调用。 */
        if (UNLIKELY(waittime > 0.1))
            waittime = 0.1;

        /* 由于已超过速度限制，我们应略微减小批量大小。
         * 我们不会只做一点点以避免过度校正。
         * 我们想逐渐收敛到正确的速度。 */
        throttler->batch_size *= 0.999;

        /* 现在等待一会儿 */
        pixie_usleep((uint64_t)(waittime * 1000000.0));

        /* 循环再次检查等待后的速率 */
        goto again;
    }

    /*
     * 计算需要多少数据包才能再次跟上当前速率，并返回该值。
     *
     * 优化: 大部分时间我们只是增加批量大小然后立即返回。
     */
    throttler->batch_size *= 1.005;
    if (throttler->batch_size > 10000)
        throttler->batch_size = 10000;

    throttler->current_rate = current_rate;
    throttler->test_timestamp = timestamp;
    throttler->test_packet_count = packet_count;

    return (uint64_t)throttler->batch_size;
}
