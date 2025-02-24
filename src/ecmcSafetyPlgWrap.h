/*************************************************************************\
* Copyright (c) 2023 Paul Scherrer Institute
* ecmc is distributed subject to a Software License Agreement found
* in file LICENSE that is included with this distribution. 
*
*  ecmcSafetyPlgWrap.h
*
*  Created on: jan 29, 2024
*      Author: anderssandstrom
*
\*************************************************************************/
#ifndef ECMC_SAFETY_PLG_WRAP_H_
#define ECMC_SAFETY_PLG_WRAP_H_
#include "ecmcSafetyPlgDefs.h"

# ifdef __cplusplus
extern "C" {
# endif  // ifdef __cplusplus

// Set config string from plugin load
int setCfgString(const char* cfgString);

/** \brief Create new Safetry group
 *
 *  \param[in] name      Name of safety group.\n
 *  \param[in] ec_rampdown_cmd Name of ethercat entry for ramp down command\n
 *  \param[in] ec_standstill_status Name of ethercat entry all axis standstill status\n
 *  \param[in] time_delay_ms Timedelay between ec_ramp-down_cmd going high until STO is triggered by safety relay.\n
 *
 *  \return 0 if success or otherwise an error code.\n
 */
//int createSafetyGroup(name,ec_ramp-down_cmd,ec_standstill_status, time_delay_ms);

/** \brief Deletes all created objects\n
 *
 * Should be called when destructs.\n
 */
void deleteAllSafetyGroups();

/** \brief validate cfgs and link data to _all_ safety groups
 *
 *  This tells the safety lib to connect to ecmc to find it's data sources.\n
 *  This function should be called just before entering realtime since then all\n
 *  data sources in ecmc will be defined (plc sources are compiled just before runtime\n
 *  so are only fist accessible now).\n
 *  \return 0 if success or otherwise an error code.\n
 */
int  validate();

/** \brief Execute all safety groups
 *
 *  \return 0 if success or otherwise an error code.\n
 */
int executeSafetyGroups();

# ifdef __cplusplus
}
# endif  // ifdef __cplusplus

#endif  /* ECMC_SAFETY_PLG_WRAP_H_ */
