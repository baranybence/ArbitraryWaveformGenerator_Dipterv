/*
 * uartSendTask.h
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */

#ifndef INC_UARTSENDTASK_H_
#define INC_UARTSENDTASK_H_

#include "cmsis_os.h"
#include "queue.h"
#include "uartLogger.h"

extern CommunicationBuffer_TypeDef uartTxMessage;





void UartSendTask(void const * argument);

#endif /* INC_UARTSENDTASK_H_ */
