#include <string.h>
#include "tuya_cloud_types.h"
#include "tal_image_yuv422_to_rgb.h"
#include "tal_image_frame_to_rgb.h"

#if defined(ENABLE_NV12_TO_RGB565) && (ENABLE_NV12_TO_RGB565 == 1)
#include "tkl_image_codec.h"
#endif

#define TAL_IMAGE_RGB565_HEIGHT_ALIGN 15U

uint32_t tal_image_frame_to_rgb565_size(TUYA_FRAME_FMT_E fmt, uint16_t width, uint16_t height)
{
    if (0 == width || 0 == height) {
        return 0;
    }

    if (TUYA_FRAME_FMT_NV12 == fmt) {
        return (uint32_t)width * ((height + TAL_IMAGE_RGB565_HEIGHT_ALIGN) & ~TAL_IMAGE_RGB565_HEIGHT_ALIGN) * 2U;
    }

    return (uint32_t)width * height * 2U;
}

OPERATE_RET tal_image_frame_to_rgb565(TUYA_FRAME_FMT_E fmt, const uint8_t *in_buf, uint32_t in_len, uint16_t in_width,
                                      uint16_t in_height, uint8_t *out_buf, uint32_t out_len, uint16_t out_width,
                                      uint16_t out_height)
{
    TAL_IMAGE_YUV422_TO_RGB_T conv;

    if (NULL == in_buf || NULL == out_buf || 0 == in_width || 0 == in_height || 0 == out_width || 0 == out_height ||
        0 == out_len) {
        return OPRT_INVALID_PARM;
    }

    if (TUYA_FRAME_FMT_NV12 != fmt) {
        memset(&conv, 0, sizeof(conv));
        conv.in_buf     = (uint8_t *)in_buf;
        conv.in_width   = in_width;
        conv.in_height  = in_height;
        conv.out_buf    = out_buf;
        conv.out_width  = out_width;
        conv.out_height = out_height;

        return tal_image_convert_yuv422_to_rgb565(&conv);
    }

#if defined(ENABLE_NV12_TO_RGB565) && (ENABLE_NV12_TO_RGB565 == 1)
    {
        TUYA_IMAGE_CODEC_BUF_T in;
        TUYA_IMAGE_CODEC_BUF_T out;

        memset(&in, 0, sizeof(in));
        memset(&out, 0, sizeof(out));

        in.buffer = (UINT8_T *)in_buf;
        in.length = in_len;
        in.format = TUYA_FRAME_FMT_NV12;
        in.width  = in_width;
        in.height = in_height;

        out.buffer = out_buf;
        out.length = out_len;
        out.format = TUYA_FRAME_FMT_RGB565;
        out.width  = out_width;
        out.height = out_height;

        return tkl_image_codec_convert(&in, &out);
    }
#else
    return OPRT_NOT_SUPPORTED;
#endif
}
