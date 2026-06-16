/*
 * controlTask.c
 *
 *  Created on: Apr 19, 2026
 *      Author: baran
 */


#include "controlTask.h"
#include "rtos.h"
#include "fpgaTask.h"
#include "string.h"
#include "queue.h"
#include "crc.h"
#include "rtos.h"
#include "sdCardTask.h"

uint8_t waveformInFpgaLutANeedsToBeUpdated;
uint8_t waveformInFpgaLutBNeedsToBeUpdated;

CommunicationBuffer_TypeDef hostReceiveMessage;

void calculateChangedValues(ChannelValues_TypeDef *actual, ChannelValues_TypeDef *new)
{
	memcpy(actual, new, sizeof(ChannelValues_TypeDef));
	actual->modified = 0;

	calculateAmplitudeOffsetLoadCorrected(actual);
	if(actual->waveformType == WF_SINE)
	{
		calculateSincCorrection(actual);
	}

	determineIfHighGainModeIsNeeded(actual);
	calculateGainControlVoltageOffsetVoltage(actual);
	calculateAuxDacVoltages(actual);
	actual->FTW = FPGA_calculateFrequencyTuningWord(actual->frequency_Hz);
	actual->phaseWord = FPGA_calculatePhaseWord_deg(actual->phase_deg);
	calculateAuxDacCodes(actual);
	determineRelayStates(actual);

	if(actual->waveformType == WF_SINE)
	{
		actual->arbWaveformNumber = 0;
	}

}

void setAuxDacValues(ChannelValues_TypeDef *chA, ChannelValues_TypeDef *chB)
{
	//MCP4728 1: ch1: chA gain, ch3: chB gain
	//MCP4728 0: ch0: chA iLim
	MCP4728_Write_SingleChannel(&hi2c_SDAC, 0x01, 0, chA->gainDacCode);	// dummy
	MCP4728_Write_SingleChannel(&hi2c_SDAC, 0x01, 1, chA->gainDacCode); // chA gain

	MCP4728_Write_SingleChannel(&hi2c_SDAC, 0x01, 2, chB->gainDacCode); // dummy
	MCP4728_Write_SingleChannel(&hi2c_SDAC, 0x01, 3, chB->gainDacCode); // chB gain

	//MCP4728_Write_SingleChannel(&hi2c_SDAC, 0x00, 0, chB->iLimDacCode);
	MCP4728_Write_SingleChannel(&hi2c_SDAC, 0x00, 1, chB->offsetDacCode);
	//MCP4728_Write_SingleChannel(&hi2c_SDAC, 0x00, 2, chA->iLimDacCode);
	MCP4728_Write_SingleChannel(&hi2c_SDAC, 0x00, 3, chA->offsetDacCode);

}

//returns 0 if a complete message was received
int8_t processHostMessage(volatile uint8_t *pBuffer, uint32_t length)
{
	static uint8_t lengthCounter;
	static uint16_t payloadCounter;
	static uint8_t crcCounter;
	uint32_t remainingLength = 0;

	uint32_t i = 0;
	if(hostReceiveState == URS_WAITING_FOR_START)
	{
		while(pBuffer[i] != '$' && i < length)
		{
			i++;
		}
		if(i != length && pBuffer[i] == '$')
		{
			hostReceiveMessage.messageFields.startCharacter = pBuffer[i];
			hostReceiveState = URS_WAITING_FOR_COMMAND_ID;
			i += 1;
		}
		else
		{
			return -1;
		}
	}


	if(hostReceiveState == URS_WAITING_FOR_COMMAND_ID)
	{
		remainingLength = length - i;
		if(remainingLength < 1)
		{
			return -2;
		}

		hostReceiveMessage.messageFields.commandID = pBuffer[i];
		hostReceiveState = URS_WAITING_FOR_LENGTH;
		i += 1;
		lengthCounter = 0;
		hostReceiveMessage.messageFields.length = 0;
	}

	if(hostReceiveState == URS_WAITING_FOR_LENGTH)
	{
		remainingLength = length - i;

		while(lengthCounter < 2 && remainingLength >= 1)
		{
			hostReceiveMessage.messageFields.length += (uint16_t)pBuffer[i] << (lengthCounter*8);
			i += 1;
			remainingLength = length - i;
			lengthCounter++;
		}

		if(lengthCounter == 2) //length receive finished
		{
			if(hostReceiveMessage.messageFields.length > UART_TX_MAX_MESSAGE_LENGTH) //TODO
			{
				hostReceiveState = URS_WAITING_FOR_START;
				return -5;
			}
			else
			{
				hostReceiveState = URS_WAITING_FOR_PAYLOAD;
				payloadCounter = 0;
			}
		}
		else
		{
			return -3;
		}
	}

	if(hostReceiveState == URS_WAITING_FOR_PAYLOAD)
	{
		remainingLength = length - i;

		if(remainingLength >= hostReceiveMessage.messageFields.length - payloadCounter) //remaining length covers remaining payload
		{
			memcpy(&hostReceiveMessage.messageFields.payload[payloadCounter], &pBuffer[i], hostReceiveMessage.messageFields.length - payloadCounter);
			i +=  hostReceiveMessage.messageFields.length - payloadCounter;
			payloadCounter += hostReceiveMessage.messageFields.length - payloadCounter;
			hostReceiveState = URS_WAITING_FOR_CRC;
			crcCounter = 0;
			hostReceiveMessage.messageFields.CRCval = 0;
		}
		else //remaining lenght is smaller than payload length, another cycle will be needed
		{
			memcpy(&hostReceiveMessage.messageFields.payload[payloadCounter], &pBuffer[i], remainingLength);
			i +=  remainingLength;
			payloadCounter += remainingLength;
			return -3;
		}
	}

	if(hostReceiveState == URS_WAITING_FOR_CRC)
	{
		remainingLength = length - i;

		while(crcCounter < 4 && remainingLength >= 1)
		{
			hostReceiveMessage.messageFields.CRCval += (uint32_t)pBuffer[i] << (crcCounter*8);
			i += 1;
			remainingLength = length - i;
			crcCounter++;
		}

		if(crcCounter == 4) //CRC receive finished
		{
			hostReceiveState = URS_WAITING_FOR_START;
			return 0;
		}
		else
		{
			return -3;
		}
	}

	return -4;

}

void parseHostMessage(void)
{
	uint32_t crcCalc = 0;

	xSemaphoreTake(crcMutex, portMAX_DELAY);

	crcCalc = HAL_CRC_Calculate(&hcrc, (uint32_t*)hostReceiveMessage.message, hostReceiveMessage.messageFields.length + 4);

	xSemaphoreGive(crcMutex);

	if(crcCalc != hostReceiveMessage.messageFields.CRCval)
	{
		LogSend(uartTxQueue, "Host message receive CRC mismatch");
		return;
	}


	if(hostReceiveMessage.messageFields.commandID == CMD_PC_HOST_HEARTBEAT)
	{
		uint32_t prevTime = systemStatus.messageScheduling.pcHostHeartBeatReceived;//systemStatus.pcHostLastHeartbeat;
		systemStatus.messageScheduling.pcHostHeartBeatReceived = xTaskGetTickCount();
		systemStatus.messageScheduling.pcHostHeartBeatPeriod = systemStatus.messageScheduling.pcHostHeartBeatReceived - prevTime;
	}

	if(hostReceiveMessage.messageFields.commandID == CMD_PC_GET_PARAM)
	{
		systemStatus.messageScheduling.pcGetParamReceived = xTaskGetTickCount();

		PcValues_TypeDef *pSourceChannel = (PcValues_TypeDef*)hostReceiveMessage.messageFields.payload;

		BaseType_t taskWoken;
		xQueueSendToBack(modifiedParametersQueue, pSourceChannel, pdMS_TO_TICKS(0));


	}
	else if(hostReceiveMessage.messageFields.commandID == CMD_PC_GET_PARAM_EXTENDED)
	{
		systemStatus.messageScheduling.pcGetParamExtendedReceived = xTaskGetTickCount();

		ChannelValues_TypeDef *pSource = hostReceiveMessage.messageFields.payload;

		ChannelValues_TypeDef *pDestination = NULL;

		if(pSource->channel == 0)
		{
			pDestination = &chA;
		}
		else if(pSource->channel == 1)
		{
			pDestination = &chB;
		}

		if(pDestination != NULL)
		{
			*pDestination = *pSource;
			pDestination->modified = 1;
			systemStatus.messageScheduling.sendSendParamToPc = 1; //send received values back to pc host immediately
		}

	}



}

void checkTimings()
{
	uint32_t currentTick = xTaskGetTickCount();
	if(currentTick - systemStatus.messageScheduling.pcHostHeartBeatReceived > 5000)
	{
		systemStatus.pcHostPresent = 0;
	}
	else
	{
		if(systemStatus.pcHostPresent == 0)
		{
			systemStatus.pcHostPresent = 1;
			//systemStatus.messageScheduling.sendSendParamToPc = 1;  //send param to pc when pc host is first detected
		}

	}

	if(currentTick - systemStatus.messageScheduling.sendParamToPcLastSent > 1000)
	{
		systemStatus.messageScheduling.sendSendParamToPc = 1;

	}

	if(currentTick - systemStatus.messageScheduling.mcuHeartBeatLastSent > 500)
	{
		systemStatus.messageScheduling.sendMcuHeartBeat = 1;
	}

	//automatically clear relay setting bits after given milliseconds
	if(systemStatus.messageScheduling.requestToClearRelayBitsInFpga == 1)
	{
		if(xTaskGetTickCount() - systemStatus.messageScheduling.relayBitsToFPGALastSent >= 500) //if the given time passed since the last request
		{

			FpgaBuffer_TypeDef msg;
			msg.messageFields.startCharacter = '$';
			msg.messageFields.commandID = CMD_RELAY_BITS;
			msg.messageFields.length = 3;
			msg.messageFields.payload[0] = 0xFF;
			msg.messageFields.payload[1] = 0xFF;
			msg.messageFields.payload[2] = 0xFF;
			xSemaphoreTake(crcMutex, portMAX_DELAY);
			msg.messageFields.CRCval = HAL_CRC_Calculate(&hcrc, (uint32_t*)msg.messageFields.payload, msg.messageFields.length);
			xSemaphoreGive(crcMutex);
			xQueueSendToBack(fpgaTxQueue, &msg, portMAX_DELAY);
			systemStatus.messageScheduling.relayBitsClearToFPGALastSent = xTaskGetTickCount();

			systemStatus.messageScheduling.requestToClearRelayBitsInFpga = 0;
			systemStatus.messageScheduling.requestToTriStateRelayPinsInFpga = 1;
		}
	}

	if(systemStatus.messageScheduling.requestToTriStateRelayPinsInFpga == 1)
	{
		if(	xTaskGetTickCount() - systemStatus.messageScheduling.relayBitsToFPGALastSent >= 500 &&
			xTaskGetTickCount() - systemStatus.messageScheduling.relayBitsClearToFPGALastSent >= 500)
		{
			FpgaBuffer_TypeDef msg;
			msg.messageFields.startCharacter = '$';
			msg.messageFields.commandID = CMD_RELAY_BITS;
			msg.messageFields.length = 3;
			msg.messageFields.payload[0] = 0xFF;
			msg.messageFields.payload[1] = 0xFF;
			msg.messageFields.payload[2] = 0;
			xSemaphoreTake(crcMutex, portMAX_DELAY);
			msg.messageFields.CRCval = HAL_CRC_Calculate(&hcrc, (uint32_t*)msg.messageFields.payload, msg.messageFields.length);
			xSemaphoreGive(crcMutex);
			xQueueSendToBack(fpgaTxQueue, &msg, portMAX_DELAY);
			systemStatus.messageScheduling.relayBitsClearToFPGALastSent = xTaskGetTickCount();

			systemStatus.messageScheduling.requestToTriStateRelayPinsInFpga = 0;
		}
	}



	/*{
		static uint8_t progressCounter = 0;
		static uint32_t requestReceivedTick = 0;

		if(progressCounter == 0)
		{
			requestReceivedTick = currentTick;
			progressCounter = 1;
		}
		else if(progressCounter == 1)
		{
			if(currentTick - requestReceivedTick > 1000) //300
			{
				if(currentTick - systemStatus.messageScheduling.relayBitsToFPGALastSent >= 1000) //if the given time passed since the last request
				{
					progressCounter = 0;
					systemStatus.messageScheduling.requestToClearRelayBitsInFpga--;

					FpgaBuffer_TypeDef msg;
					msg.messageFields.startCharacter = '$';
					msg.messageFields.commandID = CMD_RELAY_BITS;
					msg.messageFields.length = 2;
					msg.messageFields.payload[0] = 0;
					msg.messageFields.payload[1] = 0;
					msg.messageFields.payload[1] = 1;
					xSemaphoreTake(crcMutex, portMAX_DELAY);
					msg.messageFields.CRCval = HAL_CRC_Calculate(&hcrc, (uint32_t*)msg.messageFields.payload, msg.messageFields.length);
					xSemaphoreGive(crcMutex);
					xQueueSendToBack(fpgaTxQueue, &msg, portMAX_DELAY);
					systemStatus.messageScheduling.relayBitsClearToFPGALastSent = xTaskGetTickCount();
				}

			}
		}
	}*/
}

uint8_t tempBuffer[UART_RX_BUFFER_SIZE];
uint8_t bufferWrappedAround = 0;

void ControlTask(void const * argument)
{

	//
	uartRxNumberOfCharactersQueue = xQueueCreate(20, sizeof(uint32_t));
	if(uartRxNumberOfCharactersQueue == NULL)
	{
		LogSend(uartTxQueue, "Could not create uartPcRxNumberQueue");
	}

	modifiedParametersQueue = xQueueCreate(6, sizeof(PcValues_TypeDef));
	if(modifiedParametersQueue == NULL)
	{
		LogSend(uartTxQueue, "Could not create modifiedParametersQueue");
	}
	else
	{
		LogSend(uartTxQueue, "Control Task started");
	}

	 HAL_UART_Receive_DMA(&huart_PC, uartRxDmaBuffer, UART_RX_BUFFER_SIZE);
	 __HAL_UART_ENABLE_IT(&huart_PC, UART_IT_IDLE); //check in UART4_IRQHandler


	while(1)
	{

		//handle enabling 200 MHz LVDS oscillator
		HAL_GPIO_WritePin(LVDS_OSC_EN_GPIO_Port, LVDS_OSC_EN_Pin, fpgaValues.enableLvdsOsc);

		//read user button, feedback it to LED2, use it to reset FPGA code
		uint8_t buttonState = !HAL_GPIO_ReadPin(BTN1_GPIO_Port, BTN1_Pin);
		HAL_GPIO_WritePin(FPGA_CTRL0_UART9_TX_GPIO_Port, FPGA_CTRL0_UART9_TX_Pin, buttonState);
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, buttonState);


		//detect parameter changes from UART PC Host, put them to queue
		uint32_t dmaPos = 0;
		static uint32_t oldDmaPos = 0;

		int8_t retVal = 0;

		memset(tempBuffer, 0, sizeof(tempBuffer));

		//get whether new uart message was received
		if(xQueueReceive(uartRxNumberOfCharactersQueue, &dmaPos, pdMS_TO_TICKS(1)) == pdTRUE) //was 10ms before
		{
			//only runs if new uart msg was received:
	        if(dmaPos - oldDmaPos == 0)
	        {
	        	//no valid bytes received, interrupt triggered somehow, for example after init
	        }
	        else if (dmaPos > oldDmaPos) //reading buffer as linear region
	        {
	        	//memcpy(tempBuffer, &uartRxDmaBuffer[oldDmaPos], dmaPos - oldDmaPos);
	        	retVal = processHostMessage(&uartRxDmaBuffer[oldDmaPos], dmaPos - oldDmaPos);
	        	//retVal = processHostMessage(tempBuffer, dmaPos - oldDmaPos);

	        }
	        else //buffer wraps around region
	        {
	        	processHostMessage(&uartRxDmaBuffer[oldDmaPos], UART_RX_BUFFER_SIZE - oldDmaPos); //read from previous position to the end of the buffer
	        	retVal = processHostMessage(&uartRxDmaBuffer[0], dmaPos); //read from beginning of buffer, to current position
	        	bufferWrappedAround = !bufferWrappedAround;
	        }

	        oldDmaPos = dmaPos;

	        if(retVal == 0)
	        {
	        	parseHostMessage();
	        }

		}

		static PcValues_TypeDef pcValues;
		uint8_t newValuesReceivedFromAQueue = 0;
		//detect value changes from PC host (or input interface -> guiTask)
		if(xQueueReceive(modifiedParametersQueue, &pcValues, pdMS_TO_TICKS(0)) == pdTRUE)
		{
			newValuesReceivedFromAQueue = 1;
		}
		//detect value changes from input interface
		/*else if(xQueueReceive(inputModifiedParametersQueue, &pcValues, pdMS_TO_TICKS(0)) == pdTRUE)
		{
			newValuesReceivedFromAQueue = 1;
		}*/

		if(newValuesReceivedFromAQueue)
		{
			ChannelValues_TypeDef *pDestination = NULL;

			if(pcValues.channel == 0)
			{
				pDestination = &chA;
			}
			else if(pcValues.channel == 1)
			{
				pDestination = &chB;
			}

			if(pDestination != NULL)
			{
				pDestination->outputEnabled = 				pcValues.outputEnabled;
				pDestination->waveformType =				pcValues.waveformType;
				pDestination->loadResistance =				pcValues.loadResistance;
				pDestination->frequency_Hz =				pcValues.frequency_Hz;
				pDestination->phase_deg =					pcValues.phase_deg;
				pDestination->amplitude_mV =				pcValues.amplitude_mV;
				//pDestination->amplitudeLoadCorrected_mV =	pcValues.amplitudeLoadCorrected_mV;
				pDestination->offset_mV =					pcValues.offset_mV;
				//pDestination->offsetCorrected_mV =		pcValues.offsetLoadCorrected_mV;
				//pDestination->outputHighGainMode =		pcValues.outputHighGainMode;
				//pDestination->relayBits =					pcValues.relayBits;
				pDestination->modified = 1;
				systemStatus.messageScheduling.sendSendParamToPc = 1; //send received values back to pc host immediately
			}
		}







		//handle channel parameter changes
		static ChannelValues_TypeDef chA_Local, chB_Local;
		//xSemaphoreTake(sem_controlData, portMAX_DELAY);
		memcpy(&chA_Local, &chA, sizeof(ChannelValues_TypeDef));
		memcpy(&chB_Local, &chB, sizeof(ChannelValues_TypeDef));
		chA.modified = 0;
		chB.modified = 0;
		//xSemaphoreGive(sem_controlData);
		uint8_t thereIsChange = 0;

		if(chA_Local.modified == 1)
		{
			thereIsChange = 1;
			calculateChangedValues(&chA_Actual, &chA_Local);
			chA = chA_Actual;
		}
		if(chB_Local.modified == 1)
		{
			thereIsChange = 1;
			calculateChangedValues(&chB_Actual, &chB_Local);
			chB = chB_Actual;
		}

		//send values to FPGA, and GUI
		if(thereIsChange)
		{
			FpgaBuffer_TypeDef msg;
			msg.messageFields.startCharacter = '$';
			msg.messageFields.commandID = CMD_VALUES_TO_FPGA;
			msg.messageFields.length = sizeof(ValuesToFpga_TypeDef)*2+1+2+2;

			ValuesToFpga_TypeDef valuesToFpgaA, valuesToFpgaB;
			valuesToFpgaA.FTW = chA_Actual.FTW;
			valuesToFpgaA.phaseWord = chA_Actual.phaseWord;
			valuesToFpgaB.FTW = chB_Actual.FTW;
			valuesToFpgaB.phaseWord = chB_Actual.phaseWord;

			memcpy(&msg.messageFields.payload[0], &valuesToFpgaA, sizeof(valuesToFpgaA));
			memcpy(&msg.messageFields.payload[16], &valuesToFpgaB, sizeof(valuesToFpgaB));

			msg.messageFields.payload[32] = fpgaValues.syncChannels;

			fpgaValues.squareSlewStepPosedge = 16383.0/(200.0e6*((double)fpgaValues.squareRiseTime_ns/1e9));
			fpgaValues.squareSlewStepNegedge = 16383.0/(200.0e6*((double)fpgaValues.squareFallTime_ns/1e9));

			msg.messageFields.payload[33] = fpgaValues.squareSlewStepPosedge & 0x00FF;
			msg.messageFields.payload[34] = (fpgaValues.squareSlewStepPosedge & 0x3F00) >> 8;
			msg.messageFields.payload[35] = fpgaValues.squareSlewStepNegedge & 0x00FF;
			msg.messageFields.payload[36] = (fpgaValues.squareSlewStepNegedge & 0x3F00) >> 8;

			xSemaphoreTake(crcMutex, portMAX_DELAY);
			msg.messageFields.CRCval = HAL_CRC_Calculate(&hcrc, (uint32_t*)msg.messageFields.payload, msg.messageFields.length);
			xSemaphoreGive(crcMutex);

			xQueueSendToBack(fpgaTxQueue, &msg, portMAX_DELAY);
			systemStatus.messageScheduling.valuesToFpgaLastSent = xTaskGetTickCount();


			msg.messageFields.startCharacter = '$';
			msg.messageFields.commandID = CMD_RELAY_BITS;
			msg.messageFields.length = 3;
			msg.messageFields.payload[0] = chA.relayBits;
			msg.messageFields.payload[1] = chB.relayBits;
			msg.messageFields.payload[2] = 0xFF; //relay driver pins inout enable

			xSemaphoreTake(crcMutex, portMAX_DELAY);
			msg.messageFields.CRCval = HAL_CRC_Calculate(&hcrc, (uint32_t*)msg.messageFields.payload, msg.messageFields.length);
			xSemaphoreGive(crcMutex);

			xQueueSendToBack(fpgaTxQueue, &msg, portMAX_DELAY);
			systemStatus.messageScheduling.relayBitsToFPGALastSent = xTaskGetTickCount();
			systemStatus.messageScheduling.requestToClearRelayBitsInFpga = 1;


			setAuxDacValues(&chA_Actual, &chB_Actual);
			if(systemStatus.pcHostPresent)
			{
				systemStatus.messageScheduling.sendSendParamToPc = 1;
			}



			msg.messageFields.startCharacter = '$';
			msg.messageFields.commandID = CMD_WAVEFORM_TYPE;
			msg.messageFields.length = 2;
			msg.messageFields.payload[0] = chA.waveformType;
			msg.messageFields.payload[1] = chB.waveformType;

			xSemaphoreTake(crcMutex, portMAX_DELAY);
			msg.messageFields.CRCval = HAL_CRC_Calculate(&hcrc, (uint32_t*)msg.messageFields.payload, msg.messageFields.length);
			xSemaphoreGive(crcMutex);

			xQueueSendToBack(fpgaTxQueue, &msg, portMAX_DELAY);
			systemStatus.messageScheduling.waveformTypeToFpgaLastSent = xTaskGetTickCount();


			msg.messageFields.startCharacter = '$';
			msg.messageFields.commandID = CMD_OUTPUT_ENABLE_BITS;
			msg.messageFields.length = 2;
			msg.messageFields.payload[0] = chA.outputEnabled;
			msg.messageFields.payload[1] = chB.outputEnabled;

			xSemaphoreTake(crcMutex, portMAX_DELAY);
			msg.messageFields.CRCval = HAL_CRC_Calculate(&hcrc, (uint32_t*)msg.messageFields.payload, msg.messageFields.length);
			xSemaphoreGive(crcMutex);

			xQueueSendToBack(fpgaTxQueue, &msg, portMAX_DELAY);
			systemStatus.messageScheduling.outputEnableBitsToFpgaLastSent = xTaskGetTickCount();

			msg.messageFields.startCharacter = '$';
			msg.messageFields.commandID = CMD_RAW_VALUES;
			msg.messageFields.length = 4;
			msg.messageFields.payload[0] = chA.rawValue & 0x00FF;
			msg.messageFields.payload[1] = (chA.rawValue & 0x3F00) >> 8;
			msg.messageFields.payload[2] = chB.rawValue & 0x00FF;
			msg.messageFields.payload[3] = (chB.rawValue & 0x3F00) >> 8;

			xSemaphoreTake(crcMutex, portMAX_DELAY);
			msg.messageFields.CRCval = HAL_CRC_Calculate(&hcrc, (uint32_t*)msg.messageFields.payload, msg.messageFields.length);
			xSemaphoreGive(crcMutex);

			xQueueSendToBack(fpgaTxQueue, &msg, portMAX_DELAY);
			systemStatus.messageScheduling.rawValuesToFpgaLastSent = xTaskGetTickCount();

			//send values to GUI
			PcValues_TypeDef valuesToGui;
			memset(&valuesToGui, 0, sizeof(valuesToGui));
			PcValues_TypeDef *pDestination = &valuesToGui;

			ChannelValues_TypeDef *pSource = &chA;
			pDestination->channel =						0;//pSource->channel;

			pDestination->outputEnabled = 				pSource->outputEnabled;
			pDestination->waveformType =				pSource->waveformType;
			pDestination->loadResistance =				pSource->loadResistance;
			pDestination->frequency_Hz =				pSource->frequency_Hz;
			pDestination->phase_deg =					pSource->phase_deg;
			pDestination->amplitude_mV =				pSource->amplitude_mV;
			pDestination->offset_mV =					pSource->offset_mV;
			pDestination->arbWaveformNumber = 			pSource->arbWaveformNumber;

			xQueueSendToBack(valuesToGuiQueue, pDestination, pdMS_TO_TICKS(1));

			pSource = &chB;
			pDestination->channel =						1;//pSource->channel;

			pDestination->outputEnabled = 				pSource->outputEnabled;
			pDestination->waveformType =				pSource->waveformType;
			pDestination->loadResistance =				pSource->loadResistance;
			pDestination->frequency_Hz =				pSource->frequency_Hz;
			pDestination->phase_deg =					pSource->phase_deg;
			pDestination->amplitude_mV =				pSource->amplitude_mV;
			pDestination->offset_mV =					pSource->offset_mV;
			pDestination->arbWaveformNumber = 			pSource->arbWaveformNumber;

			xQueueSendToBack(valuesToGuiQueue, pDestination, pdMS_TO_TICKS(0));

			if(((chA.waveformType == WF_SINE) || (chA.waveformType == WF_ARBITRARY)) && (fpgaValues.arbWaveformNumberInMemoryA != chA.arbWaveformNumber))
			{
				waveformInFpgaLutANeedsToBeUpdated = 1;
			}

			if(((chB.waveformType == WF_SINE) || (chB.waveformType == WF_ARBITRARY)) && (fpgaValues.arbWaveformNumberInMemoryB != chB.arbWaveformNumber))
			{
				waveformInFpgaLutBNeedsToBeUpdated = 1;
			}
		}

		if(waveformInFpgaLutANeedsToBeUpdated && !waveformUploadInFpgaInProgress)
		{
			waveformUploadInFpgaInProgress = 1;
			waveformInFpgaLutANeedsToBeUpdated = 0;
			SD_fileToReadNumber = chA.arbWaveformNumber;
			sdTransferCalculateCrc = 1;
			arbChannelToUpdate = 0;
			xEventGroupSetBits(systemEvents, SYSEVENTS_READ_WAVEFORM_REQUEST); //signal SD thread to read file
			xEventGroupSetBits(systemEvents, SYSEVENTS_TRANSMIT_WAVEFORM); //signal fpga thread to transmit wf data on spi
		}
		else if(waveformInFpgaLutBNeedsToBeUpdated && !waveformUploadInFpgaInProgress)
		{
			waveformUploadInFpgaInProgress = 1;
			waveformInFpgaLutBNeedsToBeUpdated = 0;
			SD_fileToReadNumber = chB.arbWaveformNumber;
			sdTransferCalculateCrc = 1;
			arbChannelToUpdate = 1;
			xEventGroupSetBits(systemEvents, SYSEVENTS_READ_WAVEFORM_REQUEST); //signal SD thread to read file
			xEventGroupSetBits(systemEvents, SYSEVENTS_TRANSMIT_WAVEFORM); //signal fpga thread to transmit wf data on spi
		}

		//message sending to host
		if (systemStatus.messageScheduling.sendSendParamToPc)
		{
			systemStatus.messageScheduling.sendSendParamToPc = 0;
			CommunicationBuffer_TypeDef msg;
			msg.messageFields.startCharacter = '$';

			msg.messageFields.commandID = CMD_SEND_PARAM_TO_PC_EXTENDED;


			ChannelValues_TypeDef *pDestination = (ChannelValues_TypeDef*)msg.messageFields.payload;


			*pDestination = chA_Actual;
			msg.messageFields.length = sizeof(ChannelValues_TypeDef);
			xQueueSendToBack(uartTxQueue, &msg, portMAX_DELAY);


			*pDestination = chB_Actual;
			msg.messageFields.length = sizeof(ChannelValues_TypeDef);
			xQueueSendToBack(uartTxQueue, &msg, portMAX_DELAY);


			/*
			//old implementation: nonextended
			msg.messageFields.commandID = CMD_SEND_PARAM_TO_PC;
			//uint8_t *pPayload = msg.messageFields.payload;

			ChannelValues_TypeDef *pSourceChannel;
			pSourceChannel = &chA_Actual;

			PcValues_TypeDef *pDestination = (PcValues_TypeDef*)msg.messageFields.payload;

			pDestination->channel =					0;
			pDestination->outputEnabled = 			pSourceChannel->outputEnabled;
			pDestination->waveformType =			pSourceChannel->waveformType;
			pDestination->loadResistance =			pSourceChannel->loadResistance;
			pDestination->frequency_Hz =			pSourceChannel->frequency_Hz;
			pDestination->phase_deg =				pSourceChannel->phase_deg;
			pDestination->amplitude_mV =			pSourceChannel->amplitude_mV;
			pDestination->amplitudeCorrected_mV =	pSourceChannel->amplitudeLoadCorrected_mV;
			pDestination->offset_mV =				pSourceChannel->offset_mV;
			pDestination->offsetCorrected_mV =		pSourceChannel->offsetLoadCorrected_mV;
			pDestination->outputHighGainMode =		pSourceChannel->outputHighGainMode;
			pDestination->relayBits =				pSourceChannel->relayBits;
			pDestination->reserved =				0;
			pDestination->reserved2 =				0;

			//memcpy(msg.messageFields.payload, &pcValues, sizeof(pcValues));

			msg.messageFields.length = sizeof(PcValues_TypeDef);
			xQueueSendToBack(uartTxQueue, &msg, portMAX_DELAY);

			//send B channel
			pSourceChannel = &chB_Actual;

			pDestination->channel =					1;
			pDestination->outputEnabled = 			pSourceChannel->outputEnabled;
			pDestination->waveformType =			pSourceChannel->waveformType;
			pDestination->loadResistance =			pSourceChannel->loadResistance;
			pDestination->frequency_Hz =			pSourceChannel->frequency_Hz;
			pDestination->phase_deg =				pSourceChannel->phase_deg;
			pDestination->amplitude_mV =			pSourceChannel->amplitude_mV;
			pDestination->amplitudeCorrected_mV =	pSourceChannel->amplitudeLoadCorrected_mV;
			pDestination->offset_mV =				pSourceChannel->offset_mV;
			pDestination->offsetCorrected_mV =		pSourceChannel->offsetLoadCorrected_mV;
			pDestination->outputHighGainMode =		pSourceChannel->outputHighGainMode;
			pDestination->relayBits =				pSourceChannel->relayBits;
			pDestination->reserved =				0;
			pDestination->reserved2 =				0;

			msg.messageFields.length = sizeof(PcValues_TypeDef);
			xQueueSendToBack(uartTxQueue, &msg, portMAX_DELAY);*/
			systemStatus.messageScheduling.sendParamToPcLastSent = xTaskGetTickCount();

		}

		if(systemStatus.messageScheduling.sendMcuHeartBeat)
		{

			systemStatus.messageScheduling.sendMcuHeartBeat = 0;
			CommunicationBuffer_TypeDef msg;
			msg.messageFields.startCharacter = '$';
			msg.messageFields.commandID = CMD_MCU_HEARTBEAT;
			msg.messageFields.length = 0x02;
			msg.messageFields.payload[0] = 0x55;
			msg.messageFields.payload[1] = 0xFF;
			xQueueSendToBack(uartTxQueue, &msg, portMAX_DELAY);
			systemStatus.messageScheduling.mcuHeartBeatLastSent = xTaskGetTickCount();
		}







		checkTimings();

		osDelay(10);
	}
}



void ProgramMCP4728Address(void)
{
	//pull LDAC pin low manually
	osDelay(1);
	//read old address with General Call Read Address

}

volatile UartReceiveState_TypeDef hostReceiveState;
volatile uint8_t uartRxByte;
volatile uint16_t uartRxHalfWord;

volatile uint8_t uartRxDmaBuffer[UART_RX_BUFFER_SIZE];


volatile uint16_t old_pos = 0;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{

}
