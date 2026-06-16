/*
 * uiTask.c
 *
 *  Created on: May 23, 2026
 *      Author: baran
 */


#include "uiTask.h"
#include "FreeRTOS.h"
#include "cmsis_os.h"
#include "main.h"
#include "uartLogger.h"
#include "rtos.h"
#include "z_displ_ILI9XXX.h" 	//display driver
#include "ui.h"					//generated UI code
#include "fpgaTask.h"



PcValues_TypeDef guiParametersLocalA, guiParametersLocalB;
PcValues_TypeDef newGuiValue;

channelGuiElements_t chAGuiElements;
channelGuiElements_t chBGuiElements;

lv_mem_monitor_t lvglMemoryMonitor;

static void my_flush_cb(lv_display_t * display, const lv_area_t * area, uint8_t * px_map)
{
	//Displ_DrawImage(area->x1, area->y1, area->x2 - area->x1 + 1, area->y2 - area->y1 + 1, px_map);

    /* The most simple case (also the slowest) to send all rendered pixels to the
     * screen one-by-one.  `put_px` is just an example.  It needs to be implemented by you. */
    uint16_t * buf16 = (uint16_t *)px_map; /* Let's say it's a 16 bit (RGB565) display */
    int32_t x, y;
    for(y = area->y1; y <= area->y2; y++) {
        for(x = area->x1; x <= area->x2; x++) {
        	Displ_Pixel(x, y, *buf16);
            buf16++;
        }
    }


     //Inform LVGL that flushing is complete so buffer can be modified again.
    lv_display_flush_ready(display);
}

static uint32_t lvgl_tick_cb(void)
{
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

void UiTask(void const * argument)
{
	Displ_Init(Displ_Orientat_270);		// initialize the display and set the initial display orientation  - THIS FUNCTION MUST PRECEED ANY OTHER DISPLAY FUNCTION CALL.
	Displ_CLS(D_BLUE);					// after initialization (above) and before turning on backlight (below), you can draw the initial display appearance.
	Displ_BackLight('0');
	Displ_BackLight('1');  			// initialize backlight and turn it on at init level


	lv_init();

	//lv_tick_set_cb(HAL_GetTick); //for bare metal approach
	lv_tick_set_cb(lvgl_tick_cb);

	lv_display_t *display1 = lv_display_create(RESOLUTION_HORIZONTAL, RESOLUTION_VERTICAL);
	static uint8_t buf1[RESOLUTION_HORIZONTAL * RESOLUTION_VERTICAL / 10 * BYTES_PER_PIXEL];
	lv_display_set_buffers(display1, buf1, NULL, sizeof(buf1), LV_DISPLAY_RENDER_MODE_PARTIAL);
	lv_display_set_flush_cb(display1, my_flush_cb);

	ui_init();

	//
	//get generated lvgl object handles
	chAGuiElements.amplVal = 			ui_AmplVal1;
	chAGuiElements.arbNumberVal =		ui_ArbNumberVal1;
	chAGuiElements.container = 			ui_ChContainer1;
	chAGuiElements.freqVal = 			ui_FreqVal1;
	chAGuiElements.offsetVal = 			ui_OffsetVal1;
	chAGuiElements.outEnableSw =		ui_OutEnableVal1;
	chAGuiElements.phaseVal =			ui_PhaseVal1;
	chAGuiElements.wfTypeVal =			ui_WfTypeVal1;


	chBGuiElements.amplVal = 			ui_AmplVal2;
	chBGuiElements.arbNumberVal =		ui_ArbNumberVal2;
	chBGuiElements.container = 			ui_ChContainer2;
	chBGuiElements.freqVal = 			ui_FreqVal2;
	chBGuiElements.offsetVal = 			ui_OffsetVal2;
	chBGuiElements.outEnableSw =		ui_OutEnableVal2;
	chBGuiElements.phaseVal =			ui_PhaseVal2;
	chBGuiElements.wfTypeVal =			ui_WfTypeVal2;


	//
	LogSend(uartTxQueue, "UiTask Started");

    while(1){
    	static uint8_t newValueReceived;
    	newValueReceived = 0;
    	newValueReceived |= getUpdatedUiValues();

    	//do stuff based on inputButtonQueue
    	//newValueReceived |= ...

    	if(newValueReceived)
    	{
    		updateUiValues(0);
    		updateUiValues(1);
    	}


        uint32_t delay = lv_timer_handler();

        if(delay > 20)
            delay = 20;

        osDelay(delay);
    }
}




uint8_t getUpdatedUiValues(void)
{
	uint8_t newValueReceived = 0;
	while(xQueueReceive(valuesToGuiQueue, &newGuiValue, pdMS_TO_TICKS(0)) == pdTRUE)
	{
		PcValues_TypeDef *pDestination = NULL;
		if(newGuiValue.channel == 0)
		{
			pDestination = &guiParametersLocalA;

		}
		else if(newGuiValue.channel == 1)
		{
			pDestination = &guiParametersLocalB;
		}

		if(pDestination != NULL)
		{
			newValueReceived = 1;
			*pDestination = newGuiValue;
		}
	}

	return newValueReceived;
}

#define STR_BUFF_SIZE 24
void updateUiValues(uint8_t channel)
{
	PcValues_TypeDef *pSource = NULL;
	channelGuiElements_t *pDestination = NULL;
	if(channel == 0)
	{
		pSource = &guiParametersLocalA;
		pDestination = &chAGuiElements;

	}
	else if(channel == 1)
	{

		pSource = &guiParametersLocalB;
		pDestination = &chBGuiElements;

	}



	static char strBuff[STR_BUFF_SIZE];
	if(pSource != NULL && pDestination != NULL)
	{
		uint16_t volts = pSource->amplitude_mV/1000;
		snprintf(strBuff, STR_BUFF_SIZE, "%d.%d V", volts, pSource->amplitude_mV - (volts*1000));
		if(strcmp(strBuff, lv_textarea_get_text(pDestination->amplVal)) != 0)
		{
			lv_textarea_set_text(pDestination->amplVal, strBuff);
		}

		volts = pSource->offset_mV/1000;
		snprintf(strBuff, STR_BUFF_SIZE, "%d.%d V", volts, pSource->offset_mV - (volts*1000));
		if(strcmp(strBuff, lv_textarea_get_text(pDestination->offsetVal)) != 0)
		{
			lv_textarea_set_text(pDestination->offsetVal , strBuff);
		}


		snprintf(strBuff, STR_BUFF_SIZE, "%.3f Hz", pSource->frequency_Hz);
		if(strcmp(strBuff, lv_textarea_get_text(pDestination->freqVal)) != 0)
		{
			lv_textarea_set_text(pDestination->freqVal, strBuff);
		}


		snprintf(strBuff, STR_BUFF_SIZE, "%.3f °", pSource->phase_deg);
		if(strcmp(strBuff, lv_textarea_get_text(pDestination->phaseVal)) != 0)
		{
			lv_textarea_set_text(pDestination->phaseVal, strBuff);
		}


		snprintf(strBuff, STR_BUFF_SIZE, "%s", waveformTypeStrings[pSource->waveformType]);
		if(strcmp(strBuff, lv_textarea_get_text(pDestination->wfTypeVal)) != 0)
		{
			lv_textarea_set_text(pDestination->wfTypeVal, strBuff);
		}


		snprintf(strBuff, STR_BUFF_SIZE, "-");
		if(strcmp(strBuff, lv_textarea_get_text(pDestination->arbNumberVal)) != 0)
		{
			lv_textarea_set_text(pDestination->arbNumberVal, strBuff);
		}


	    if(pSource->outputEnabled)
	    {
	    	if(lv_obj_has_state(pDestination->outEnableSw, LV_STATE_CHECKED) == 0)
	    	{
	    		lv_obj_add_state(pDestination->outEnableSw, LV_STATE_CHECKED);
	    	}
	    }

	    else
	    {
	    	if(lv_obj_has_state(pDestination->outEnableSw, LV_STATE_CHECKED) == 1)
	    	{
		    	lv_obj_clear_state(pDestination->outEnableSw, LV_STATE_CHECKED);
	    	}
	    }

	}
}
