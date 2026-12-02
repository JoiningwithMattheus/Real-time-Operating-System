#include <linux/completion.h>
#include <linux/device.h>
#include <linux/dmaengine.h>
#include <linux/dma-mapping.h>
#include <linux/errno.h>
#include <linux/err.h>
#include <linux/gfp.h>
#include <linux/jiffies.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/types.h>

#define VINH_DMA_MEMCPY_DEFAULT_SIZE 4096U
#define VINH_DMA_MEMCPY_DEFAULT_TIMEOUT_MS 3000U
#define VINH_DMA_MEMCPY_MAX_SIZE 65536U

static unsigned int transfer_size = VINH_DMA_MEMCPY_DEFAULT_SIZE;
module_param(transfer_size, uint, 0444);
MODULE_PARM_DESC(transfer_size, "DMA memcpy transfer size in bytes");

static unsigned int timeout_ms = VINH_DMA_MEMCPY_DEFAULT_TIMEOUT_MS;
module_param(timeout_ms, uint, 0444);
MODULE_PARM_DESC(timeout_ms, "DMA memcpy timeout in milliseconds");

struct vinh_dma_memcpy_ctx {
	struct dma_chan *chan;
	struct device *dma_dev;
	void *src_cpu;
	void *dst_cpu;
	dma_addr_t src_dma;
	dma_addr_t dst_dma;
	struct completion complete;
	dma_cookie_t cookie;
};

static struct vinh_dma_memcpy_ctx ctx;

static void vinh_dma_memcpy_complete(void *param)
{
	struct completion *done = param;

	complete(done);
}

static void vinh_dma_fill_buffers(u8 *src, u8 *dst, unsigned int len)
{
	unsigned int i;

	for (i = 0; i < len; i++) {
		src[i] = (u8)(0x5aU ^ (i & 0xffU));
		dst[i] = 0;
	}
}

static void vinh_dma_cleanup(void)
{
	if (ctx.chan)
		dmaengine_terminate_sync(ctx.chan);

	if (ctx.src_cpu) {
		dma_free_coherent(ctx.dma_dev, transfer_size,
				  ctx.src_cpu, ctx.src_dma);
		ctx.src_cpu = NULL;
	}

	if (ctx.dst_cpu) {
		dma_free_coherent(ctx.dma_dev, transfer_size,
				  ctx.dst_cpu, ctx.dst_dma);
		ctx.dst_cpu = NULL;
	}

	if (ctx.chan) {
		dma_release_channel(ctx.chan);
		ctx.chan = NULL;
	}

	ctx.dma_dev = NULL;
}

static int __init vinh_dma_memcpy_init(void)
{
	struct dma_async_tx_descriptor *desc;
	enum dma_status status;
	dma_cap_mask_t mask;
	unsigned long wait_ret;
	int ret;

	memset(&ctx, 0, sizeof(ctx));

	if (transfer_size == 0 || transfer_size > VINH_DMA_MEMCPY_MAX_SIZE) {
		pr_err("vinh_dma_memcpy: transfer_size must be 1..%u\n",
		       VINH_DMA_MEMCPY_MAX_SIZE);
		return -EINVAL;
	}

	dma_cap_zero(mask);
	dma_cap_set(DMA_MEMCPY, mask);

	ctx.chan = dma_request_channel(mask, NULL, NULL);
	if (!ctx.chan) {
		pr_err("vinh_dma_memcpy: no DMA_MEMCPY-capable DMAengine channel available\n");
		pr_err("vinh_dma_memcpy: keep vinh_dma_demo as fallback evidence for DMA-safe memory concepts\n");
		return -ENODEV;
	}

	ctx.dma_dev = dmaengine_get_dma_device(ctx.chan);
	if (!ctx.dma_dev) {
		pr_err("vinh_dma_memcpy: dmaengine_get_dma_device returned NULL\n");
		ret = -ENODEV;
		goto fail;
	}

	ctx.src_cpu = dma_alloc_coherent(ctx.dma_dev, transfer_size,
					&ctx.src_dma, GFP_KERNEL);
	if (!ctx.src_cpu) {
		pr_err("vinh_dma_memcpy: failed to allocate source buffer\n");
		ret = -ENOMEM;
		goto fail;
	}

	ctx.dst_cpu = dma_alloc_coherent(ctx.dma_dev, transfer_size,
					&ctx.dst_dma, GFP_KERNEL);
	if (!ctx.dst_cpu) {
		pr_err("vinh_dma_memcpy: failed to allocate destination buffer\n");
		ret = -ENOMEM;
		goto fail;
	}

	vinh_dma_fill_buffers(ctx.src_cpu, ctx.dst_cpu, transfer_size);
	init_completion(&ctx.complete);

	desc = dmaengine_prep_dma_memcpy(ctx.chan, ctx.dst_dma, ctx.src_dma,
					 transfer_size,
					 DMA_PREP_INTERRUPT | DMA_CTRL_ACK);
	if (!desc) {
		pr_err("vinh_dma_memcpy: dmaengine_prep_dma_memcpy failed\n");
		ret = -EIO;
		goto fail;
	}

	desc->callback = vinh_dma_memcpy_complete;
	desc->callback_param = &ctx.complete;

	ctx.cookie = dmaengine_submit(desc);
	ret = dma_submit_error(ctx.cookie);
	if (ret) {
		pr_err("vinh_dma_memcpy: dmaengine_submit failed: %d\n", ret);
		goto fail;
	}

	dma_async_issue_pending(ctx.chan);

	wait_ret = wait_for_completion_timeout(&ctx.complete,
					       msecs_to_jiffies(timeout_ms));
	if (!wait_ret) {
		pr_err("vinh_dma_memcpy: timeout after %u ms\n", timeout_ms);
		ret = -ETIMEDOUT;
		goto fail;
	}

	status = dma_async_is_tx_complete(ctx.chan, ctx.cookie, NULL, NULL);
	if (status != DMA_COMPLETE) {
		pr_err("vinh_dma_memcpy: transfer did not complete cleanly, status=%d\n",
		       status);
		ret = -EIO;
		goto fail;
	}

	if (memcmp(ctx.src_cpu, ctx.dst_cpu, transfer_size) != 0) {
		pr_err("vinh_dma_memcpy: destination buffer does not match source\n");
		ret = -EIO;
		goto fail;
	}

	pr_info("vinh_dma_memcpy: DMAengine memcpy verified: %u bytes copied correctly\n",
		transfer_size);
	pr_info("vinh_dma_memcpy: channel device=%s src_dma=%pad dst_dma=%pad\n",
		dev_name(ctx.dma_dev), &ctx.src_dma, &ctx.dst_dma);

	return 0;

fail:
	vinh_dma_cleanup();
	return ret;
}

static void __exit vinh_dma_memcpy_exit(void)
{
	vinh_dma_cleanup();
	pr_info("vinh_dma_memcpy: unloaded\n");
}

module_init(vinh_dma_memcpy_init);
module_exit(vinh_dma_memcpy_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vinh");
MODULE_DESCRIPTION("DMAengine memory-to-memory memcpy test client");
