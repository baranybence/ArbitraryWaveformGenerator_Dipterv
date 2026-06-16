
// Efinity Top-level template
// Version: 2025.2.288.2.10
// Date: 2026-06-07 19:00

// Copyright (C) 2013 - 2025 Efinix Inc. All rights reserved.

// This file may be used as a starting point for Efinity synthesis top-level target.
// The port list here matches what is expected by Efinity constraint files generated
// by the Efinity Interface Designer.

// To use this:
//     #1)  Save this file with a different name to a different directory, where source files are kept.
//              Example: you may wish to save as DDS_v0_LQFP144.v
//     #2)  Add the newly saved file into Efinity project as design file
//     #3)  Edit the top level entity in Efinity project to:  DDS_v0_LQFP144
//     #4)  Insert design content.


module DDS_v0_LQFP144
(
  (* syn_peri_port = 0 *) input CS,
  (* syn_peri_port = 0 *) input CTRL0,
  (* syn_peri_port = 0 *) input CTRL1,
  (* syn_peri_port = 0 *) input CTRL2,
  (* syn_peri_port = 0 *) input Fault_N_A,
  (* syn_peri_port = 0 *) input GP0,
  (* syn_peri_port = 0 *) input MOSI,
  (* syn_peri_port = 0 *) input [7:0] RELAY_A_IN,
  (* syn_peri_port = 0 *) input SCLK,
  (* syn_peri_port = 0 *) input SS_N,
  (* syn_peri_port = 0 *) input inPin,
  (* syn_peri_port = 0 *) input PLL_BR0_LOCKED,
  (* syn_peri_port = 0 *) input PLL_TR0_LOCKED,
  (* syn_peri_port = 0 *) input Fault_N_B,
  (* syn_peri_port = 0 *) input [7:0] RELAY_B_IN,
  (* syn_peri_port = 0 *) input CLK0,
  (* syn_peri_port = 0 *) input PLL_TR0_CLKOUT0,
  (* syn_peri_port = 0 *) input PLL_BR0_CLKOUT1,
  (* syn_peri_port = 0 *) input PLL_BR0_CLKOUT0,
  (* syn_peri_port = 0 *) output [13:0] DAC_A,
  (* syn_peri_port = 0 *) output [13:0] DAC_B,
  (* syn_peri_port = 0 *) output [6:0] LED,
  (* syn_peri_port = 0 *) output MISO,
  (* syn_peri_port = 0 *) output [7:0] RELAY_A_OUT,
  (* syn_peri_port = 0 *) output [7:0] RELAY_A_OE,
  (* syn_peri_port = 0 *) output RELAY_A_Enable_N,
  (* syn_peri_port = 0 *) output SYNC_OUT,
  (* syn_peri_port = 0 *) output [1:0] outPin,
  (* syn_peri_port = 0 *) output outputEnableA,
  (* syn_peri_port = 0 *) output PLL_BR0_RSTN,
  (* syn_peri_port = 0 *) output PLL_TR0_RSTN,
  (* syn_peri_port = 0 *) output [7:0] RELAY_B_OUT,
  (* syn_peri_port = 0 *) output [7:0] RELAY_B_OE,
  (* syn_peri_port = 0 *) output RELAY_B_Enable_N,
  (* syn_peri_port = 0 *) output outputEnableB
);


endmodule

