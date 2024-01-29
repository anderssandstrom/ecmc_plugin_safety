/*************************************************************************\
* Copyright (c) 2023 Paul Scherrer Institute
* ecmc is distributed subject to a Software License Agreement found
* in file LICENSE that is included with this distribution. 
*
*  ecmcSafetyPlgWrap.cpp
*
*  Created on: jan 29, 2024
*      Author: anderssandstrom
*      Credits to  https://github.com/sgreg/dynamic-loading 
*
\*************************************************************************/

// Needed to get headers in ecmc right...
#define ECMC_IS_PLUGIN

#include <vector>
#include <stdexcept>
#include <string>
#include "ecmcSafetyPlgWrap.h"
#include "ecmcSafetyGroup.h"

#define ECMC_PLUGIN_MAX_PORTNAME_CHARS 64
#define ECMC_PLUGIN_PORTNAME_PREFIX "PLUGIN.SAFETY"

static std::vector<ecmcSafetyGroup*>  safetyGroups;
static int safetyGroupsCounter = 0;
static char portNameBuffer[ECMC_PLUGIN_MAX_PORTNAME_CHARS];

int createSafetyGroup(char* configStr) {

  // create new ecmcSafetyGroup object
  ecmcSafetyGroup* safetyGroup = NULL;

  // create asynport name for new object ()
  memset(portNameBuffer, 0, ECMC_PLUGIN_MAX_PORTNAME_CHARS);
  snprintf (portNameBuffer, ECMC_PLUGIN_MAX_PORTNAME_CHARS,
            ECMC_PLUGIN_PORTNAME_PREFIX "_%d", safetyGroupsCounter);
  try {
    safetyGroup = new ecmcSafetyGroup(safetyGroupsCounter, configStr, portNameBuffer);
  }
  catch(std::exception& e) {
    if(safetyGroup) {
      delete safetyGroup;
    }
    printf("Exception: %s. Plugin will unload.\n",e.what());
    return ECMC_PLUGIN_SAFETY_ERROR_CODE;
  }
  
  safetyGroups.push_back(safetyGroup);
  safetyGroupsCounter++;

  return 0;
}

void deleteAllSafetyGroups() {
  for(std::vector<ecmcSafetyGroup*>::iterator psafetyGroup = safetyGroups.begin(); psafetyGroup != safetyGroups.end(); ++psafetyGroup) {
    if(*psafetyGroup) {
      delete (*psafetyGroup);
    }
  }
}

int addMotionAxis(int safetyGroupIndex, int axisIndex) {
  try {
    safetyGroups.at(safetyGroupIndex)->addAxis(axisIndex);
  }
  catch(std::exception& e) {
    printf("Exception: %s. Safety object index out of range.\n",e.what());
    return ECMC_PLUGIN_SAFETY_ERROR_CODE;
  }
  return 0;
}

int  linkDataToSafetyGroups() {
  for(std::vector<ecmcSafetyGroup*>::iterator psafetyGroup = safetyGroups.begin(); psafetyGroup != safetyGroups.end(); ++psafetyGroup) {
    if(*psafetyGroup) {
      try {
        (*psafetyGroup)->connectToDataSource();
      }
      catch(std::exception& e) {
        printf("Exception: %s. Plugin will unload.\n",e.what());
        return ECMC_PLUGIN_SAFETY_ERROR_CODE;
      }
    }
  }
  return 0;
}

int executeSafetyGroups() {

  for(std::vector<ecmcSafetyGroup*>::iterator psafetyGroup = safetyGroups.begin(); psafetyGroup != safetyGroups.end(); ++psafetyGroup) {
    if(*psafetyGroup) {
      try {
        (*psafetyGroup)->execute();
      }
      catch(std::exception& e) {
        printf("Exception: %s. Plugin will unload.\n",e.what());
        return ECMC_PLUGIN_SAFETY_ERROR_CODE;
      }
    }
  }
  return 0;
}
