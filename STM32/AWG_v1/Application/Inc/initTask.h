/*
 * InitTask.h
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */

#ifndef INC_INITTASK_H_
#define INC_INITTASK_H_

#include "cmsis_os.h"

extern osThreadId uartTaskHandle;
extern osThreadId sdCardTaskHandle;
extern osThreadId fpgaTaskHandle;
extern osThreadId controlTaskHandle;
extern osThreadId uiTaskHandle;
extern osThreadId inputTaskHandle;





void InitTask(void const * argument);

#endif /* INC_INITTASK_H_ */
