/*
 * AWG_Common.h
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */

#ifndef INC_AWG_COMMON_H_
#define INC_AWG_COMMON_H_

#include "stdint.h"
#include "cmsis_os.h"


#define SOURCE_RESISTANCE (50.0)

typedef enum{
	TASK_STATE_NONE,
	TASK_STATE_INITIALIZED
}TaskState_TypeDef;

typedef struct{
	TaskState_TypeDef uartSendTask;
	TaskState_TypeDef fpgaTask;
	TaskState_TypeDef sdCardTask;
}TaskStates_TypeDef;

typedef struct{
	uint32_t uartSendTask;
	uint32_t fpgaTask;
	uint32_t sdCardTask;
}TaskLastCalledTimes_TypeDef;

typedef struct{
	uint32_t uartSendTask;
	uint32_t fpgaTask;
	uint32_t sdCardTask;
}TaskCycleTimes_TypeDef;


typedef struct{


}Faults_TypeDef;

typedef struct{
	uint32_t mcuHeartBeatPeriod;
	uint32_t mcuHeartBeatLastSent;
	uint8_t  sendMcuHeartBeat;
	uint32_t sendParamToPcPeriod;
	uint32_t sendParamToPcLastSent;
	uint8_t  sendSendParamToPc;
	uint32_t valuesToFpgaLastSent;
	uint32_t relayBitsToFPGALastSent;
	uint32_t relayBitsClearToFPGALastSent;
	uint32_t requestToClearRelayBitsInFpga;
	uint32_t requestToTriStateRelayPinsInFpga;
	uint32_t outputEnableBitsToFpgaLastSent;
	uint32_t waveformTypeToFpgaLastSent;
	uint32_t rawValuesToFpgaLastSent;
	uint32_t pcHostHeartBeatReceived;
	uint32_t pcHostHeartBeatPeriod;
	uint32_t pcGetParamReceived;
	uint32_t pcGetParamExtendedReceived;

}MessageScheduling_TypeDef;

typedef struct{
	UBaseType_t allTimeLowestFreeHeap;
	UBaseType_t initTaskStackremainingBytes;
	UBaseType_t sdCardTaskStackRemainingBytes;
	UBaseType_t UartSendTaskStackRemainingBytes;
	UBaseType_t FpgaTaskStackRemainingBytes;
	UBaseType_t ControlTaskStackRemainingBytes;
	UBaseType_t uiTaskRemainingBytes;
	UBaseType_t inputTaskRemainingBytes;
}MemoryStatus_TypeDef;

typedef struct __attribute__((packed)){
	uint8_t fpgaConfigurationEnabled;
	uint8_t uiTaskEnabled;
	uint8_t inputTaskEnabled;
} EnabledFeatures_TypeDef;

typedef struct{
	//state machine state

	Faults_TypeDef Faults;
	TaskStates_TypeDef TaskStates;
	TaskLastCalledTimes_TypeDef TaskLastCalledTimes;
	TaskCycleTimes_TypeDef TaskCycleTimes;
	//taskLastCalled
	uint8_t pcHostPresent;
	MessageScheduling_TypeDef messageScheduling;
	MemoryStatus_TypeDef memoryStatus;
	EnabledFeatures_TypeDef enabledFeatures;

}SystemStatus_TypeDef;



extern SystemStatus_TypeDef systemStatus;


typedef enum {
	WF_SINE = 0,
	WF_SQUARE = 1,
	WF_RAMP = 2,
	WF_TRIANGLE = 3,
	WF_PULSE = 4,
	WF_NOISE = 5,
	WF_ARBITRARY = 6,
	WF_RAW = 7
} WaveformTypes_TypeDef;

extern const char *waveformTypeStrings[];



#define FPGA_TX_MAX_MESSAGE_LENGTH 50


typedef struct __attribute__((packed)) {
	uint8_t startCharacter;
	uint8_t commandID;
	uint16_t length; //payload length
	uint8_t payload[FPGA_TX_MAX_MESSAGE_LENGTH];
	uint32_t CRCval;
} FpgaBufferMessageFields_TypeDef;

typedef union {
	uint8_t message[FPGA_TX_MAX_MESSAGE_LENGTH+8];
	FpgaBufferMessageFields_TypeDef messageFields;
} FpgaBuffer_TypeDef;


//Command IDs:
#define CMD_ASCII_DEBUG_MESSAGE 			(0x01)
#define CMD_PC_HOST_HEARTBEAT				(0x02)
#define CMD_MCU_HEARTBEAT					(0x03)
#define CMD_PC_GET_PARAM					(0x04)
#define CMD_SEND_PARAM_TO_PC				(0x05)
#define CMD_PC_SET_PARAM					(0x06)
#define CMD_PC_GET_PARAM_EXTENDED			(0x07)
#define CMD_SEND_PARAM_TO_PC_EXTENDED		(0x08)
#define CMD_SET_VALUE						(0x0A)
#define CMD_SET_VALUE_RESP					(CMD_SET_VALUE + 0x80)
#define CMD_GET_VALUE						(0x0B)
#define CMD_GET_VALUE_RESP					(CMD_GET_VALUE + 0x80)
#define CMD_WAVEFORM						(0x0C)
#define CMD_PC_HOST_PRESENT					(0x0D)
#define CMD_WAVEFORMGEN_PRESENT				(0x0E)
#define CMD_VALUES_TO_FPGA					(0x11)
#define CMD_RELAY_BITS						(0x12)
#define CMD_OUTPUT_ENABLE_BITS				(0x13)
#define CMD_WAVEFORM_TYPE					(0x14)
#define CMD_RAW_VALUES						(0x15)
#define CMD_WAVEFORM_DATA					(0x16)
#define CMD_SYNC_OUT_MODE					(0x17)



//normal non response CMD ID's should not be greater than 0x80, those are reserved for the responses

extern EventGroupHandle_t systemEvents;

//systemEvents eventbits:
#define SYSEVENTS_FPGA_CONFIG_REQUEST			(1 << 0)
#define SYSEVENTS_SD_MOUNTED					(1 << 1)
#define SYSEVENTS_FPGA_CONFIG_DONE				(1 << 2)
#define SYSEVENTS_READ_WAVEFORM_REQUEST			(1 << 3)
#define SYSEVENTS_TRANSMIT_WAVEFORM				(1 << 4)



//#define DIFF_TO_SINGLE_ENDED_GAIN				(2.0*604.0/402.0)
#define DIFF_TO_SINGLE_ENDED_GAIN				((2.0*604.0/301.0)*0.94) //453, 480 mV ampl
//#define DIFF_TO_SINGLE_ENDED_GAIN				(2.74)

//#define OUTPUT_GAIN_LOW							(604.0/240.0)
#define OUTPUT_GAIN_LOW							((825.0/(825.0+50.0))*(1500.0/825.0))
//#define OUTPUT_GAIN_HIGH						(604.0/133.53)
#define OUTPUT_GAIN_HIGH						((173.684/(173.684+50.0))*(1500.0/173.684))


#define UART_TX_QUEUE_LENGTH 20
#define FPGA_TX_QUEUE_LENGTH 20


extern uint8_t debugvar[8];

#endif /* INC_AWG_COMMON_H_ */
