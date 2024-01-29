/*************************************************************************\
* Copyright (c) 2023 Paul Scherrer Institute
* ecmc is distributed subject to a Software License Agreement found
* in file LICENSE that is included with this distribution. 
*
*  ecmcSafetyPlgDefs.h
*
*  Created on: Jan 29 2024
*      Author: anderssandstrom
*      Credits to  https://github.com/sgreg/dynamic-loading
*
\*************************************************************************/

#ifndef ECMC_MOTION_PLG_DEFS_H_
#define ECMC_MOTION_PLG_DEFS_H_

#define ECMC_PLUGIN_ASYN_PREFIX         "plugin.safety"

// Options
#define ECMC_PLUGIN_DBG_PRINT_OPTION_CMD                         "DBG_PRINT="
#define ECMC_PLUGIN_RAMP_DOWN_INPUT_CMD_ENTRY_OPTION_CMD         "RAMP_DOWN_INPUT_CMD_ENTRY="
#define ECMC_PLUGIN_AXES_STANDSTILL_OUTPUT_STAT_ENTRY_OPTION_CMD "AXES_STANDSTILL_OUTPUT_STAT_ENTRY="

/** Just one error code in "c" part of plugin 
(error handled with exceptions i c++ part) */
#define ECMC_PLUGIN_SAFETY_ERROR_CODE 1

#endif  /* ECMC_MOTION_PLG_DEFS_H_ */
