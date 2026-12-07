#ifndef __TAL_IMAGE_FRAME_TO_RGB_H__
#define __TAL_IMAGE_FRAME_TO_RGB_H__

#include "tuya_cloud_types.h"

#ifdef __cplusplus
extern "C" {
#endif

uint32_t tal_image_frame_to_rgb565_size(TUYA_FRAME_FMT_E fmt, uint16_t width, uint16_t height);

OPERATE_RET tal_image_frame_to_rgb565(TUYA_FRAME_FMT_E fmt, const uint8_t *in_buf, uint32_t in_len, uint16_t in_width,
                                      uint16_t in_height, uint8_t *out_buf, uint32_t out_len, uint16_t out_width,
                                      uint16_t out_height);

#ifdef __cplusplus
}
#endif

#endif
