/*
 * fpgaTask.c
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */




#include "fpgaTask.h"
#include "main.h"
#include "AWG_Common.h"
#include "AWG_Config.h"
#include "sdCardTask.h"
#include "uartSendTask.h"
#include "uartLogger.h"
#include "string.h"
#include "math.h"
#include "rtos.h"
#include "crc.h"

uint8_t arbChannelToUpdate;
uint8_t sdTransferCalculateCrc;
uint32_t crcVal;
uint8_t waveformUploadInFpgaInProgress;
uint8_t handleSsnInFpgaDmaCallback;
uint8_t dontHandleSsnInFpgaDmaCallback;


fpgaValues_TypeDef fpgaValues;

ChannelValues_TypeDef chA, chA_Actual, chB, chB_Actual;

FpgaBuffer_TypeDef fpgaTxMessage;

uint8_t sdSpiTransferInProgress;
uint8_t controlSpiTransferInProgress;
uint8_t fpgaSpiTransferInProgress;

uint8_t dummy[100];

const double phaseAccumulatorMax = 18446744073709551616.0; //2^64


uint64_t FPGA_calculateFrequencyTuningWord(double fout)
{
	static double fclk = 200e6;
	//double FTW = fout * phaseAccumulatorMax / fclk;
	double FTW = fout / fclk * phaseAccumulatorMax;
	uint64_t FTW_fix = (uint64_t) (FTW + 0.5);

	return FTW_fix;
}

uint64_t FPGA_calculatePhaseWord_deg(double phase_deg)
{
	if(fabs(phase_deg) >= 360.0) //constrain between +-360
	{
		phase_deg = fmod(phase_deg, 360.0);
	}
	if(phase_deg < 0) //constrain between 0 and 360
	{
		phase_deg = 360 + phase_deg;
	}
	double phaseWord = phase_deg / 360.0 * phaseAccumulatorMax;
	uint64_t phaseWord_fix = (uint64_t) (phaseWord + 0.5);

	return phaseWord_fix;
}

void calculateAmplitudeOffsetLoadCorrected(ChannelValues_TypeDef *values)
{
	//simple voltage divider formula reorganized
	if(values->loadResistance == INFINITY) //HighZ load
	{
		values->amplitudeLoadCorrected_mV = values->amplitude_mV;
		values->offsetLoadCorrected_mV = values->offset_mV;
	}
	else //TODO check for sensible resistance values
	{
		values->amplitudeLoadCorrected_mV = (double)values->amplitude_mV * (1.0 + SOURCE_RESISTANCE / values->loadResistance);
		values->offsetLoadCorrected_mV = (double)values->offset_mV * (1.0 + SOURCE_RESISTANCE / values->loadResistance);
	}

}

void calculateSincCorrection(ChannelValues_TypeDef *values)
{
	const double fs = 200e6;
	double x = M_PI * values->frequency_Hz / fs;

	double correctionMultiplier = 1;
    // don't divide with zero
    if (fabs(x) < 1e-3)
    {
    	correctionMultiplier = 1.0f;
    }
    else
    {
    	correctionMultiplier = 1.0 / (sin(x) / x);
    }

   values->amplitudeLoadCorrected_mV = (double)values->amplitudeLoadCorrected_mV * correctionMultiplier;
}

void determineIfHighGainModeIsNeeded(ChannelValues_TypeDef *values)
{
	if(values->enableManualOutputHighGainMode)
	{
		return;
	}
	if((	(double)(values->offsetLoadCorrected_mV + values->amplitudeLoadCorrected_mV)/1000.0 > (DIFF_TO_SINGLE_ENDED_GAIN * OUTPUT_GAIN_LOW - 0.25)) ||
			(double)(values->offsetLoadCorrected_mV - values->amplitudeLoadCorrected_mV)/1000.0 < (-1.0*DIFF_TO_SINGLE_ENDED_GAIN * OUTPUT_GAIN_LOW + 0.25))
	{
		values->outputHighGainMode = 1;
	}
	else
	{
		values->outputHighGainMode = 0;
	}
}

void calculateGainControlVoltageOffsetVoltage(ChannelValues_TypeDef *values)
{
	double neededGain = 0;

	if(values->outputHighGainMode == 1)
	{
		if(values->enableManualOffsetCtrlVoltage == 0)
			values->offsetControlVoltage_V = (double)(values->offsetLoadCorrected_mV) / 1000.0 / OUTPUT_GAIN_HIGH;
		values->amplitudeAtDiffOutput_V = (double)(values->amplitudeLoadCorrected_mV) / 1000.0 / OUTPUT_GAIN_HIGH;
		neededGain =  values->amplitudeAtDiffOutput_V; // /1.0

	}
	else
	{
		if(values->enableManualOffsetCtrlVoltage == 0)
			values->offsetControlVoltage_V = (double)(values->offsetLoadCorrected_mV) / 1000.0 / OUTPUT_GAIN_LOW;
		values->amplitudeAtDiffOutput_V = (double)(values->amplitudeLoadCorrected_mV) / 1000.0 / OUTPUT_GAIN_LOW;
		neededGain =  values->amplitudeAtDiffOutput_V; // /1.0
	}

	if(values->enableManualGainCtrlVoltage == 0)
		values->gainControlVoltage_V = neededGain / DIFF_TO_SINGLE_ENDED_GAIN * 2 -1;

}

void calculateAuxDacVoltages(ChannelValues_TypeDef *values)
{
	//GAIN DAC
	//Vdac and Vout(GainControlVoltage) are inversely proportional
	double vOut = values->gainControlVoltage_V;
	double vRef = 0.656;
	double R1 = 13.7e3, R2 = 10e3;

	double vGainDac = (vOut - vRef*(1.0 + R2/R1)) * -1.0 * (R1/R2);
	values->gainDacValue_mV = vGainDac * 1000.0;


	//Offset DAC
	vOut = values->offsetControlVoltage_V;
	vRef = 1.1;
	R1 = 3.57e3, R2 = 10e3;

	double vOffsetDac = (vOut - vRef*(1.0 + R2/R1)) * -1.0 * (R1/R2);
	values->offsetDacValue_mV = vOffsetDac * 1000.0;
}

void calculateAuxDacCodes(ChannelValues_TypeDef *values)
{
	//auxDAC is 12 bit
	double vRef = 3.0;

	if(values->enableManualGainDacCode == 0)
		values->gainDacCode = values->gainDacValue_mV/ 1000.0 / vRef * 4096.0 + 0.5;
	if(values->enableManualOffsetDacCode == 0)
		values->offsetDacCode = values->offsetDacValue_mV / 1000.0 / vRef * 4096.0 + 0.5;
}

void determineRelayStates(ChannelValues_TypeDef *actual)
{
	if(actual->enableManualFilterSelection == 0)
	{
		if(actual->waveformType == WF_SINE || actual->waveformType == WF_RAW)
		{
			actual->filterSelection = 0;
		}
		else
			actual->filterSelection = 1;
	}

	//filter selector relays
	//filterSelection->		0: elliptic, 1: Bessel, 2: cross: elliptic fed Bessel read, 3: cross: Bessel fed elliptic read
	if(actual->filterSelection == 0) //sine/raw
	{
		actual->relayBits |= RB_FILT_ELLIP_1;
		actual->relayBits |= RB_FILT_ELLIP_2;
		actual->relayBits &= ~RB_FILT_BESSEL_1;
		actual->relayBits &= ~RB_FILT_BESSEL_2;
	}
	else if(actual->filterSelection == 1) //other waveforms
	{
		actual->relayBits |= RB_FILT_BESSEL_1;
		actual->relayBits |= RB_FILT_BESSEL_2;
		actual->relayBits &= ~RB_FILT_ELLIP_1;
		actual->relayBits &= ~RB_FILT_ELLIP_2;
	}

	else if(actual->filterSelection == 2)
	{
		actual->relayBits |= RB_FILT_ELLIP_1;
		actual->relayBits |= RB_FILT_BESSEL_2;
		actual->relayBits &= ~RB_FILT_BESSEL_1;
		actual->relayBits &= ~RB_FILT_ELLIP_2;
	}
	else if(actual->filterSelection == 3)
	{
		actual->relayBits |= RB_FILT_BESSEL_1;
		actual->relayBits |= RB_FILT_ELLIP_2;
		actual->relayBits &= ~RB_FILT_ELLIP_1;
		actual->relayBits &= ~RB_FILT_BESSEL_2;
	}

	//output high gain mode relay
	if(actual->outputHighGainMode)
	{
		actual->relayBits |= RB_HIGH_GAIN_SET;
		actual->relayBits &= ~RB_LOW_GAIN_SET;
	}
	else
	{
		actual->relayBits |= RB_LOW_GAIN_SET;
		actual->relayBits &= ~RB_HIGH_GAIN_SET;
	}

	//escape relay
	actual->relayBits &= ~RB_ESCAPE_OFF;
	actual->relayBits &= ~RB_ESCAPE_ON;
}

void FPGA_Init()
{
	ChannelValues_TypeDef defaultValues;
	memset(&defaultValues, 0, sizeof(defaultValues));

	defaultValues.outputEnabled = 0;
	defaultValues.amplitude_mV = 1000;
	defaultValues.offset_mV = 0;
	defaultValues.frequency_Hz = 10e3;
	defaultValues.phase_deg = 0;
	defaultValues.waveformType = WF_SINE;
	defaultValues.loadResistance = INFINITY; //highZ load by default for safety
	//defaultValues.amplitudeCorrected_mV, defaultValues.offsetCorrected_mV:
	calculateAmplitudeOffsetLoadCorrected(&defaultValues);
	determineIfHighGainModeIsNeeded(&defaultValues); //.outputHighGainMode
	calculateGainControlVoltageOffsetVoltage(&defaultValues);
	calculateAuxDacVoltages(&defaultValues);
	defaultValues.FTW = FPGA_calculateFrequencyTuningWord(defaultValues.frequency_Hz);
	defaultValues.phaseWord = FPGA_calculatePhaseWord_deg(defaultValues.phase_deg);
	calculateAuxDacCodes(&defaultValues);
	defaultValues.relayBits = 0; //TODO
	defaultValues.rawValue = 0;
	defaultValues.modified = 1;
	defaultValues.arbWaveformNumber = 0;

	memcpy(&chA, &defaultValues, sizeof(ChannelValues_TypeDef));
	memcpy(&chB, &defaultValues, sizeof(ChannelValues_TypeDef));
	chA.channel = 0;
	chB.channel = 1;

	fpgaValues.syncChannels = 1;
	fpgaValues.arbWaveformNumberInMemoryA = 0; //sine
	fpgaValues.arbWaveformNumberInMemoryB = 0; //sine
	fpgaValues.squareRiseTime_ns = 1e-6;
	fpgaValues.squareFallTime_ns = 1e-6;
	fpgaValues.squareSlewStepPosedge = 16383/(200e6*fpgaValues.squareRiseTime_ns/1e-9);
	fpgaValues.squareSlewStepNegedge = 16383/(200e6*fpgaValues.squareFallTime_ns/1e-9);
}

void sendSdDataToFpga()
{
	sdBuffer.readBuffer = sdBuffer.bufferA;
	EventBits_t processedFlag = BUFF_A_PROCESSED;
	EventBits_t filledFlag = BUFF_A_FILLED;

	uint32_t bytesSent = 0;
	uint32_t bytesRemaining = 0; //number of bytes not yet sent
	uint32_t bytesToSendThisCycle = 0;

	//start spi sending
	dontHandleSsnInFpgaDmaCallback = 1;
	while(1)
	{
		fpgaValues.CDONE_N = HAL_GPIO_ReadPin(FPGA_CDONE_N_IN_GPIO_Port, FPGA_CDONE_N_IN_Pin);
		fpgaValues.NSTATUS_N = HAL_GPIO_ReadPin(FPGA_NSTATUS_N_GPIO_Port, FPGA_NSTATUS_N_Pin);

		xEventGroupWaitBits(sdBuffer.eventGroup, filledFlag, pdTRUE, pdFALSE, portMAX_DELAY);

		bytesRemaining = sdBuffer.totalBytesToProcess - bytesSent;
		bytesToSendThisCycle = bytesRemaining > sdBuffer.sizeInBytes ? sdBuffer.sizeInBytes : bytesRemaining;


		if(sdTransferCalculateCrc)
		{

			crcVal = HAL_CRC_Accumulate(&hcrc, (uint32_t*)sdBuffer.readBuffer, bytesToSendThisCycle);
		}
		fpgaSpiTransferInProgress = 1;
		HAL_SPI_Transmit_DMA(&hspi_FPGA, (uint8_t*)sdBuffer.readBuffer, bytesToSendThisCycle);

		xEventGroupWaitBits(fpgaSenderEvents, FPGA_TX_COMPLETE, pdTRUE, pdFALSE, portMAX_DELAY);
		xEventGroupSetBits(sdBuffer.eventGroup, processedFlag);


		bytesSent += bytesToSendThisCycle;
		if(sdBuffer.readBuffer == sdBuffer.bufferA)
		{
			sdBuffer.readBuffer = sdBuffer.bufferB;
			processedFlag = BUFF_B_PROCESSED;
			filledFlag = BUFF_B_FILLED;
		}
		else
		{
			sdBuffer.readBuffer = sdBuffer.bufferA;
			processedFlag = BUFF_A_PROCESSED;
			filledFlag = BUFF_A_FILLED;
		}
		//break from loop when all data has been read
		if (bytesSent == sdBuffer.totalBytesToProcess)
		{
			dontHandleSsnInFpgaDmaCallback = 0;
			break;

		}
	}

}

void configureFPGA()
{
	LogSend(uartTxQueue, "FPGA Init started");

	HAL_GPIO_WritePin(FPGA_CRESET_N_GPIO_Port , FPGA_CRESET_N_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(FPGA_SS_N_GPIO_Port, FPGA_SS_N_Pin, GPIO_PIN_SET);

	osDelay(50);
	HAL_GPIO_WritePin(FPGA_CS_GPIO_Port, FPGA_CS_Pin, GPIO_PIN_SET);

	//hold CRESET_N low, set SS_N to low, then set CRESET_N high
	HAL_GPIO_WritePin(FPGA_CRESET_N_GPIO_Port , FPGA_CRESET_N_Pin, GPIO_PIN_RESET);
	osDelay(1); //tCRESET_N = 320ns
	HAL_GPIO_WritePin(FPGA_SS_N_GPIO_Port, FPGA_SS_N_Pin, GPIO_PIN_RESET);
	osDelay(1); //tDIN = 1.2us
	HAL_GPIO_WritePin(FPGA_CRESET_N_GPIO_Port , FPGA_CRESET_N_Pin, GPIO_PIN_SET);


	xEventGroupSetBits(systemEvents, SYSEVENTS_FPGA_CONFIG_REQUEST);

	///
	sendSdDataToFpga();
	///


	//send 100 clk cycles after last data was sent, while keeping MOSI high level
	HAL_SPI_Transmit(&hspi_FPGA, dummy, sizeof(dummy), 10000);
	xEventGroupSetBits(fpgaSenderEvents, FPGA_TX_COMPLETE);

	osDelay(1);

	HAL_GPIO_WritePin(FPGA_SS_N_GPIO_Port, FPGA_SS_N_Pin, GPIO_PIN_SET);
	//HAL_GPIO_WritePin(FPGA_CDONE_OUT_GPIO_Port , FPGA_CDONE_OUT_Pin, GPIO_PIN_SET);

	osDelay(1);


	//read cdone
	//read NSTATUS

	fpgaValues.CDONE_N = HAL_GPIO_ReadPin(FPGA_CDONE_N_IN_GPIO_Port, FPGA_CDONE_N_IN_Pin);
	fpgaValues.NSTATUS_N = HAL_GPIO_ReadPin(FPGA_NSTATUS_N_GPIO_Port, FPGA_NSTATUS_N_Pin);


	xEventGroupSetBits(systemEvents, SYSEVENTS_FPGA_CONFIG_DONE);

	//CDONE_N = 1, NSTATUS_N = 1: Configuration failed. Error with bitstream type or CRC
	//CDONE_N = 1, NSTATUS_N = 0: The FPGA is in configuration mode.
	//CDONE_N = 0, NSTATUS_N = 1: The FPGA is not functioning as expected, bitstream transmission completed but wrong device id or remote update failure
	//CDONE_N = 0, NSTATUS_N = 0: The FPGA is in transition from configuration mode to user mode

	LogSend(uartTxQueue, "FPGA Init complete");
}


void FpgaTask(void const * argument)
{
	FPGA_Init();


	HAL_GPIO_WritePin(FPGA_SS_N_GPIO_Port, FPGA_SS_N_Pin, GPIO_PIN_SET);


	debugvar[0] = 1;

	while(1)
	{

		if(xQueueReceive(fpgaTxQueue, &fpgaTxMessage, pdMS_TO_TICKS(5)) == pdTRUE)
		{
			//osDelay(5000);
			xEventGroupWaitBits(fpgaSenderEvents, FPGA_TX_COMPLETE, pdTRUE, pdFALSE, portMAX_DELAY);

			HAL_GPIO_WritePin(FPGA_SS_N_GPIO_Port, FPGA_SS_N_Pin, GPIO_PIN_RESET);
			fpgaSpiTransferInProgress = 1;
			fpgaTxMessage.messageFields.payload[fpgaTxMessage.messageFields.length+0] = (fpgaTxMessage.messageFields.CRCval & 0x000000FF) >> 0;
			fpgaTxMessage.messageFields.payload[fpgaTxMessage.messageFields.length+1] = (fpgaTxMessage.messageFields.CRCval & 0x0000FF00) >> 8;
			fpgaTxMessage.messageFields.payload[fpgaTxMessage.messageFields.length+2] = (fpgaTxMessage.messageFields.CRCval & 0x00FF0000) >> 16;
			fpgaTxMessage.messageFields.payload[fpgaTxMessage.messageFields.length+3] = (fpgaTxMessage.messageFields.CRCval & 0xFF000000) >> 24;
			HAL_SPI_Transmit_DMA(&hspi_FPGA, fpgaTxMessage.message, fpgaTxMessage.messageFields.length+8);
		}

		if(xEventGroupWaitBits(systemEvents, SYSEVENTS_TRANSMIT_WAVEFORM, pdTRUE, pdFALSE, pdMS_TO_TICKS(0)))
		{
			xEventGroupWaitBits(fpgaSenderEvents, FPGA_TX_COMPLETE, pdTRUE, pdFALSE, portMAX_DELAY);

			HAL_GPIO_WritePin(FPGA_SS_N_GPIO_Port, FPGA_SS_N_Pin, GPIO_PIN_RESET);
			uint16_t length = 16384*2 + 2; //2^14 16 (14) bit datapoints + 1 dummy + 1 channelToUpdate
			dummy[0] = '$';
			dummy[1] = CMD_WAVEFORM_DATA;
			dummy[2] = length & 0xFF; //length lsb
			dummy[3] = (length & 0xFF00) >> 8; //length msb
			dummy[4] = 0x00; // dummy 0th payload
			dummy[5] = arbChannelToUpdate;

			xSemaphoreTake(crcMutex, portMAX_DELAY);
			__HAL_CRC_DR_RESET(&hcrc);
			crcVal = HAL_CRC_Accumulate(&hcrc, (uint32_t*)&dummy[4], 2);

			//send header
			HAL_SPI_Transmit(&hspi_FPGA, dummy, 6, 1000);

			sdTransferCalculateCrc = 1;
			sendSdDataToFpga();
			sdTransferCalculateCrc = 0;
			xSemaphoreGive(crcMutex);



			dummy[0] = (crcVal & 0x000000FF) >> 0;
			dummy[1] = (crcVal & 0x0000FF00) >> 8;
			dummy[2] = (crcVal & 0x00FF0000) >> 16;
			dummy[3] = (crcVal & 0xFF000000) >> 24;

			HAL_SPI_Transmit(&hspi_FPGA, dummy, 4, 10000);
			osDelay(5);
			HAL_GPIO_WritePin(FPGA_SS_N_GPIO_Port, FPGA_SS_N_Pin, GPIO_PIN_SET);
			waveformUploadInFpgaInProgress = 0;

		}

		/*if(debugvar[0] == 1)
		{
			//debugvar[0] = 0;
			xEventGroupWaitBits(fpgaSenderEvents, FPGA_TX_COMPLETE, pdTRUE, pdFALSE, portMAX_DELAY);
			osDelay(5);
			HAL_GPIO_WritePin(FPGA_SS_N_GPIO_Port, FPGA_SS_N_Pin, GPIO_PIN_RESET);
			osDelay(5);
			controlSpiTransferInProgress = 1;
			HAL_SPI_Transmit_DMA(&hspi_FPGA, &debugvar[1], 1);
			debugvar[1]++;

		}*/


		osDelay(10);

	}

}

extern volatile uint8_t Displ_SpiAvailable;

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
	if(hspi == &hspi_FPGA)
	{
		BaseType_t xHigherPriorityTaskWoken = pdFALSE;
		if(!dontHandleSsnInFpgaDmaCallback)
		{
			HAL_GPIO_WritePin(FPGA_SS_N_GPIO_Port, FPGA_SS_N_Pin, GPIO_PIN_SET);
		}

		if(fpgaSpiTransferInProgress)
	    {
			fpgaSpiTransferInProgress = 0;
			xEventGroupSetBitsFromISR(fpgaSenderEvents, FPGA_TX_COMPLETE, &xHigherPriorityTaskWoken);
	    }
	}

	if(hspi->Instance == DISPL_SPI) {
		Displ_SpiAvailable=1;

	#ifdef DISPLAY_USING_TOUCHGFX
		DisplayDriver_TransferCompleteCallback();
	#endif

	}

}



void FPGA_sendChannelData(void);
