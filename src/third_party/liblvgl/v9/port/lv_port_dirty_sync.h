#ifndef __LV_PORT_DIRTY_SYNC_H__
#define __LV_PORT_DIRTY_SYNC_H__

#include <stdbool.h>

#include "lvgl.h"
#include "tuya_cloud_types.h"
#include "tdl_display_manage.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_area_t dirty;
    bool      has_dirty;
} LV_PORT_DIRTY_SYNC_T;

void lv_port_dirty_sync_reset(LV_PORT_DIRTY_SYNC_T *sync);

void lv_port_dirty_sync_union(LV_PORT_DIRTY_SYNC_T *sync, const lv_area_t *area, uint16_t width, uint16_t height);

OPERATE_RET lv_port_dirty_sync_apply(LV_PORT_DIRTY_SYNC_T *sync, TDL_DISP_DEV_INFO_T *dev_info,
                                     TDL_DISP_FRAME_BUFF_T *dst_fb, TDL_DISP_FRAME_BUFF_T *src_fb, void *dma2d_hdl);

#ifdef __cplusplus
}
#endif

#endif /* __LV_PORT_DIRTY_SYNC_H__ */
