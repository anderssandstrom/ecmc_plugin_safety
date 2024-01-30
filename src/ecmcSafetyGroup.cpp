/*************************************************************************\
* Copyright (c) 2023 Paul Scherrer Institute
* ecmc is distributed subject to a Software License Agreement found
* in file LICENSE that is included with this distribution. 
*
*  ecmcSafetyGroup.cpp
*
*  Created on: July 10, 2023
*      Author: anderssandstrom
*      Credits to  https://github.com/sgreg/dynamic-loading 
*
\*************************************************************************/

// Needed to get headers in ecmc right...
#define ECMC_IS_PLUGIN

#define ECMC_PLUGIN_ASYN_SAFETY_STAT      "status"

#include <sstream>
#include "ecmcSafetyGroup.h"
#include "ecmcPluginClient.h"
#include "ecmcAsynPortDriver.h"
#include "ecmcAsynPortDriverUtils.h"
#include "ecmcMotion.h"

#ifdef BASE_VERSION
#define EPICS_3_13
extern DBBASE *pdbbase;
#endif

/** ecmc Safety interface class
 * This object can throw: 
 *    - bad_alloc
 *    - invalid_argument
 *    - runtime_error
*/
ecmcSafetyGroup::ecmcSafetyGroup(const char *name,
                                 const char *ec_rampdown_cmd,
                                 const char *ec_standstill_status,
                                 int time_delay_ms,
                                 const char *cfg_string,
                                 char* portName) 
                : asynPortDriver(portName,
                   1, /* maxAddr */
                   asynInt32Mask | asynFloat64Mask | asynFloat32ArrayMask |
                   asynFloat64ArrayMask | asynEnumMask | asynDrvUserMask |
                   asynOctetMask | asynInt8ArrayMask | asynInt16ArrayMask |
                   asynInt32ArrayMask | asynUInt32DigitalMask, /* Interface mask */
                   asynInt32Mask | asynFloat64Mask | asynFloat32ArrayMask |
                   asynFloat64ArrayMask | asynEnumMask | asynDrvUserMask |
                   asynOctetMask | asynInt8ArrayMask | asynInt16ArrayMask |
                   asynInt32ArrayMask | asynUInt32DigitalMask, /* Interrupt mask */
                   ASYN_CANBLOCK , /*NOT ASYN_MULTI_DEVICE*/
                   1, /* Autoconnect */
                   0, /* Default priority */
                   0) /* Default stack size */
                   {
  sName_                = strdup(name);
  sEcRampDownCmdName_   = strdup(ec_rampdown_cmd);
  sEcAxesStandStillStat_= strdup(ec_standstill_status);
  sConfig_              = strdup(cfg_string);
  delayMs_              = time_delay_ms;
  status_               = 0;
  asynStatusId_         = -1;
  axesCounter_          = 0;
  ecmcSampleRateHz_     = getEcmcSampleRate();
  dataSourcesLinked_    = 0;
  dataItemRampDownCmd_  = NULL;
  dataItemStandStillStat_ = NULL;
  masterId_             = 0;
  slaveIdRampDown_      = 0;
  bitRampDown_          = 0;
  slaveIdStandStill_    = 0;
  bitStandStill_        = 0;
  
  // Config defaults
  cfgDbgMode_           = 0;
  parseConfigStr(cfg_string);
  initAsyn();
  if(cfgDbgMode_) {
    printf("Safety group created:\n"
           "Name:                                      %s\n"
           "I/O for rampdown command from saftey PLC:  %s\n" 
           "I/O for axes standstill status:            %s\n"
           "STO delay [ms]:                            %d\n"
           "Configuration string:                      %s\n",           
           sName_,sEcRampDownCmdName_,sEcAxesStandStillStat_,
           delayMs_,sConfig_);
  }
}

ecmcSafetyGroup::~ecmcSafetyGroup() {
  free(sName_);
  free(sEcRampDownCmdName_);
  free(sEcAxesStandStillStat_);
  free(sConfig_);
}

void ecmcSafetyGroup::parseConfigStr(const char *configStr) {

  // check config parameters
  if (configStr && configStr[0]) {    
    char *pOptions = strdup(configStr);
    char *pThisOption = pOptions;
    char *pNextOption = pOptions;
    
    while (pNextOption && pNextOption[0]) {
      pNextOption = strchr(pNextOption, ';');
      if (pNextOption) {
        *pNextOption = '\0'; /* Terminate */
        pNextOption++;       /* Jump to (possible) next */
      }
      
      // ECMC_PLUGIN_DBG_PRINT_OPTION_CMD (1/0)
      if (!strncmp(pThisOption, ECMC_PLUGIN_DBG_PRINT_OPTION_CMD, strlen(ECMC_PLUGIN_DBG_PRINT_OPTION_CMD))) {
        pThisOption += strlen(ECMC_PLUGIN_DBG_PRINT_OPTION_CMD);
        cfgDbgMode_ = atoi(pThisOption);
      } 

      pThisOption = pNextOption;
    }
    free(pOptions);
  }
}

void ecmcSafetyGroup::validateCfgs() {
  
  // Validate data sources
  char* alias;
  int masterIdRampDown=-1;
  if(parseEcPath(dataItemRampDownCmd_,
                *masterIdRampDown,
                *slaveIdRampDown_,
                alias,
                *bitRampDown_)) {
    throw std::runtime_error( "Parse error: Data source for rampdown cmd.");
  }

  int masterIdStandStill=-1;
  if(parseEcPath(dataItemStandStillStat_,
                *masterIdStandStill,
                *slaveIdStandStill_,
                alias,
                *bitStandStill_)) {
    throw std::runtime_error( "Parse error: Data source for standstill status.");
  }

  if(masterIdStandStill != masterIdRampDown ) {
    throw std::runtime_error( "Parse error: Master id for datasources different.");
  }
  masterId_ = masterIdStandStill;

  if(bitRampDown_==<0) {
    throw std::runtime_error( "Parse error: Rampdown cmd, bit invalid.");
  }

  if(bitStandStill_==<0) {
    throw std::runtime_error( "Parse error: Standstill status, bit invalid.");
  }

}

void ecmcSafetyGroup::connectToDataSource() {
  if( dataSourcesLinked_ ) {
    return;
  }
  
  // Get dataItem for rampdown command
  dataItemRampDownCmd_ = (ecmcDataItem*) getEcmcDataItem(sEcRampDownCmdName_);
  if(!dataItemRampDownCmd_) {
    throw std::runtime_error( "Data item for ramp down command NULL.");
  }
  
  // Get dataItem for axes standstill status
  dataItemStandStillStat_ = (ecmcDataItem*) getEcmcDataItem(sEcAxesStandStillStat_);
  if(!dataItemStandStillStat_) {
    throw std::runtime_error( "Data item for axes standstill status NULL.");
  }
  
  if(cfgDbgMode_) {
    printf("Safety group \"%s\"\": Data sources linked.\n",sName_);
  }

  dataSourcesLinked_ = 1;
}

void ecmcSafetyGroup::initAsyn() {

  // Add motion "plugin.motion%d.status"
  std::string paramName = ECMC_PLUGIN_ASYN_PREFIX "_" + to_string(objectId_) +
             "." + ECMC_PLUGIN_ASYN_SAFETY_STAT;
  int *paramId = &asynStatusId_;
  if( createParam(0, paramName.c_str(), asynParamInt32, paramId ) != asynSuccess ) {
    throw std::runtime_error("Failed create asyn parameter mode");
  }
  setIntegerParam(*paramId, (epicsInt32)status_);

  // Update integers
  callParamCallbacks();
}

// Avoid issues with std:to_string()
std::string ecmcSafetyGroup::to_string(int value) {
  std::ostringstream os;
  os << value;
  return os.str();
}

// Executed by ecmc rt thread.
void ecmcSafetyGroup::execute() {
  // xxx
}

asynStatus ecmcSafetyGroup::readInt32(asynUser *pasynUser, epicsInt32 *value) {
  int function = pasynUser->reason;
  if( function == asynStatusId_ ){
    *value = (epicsInt32)status_;
    return asynSuccess;
  }

  return asynError;
}

void ecmcSafetyGroup::addAxis(int axisId) {
  ecmcAxisBase *axis= (ecmcAxisBase*) getAxisPointer(axisId);

  if(axis) {
    axes_.push_back(axis);
    axesCounter_++;
  } else {
    throw std::out_of_range("Invalid axis id"); 
  }

  printf("Added axis %d to safety group \"%s\"\n",axisId,sName_);
  return;
}

std::string ecmcSafetyGroup::getName() {
  return sName_;
}

uint8_t   ecmcSafetyGroup::getUint8(uint8_t* data) {
  return *data;
}

int8_t    ecmcSafetyGroup::getInt8(uint8_t* data) {
  int8_t* p=(int8_t*)data;
  return *p;
}

uint16_t  ecmcSafetyGroup::getUint16(uint8_t* data) {
  uint16_t* p=(uint16_t*)data;
  return *p;
}

int16_t   ecmcSafetyGroup::getInt16(uint8_t* data) {
  int16_t* p=(int16_t*)data;
  return *p;
}

uint32_t  ecmcSafetyGroup::getUint32(uint8_t* data) {
  uint32_t* p=(uint32_t*)data;
  return *p;
}

int32_t   ecmcSafetyGroup::getInt32(uint8_t* data) {
  int32_t* p=(int32_t*)data;
  return *p;
}

uint64_t  ecmcSafetyGroup::getUint64(uint8_t* data) {
  uint64_t* p=(uint64_t*)data;
  return *p;
}

int64_t   ecmcSafetyGroup::getInt64(uint8_t* data) {
  int64_t* p=(int64_t*)data;
  return *p;
}

float     ecmcSafetyGroup::getFloat32(uint8_t* data) {
  float* p=(float*)data;
  return *p;
}

double    ecmcSafetyGroup::getFloat64(uint8_t* data) {
  double* p=(double*)data;
  return *p;
}

size_t ecmcSafetyGroup::getEcDataTypeByteSize(ecmcEcDataType dt){
  switch(dt) {
  case ECMC_EC_NONE:
    return 0;
    break;

  case ECMC_EC_B1:
    return 1;
    break;

  case ECMC_EC_B2:
    return 1;
    break;

  case ECMC_EC_B3:
    return 1;
    break;

  case ECMC_EC_B4:
    return 1;
    break;

  case ECMC_EC_U8:
    return 1;
    break;

  case ECMC_EC_S8:
    return 1;
    break;

  case ECMC_EC_U16:
    return 2;
    break;

  case ECMC_EC_S16:
    return 2;
    break;

  case ECMC_EC_U32:
    return 4;
    break;

  case ECMC_EC_S32:
    return 4;
    break;

  case ECMC_EC_U64:
    return 8;
    break;

  case ECMC_EC_S64:
    return 8;
    break;

  case ECMC_EC_F32:
    return 4;
    break;

  case ECMC_EC_F64:
    return 8;
    break;

  default:
    return 0;
    break;
  }

  return 0;
}
