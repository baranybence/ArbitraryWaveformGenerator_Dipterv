/*
 * AWG_Common.c
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */

#include "AWG_Common.h"

EventGroupHandle_t systemEvents;

SystemStatus_TypeDef systemStatus;

uint8_t debugvar[8];

const char *waveformTypeStrings[] = {
	"Sine",
	"Square",
	"RAMP",
	"Triangle",
	"Pulse",
	"Noise",
	"Arb",
	"Raw"
};
