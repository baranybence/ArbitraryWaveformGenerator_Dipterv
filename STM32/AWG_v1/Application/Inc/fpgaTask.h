/*
 * fpgaTask.h
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */

#ifndef INC_FPGATASK_H_
#define INC_FPGATASK_H_

#include "AWG_Common.h"
#include "AWG_Config.h"
#include "uartLogger.h"


#define SPI_TX_QUEUE_LENGTH 20

typedef struct{
	uint8_t CDONE_N;
	uint8_t NSTATUS_N;
	uint8_t enableLvdsOsc;
	uint8_t syncChannels;
	uint16_t arbWaveformNumberInMemoryA;
	uint16_t arbWaveformNumberInMemoryB;
	uint64_t squareRiseTime_ns;
	uint64_t squareFallTime_ns;
	uint16_t squareSlewStepPosedge;
	uint16_t squareSlewStepNegedge;
}fpgaValues_TypeDef;

extern fpgaValues_TypeDef fpgaValues;

extern uint8_t arbChannelToUpdate;
extern uint8_t sdTransferCalculateCrc;
extern uint8_t waveformUploadInFpgaInProgress;
extern uint8_t dontHandleSsnInFpgaDmaCallback;

void sendSdDataToFpga();

void configureFPGA();

void FpgaTask(void const * argument);

uint64_t FPGA_calculateFrequencyTuningWord(double frequency);

uint64_t FPGA_calculatePhaseWord_deg(double phase_deg);


typedef struct __attribute__((packed)){
	//0th byte:
	uint8_t channel;
	uint8_t outputEnabled;
	uint8_t waveformType;
	uint8_t reserved;
	//4
	float loadResistance;
	//8
	double frequency_Hz;
	//16
	uint64_t FTW;
	//24
	double phase_deg;
	//32
	uint64_t phaseWord;
	//40
	double gainControlVoltage_V;	//required voltage at the gain input of the VCA
	//48
	int16_t amplitude_mV; 			//amplitude measured at the output
	//50
	int16_t amplitudeLoadCorrected_mV;	//amplitude measured at the output driver (e.g for 50 ohm load this is twice as the amplitude measured at the output)
	//52
	double amplitudeAtDiffOutput_V;
	//60
	double offsetControlVoltage_V;	//required voltage at the offset input of the output driver
	//68
	int16_t offset_mV;				//offset measured at the output
	//70
	int16_t offsetLoadCorrected_mV;		//offset measured at the output driver
	//72
	double gainDacValue_mV;			//required output voltage at AuxDac channel
	//80
	uint16_t gainDacCode;			//code for required AuxDac voltage
	//82
	uint8_t outputHighGainMode;
	//83
	uint8_t reserved2;
	//84
	double offsetDacValue_mV;		//required output voltage at AuxDac channel
	//92
	uint16_t offsetDacCode;			//code for required AuxDac voltage
	//94
	uint16_t rawValue;
	//96
	uint8_t relayBits;
	//97
	uint8_t enableManualOutputHighGainMode;
	//98
	uint8_t enableManualFilterSelection;
	//99
	uint8_t filterSelection;		//0: elliptic, 1: Bessel, 2: cross: elliptic fed bessel read, 3: cross: bessel fed elliptic read
	//100--
	uint8_t enableManualGainCtrlVoltage;
	//101
	uint8_t enableManualGainDacCode;
	//102
	uint8_t enableManualOffsetCtrlVoltage;
	//103
	uint8_t enableManualOffsetDacCode;
	//104--
	uint16_t arbWaveformNumber;
	//106--
	uint8_t modified;				//1: this struct had been modified since last sync
} ChannelValues_TypeDef;


typedef struct __attribute__((packed)){
	//0th byte
	uint8_t channel;
	uint8_t outputEnabled;
	uint8_t waveformType;
	uint8_t reserved;
	//4th byte
	float loadResistance;
	//8th byte
	double frequency_Hz;
	//uint64_t FTW;
	//16th byte
	double phase_deg;
	//uint64_t phaseWord;
	//double gainControlVoltage_V;	//required voltage at the gain input of the VCA
	//24th byte
	int16_t amplitude_mV; 			//amplitude measured at the output
	//26th byte
	int16_t amplitudeCorrected_mV;	//amplitude measured at the output driver (e.g for 50 ohm load this is twice as the amplitude measured at the output)
	//double offsetControlVoltage_V;	//required voltage at the offset input of the output driver
	//28th byte
	int16_t offset_mV;				//offset measured at the output
	//30th byte
	int16_t offsetCorrected_mV;		//offset measured at the output driver
	//32nd byte
	uint8_t outputHighGainMode;
	//double gainDacValue_mV;			//required output voltage at AuxDac channel
	//uint16_t gainDacCode;			//code for required AuxDac voltage
	//double offsetDacValue_mV;		//required output voltage at AuxDac channel
	//uint16_t offsetDacCode;			//code for required AuxDac voltage
	uint8_t relayBits;
	uint16_t arbWaveformNumber;
	//uint8_t modified;				//1: this struct had been modified since last sync
} PcValues_TypeDef;

typedef struct {
	uint64_t FTW;
	uint64_t phaseWord;
} ValuesToFpga_TypeDef;

extern ChannelValues_TypeDef chA, chA_Actual, chB, chB_Actual;
extern FpgaBuffer_TypeDef fpgaTxMessage;


uint64_t FPGA_calculateFrequencyTuningWord(double fout);
uint64_t FPGA_calculatePhaseWord_deg(double phase_deg);
void calculateAmplitudeOffsetLoadCorrected(ChannelValues_TypeDef *values);
void calculateSincCorrection(ChannelValues_TypeDef *values);
void determineIfHighGainModeIsNeeded(ChannelValues_TypeDef *values);
void calculateGainControlVoltageOffsetVoltage(ChannelValues_TypeDef *values);
void calculateAuxDacVoltages(ChannelValues_TypeDef *values);
void calculateAuxDacCodes(ChannelValues_TypeDef *values);
void determineRelayStates(ChannelValues_TypeDef *actual);

//relay bits
#define RB_LOW_GAIN_SET			(1 << 0);
#define RB_HIGH_GAIN_SET		(1 << 1);
#define RB_FILT_BESSEL_1		(1 << 2);
#define RB_FILT_ELLIP_1			(1 << 3);
#define RB_FILT_ELLIP_2			(1 << 4);
#define RB_FILT_BESSEL_2		(1 << 5);
#define RB_ESCAPE_OFF			(1 << 6);
#define RB_ESCAPE_ON			(1 << 7);

#endif /* INC_FPGATASK_H_ */
