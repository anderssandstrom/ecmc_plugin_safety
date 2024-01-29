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
 *  \param[in] time_delay_ms Timedelay between ec_rampdown_cmd going high untill STO is triggered by safety relay.\n
 *
 *  \return 0 if success or otherwise an error code.\n
 */
//int createSafetyGroup(name,ec_rampdown_cmd,ec_standstill_status, time_delay_ms);

/** \brief Add motion axis to safety group
 *
 *  \param[in] safetyGroupIndex Safty group index
 *  \param[in] axisIndex Axis index to add to safety group
 *
 *  \return 0 if success or otherwise an error code.\n
 */
int addAxisToSafetyGroup(int safetyGroupIndex, int axisIndex);

/** \brief Deletes all created objects\n
 *
 * Should be called when destructs.\n
 */
void deleteAllSafetyGroups();

/** \brief Link data to _all_ safety objects
 *
 *  This tells the safety lib to connect to ecmc to find it's data source.\n
 *  This function should be called just before entering realtime since then all\n
 *  data sources in ecmc will be definded (plc sources are compiled just before runtime\n
 *  so are only fist accesible now).\n
 *  \return 0 if success or otherwise an error code.\n
 */
int  linkDataToSafetyGroups();

/** \brief Execute all safety groups
 *
 *  \return 0 if success or otherwise an error code.\n
 */
int executeSafetyGroups();

# ifdef __cplusplus
}
# endif  // ifdef __cplusplus

#endif  /* ECMC_SAFETY_PLG_WRAP_H_ */
