#include <linux/dma-mapping.h>
#include <linux/errno.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/types.h>

#define VINH_DMA_NAME "vinh-dma-demo"
#define VINH_DMA_PATTERN 0x56494e48U
#define VINH_DMA_MAX_SIZE 65536U

static unsigned int buffer_size = 4096;
module_param(buffer_size, uint, 0444);
MODULE_PARM_DESC(buffer_size, "DMA coherent buffer size in bytes");

static struct platform_device *vinh_dma_pdev;
static void *dma_cpu_addr;
static dma_addr_t dma_bus_addr;

static int vinh_dma_fill_and_verify(void)
{
    u32 *words = dma_cpu_addr;
    unsigned int word_count = buffer_size / sizeof(*words);
    unsigned int i;

    for (i = 0; i < word_count; i++)
        words[i] = VINH_DMA_PATTERN ^ i;

    for (i = 0; i < word_count; i++) {
        if (words[i] != (VINH_DMA_PATTERN ^ i)) {
            pr_err("vinh_dma_demo: verify failed at word %u\n", i);
            return -EIO;
        }
    }

    return 0;
}

static int __init vinh_dma_demo_init(void)
{
    struct platform_device_info pdevinfo = {
        .name = VINH_DMA_NAME,
        .id = -1,
        .dma_mask = DMA_BIT_MASK(32),
    };
    int ret;

    if (buffer_size == 0 || buffer_size > VINH_DMA_MAX_SIZE ||
        buffer_size % sizeof(u32) != 0) {
        pr_err("vinh_dma_demo: buffer_size must be 4..%u and 4-byte aligned\n",
               VINH_DMA_MAX_SIZE);
        return -EINVAL;
    }

    vinh_dma_pdev = platform_device_register_full(&pdevinfo);
    if (IS_ERR(vinh_dma_pdev)) {
        ret = PTR_ERR(vinh_dma_pdev);
        pr_err("vinh_dma_demo: platform_device_register_full failed: %d\n",
               ret);
        vinh_dma_pdev = NULL;
        return ret;
    }

    ret = dma_set_mask_and_coherent(&vinh_dma_pdev->dev, DMA_BIT_MASK(32));
    if (ret) {
        pr_err("vinh_dma_demo: dma_set_mask_and_coherent failed: %d\n",
               ret);
        goto fail_unregister_device;
    }

    dma_cpu_addr = dma_alloc_coherent(&vinh_dma_pdev->dev,
                                      buffer_size,
                                      &dma_bus_addr,
                                      GFP_KERNEL);
    if (!dma_cpu_addr) {
        ret = -ENOMEM;
        pr_err("vinh_dma_demo: dma_alloc_coherent failed\n");
        goto fail_unregister_device;
    }

    ret = vinh_dma_fill_and_verify();
    if (ret)
        goto fail_free_dma;

    pr_info("vinh_dma_demo: coherent DMA buffer allocated\n");
    pr_info("vinh_dma_demo: size=%u CPU virtual=%p DMA bus=%pad\n",
            buffer_size, dma_cpu_addr, &dma_bus_addr);
    pr_info("vinh_dma_demo: CPU pattern write/read verification passed\n");
    pr_info("vinh_dma_demo: note: this demo allocates DMA-safe memory but does not start a hardware DMA transfer\n");

    return 0;

fail_free_dma:
    dma_free_coherent(&vinh_dma_pdev->dev,
                      buffer_size,
                      dma_cpu_addr,
                      dma_bus_addr);
    dma_cpu_addr = NULL;
fail_unregister_device:
    platform_device_unregister(vinh_dma_pdev);
    vinh_dma_pdev = NULL;
    return ret;
}

static void __exit vinh_dma_demo_exit(void)
{
    if (dma_cpu_addr) {
        dma_free_coherent(&vinh_dma_pdev->dev,
                          buffer_size,
                          dma_cpu_addr,
                          dma_bus_addr);
        dma_cpu_addr = NULL;
    }

    if (vinh_dma_pdev) {
        platform_device_unregister(vinh_dma_pdev);
        vinh_dma_pdev = NULL;
    }

    pr_info("vinh_dma_demo: unloaded\n");
}

module_init(vinh_dma_demo_init);
module_exit(vinh_dma_demo_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vinh");
MODULE_DESCRIPTION("Educational DMA API coherent-buffer demonstrator");
