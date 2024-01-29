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

/** \brief Create new Safetry group
 *
 *  \param[in] configStr Configuration string from load plugin.\n
 *
 *  \return 0 if success or otherwise an error code.\n
 */
int createSafetyGroup(char *configStr);

/** \brief Add motion axis to safety group
 *
 *  \param[in] safetyGroupIndex Safty group index
 *  \param[in] axisIndex Axis index to add to safety group
 *
 *  \return 0 if success or otherwise an error code.\n
 */
int addMotionAxis(int safetyGroupIndex, int axisIndex);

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
int  linkDataToSafetyObjs();

/** \brief Execute all safety groups
 *
 *  \return 0 if success or otherwise an error code.\n
 */
int executeSafetyGroups();

# ifdef __cplusplus
}
# endif  // ifdef __cplusplus

#endif  /* ECMC_SAFETY_PLG_WRAP_H_ */
