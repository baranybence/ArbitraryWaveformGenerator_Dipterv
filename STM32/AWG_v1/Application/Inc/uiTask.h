/*
 * uiTask.h
 *
 *  Created on: May 23, 2026
 *      Author: baran
 */

#ifndef INC_UITASK_H_
#define INC_UITASK_H_

#include "lvgl.h"

extern lv_mem_monitor_t lvglMemoryMonitor;


#define RESOLUTION_HORIZONTAL 480
#define RESOLUTION_VERTICAL 320
#define BYTES_PER_PIXEL 2

typedef struct
{
    lv_obj_t *container;

    lv_obj_t *amplVal;
    lv_obj_t *offsetVal;
    lv_obj_t *freqVal;
    lv_obj_t *phaseVal;
    lv_obj_t *wfTypeVal;
    lv_obj_t *arbNumberVal;
    lv_obj_t *outEnableSw;

} channelGuiElements_t;

void UiTask(void const * argument);

uint8_t getUpdatedUiValues(void);
void updateUiValues(uint8_t channel);

#endif /* INC_UITASK_H_ */
