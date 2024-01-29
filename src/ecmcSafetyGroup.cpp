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
ecmcSafetyGroup::ecmcSafetyGroup(int   objIndex,       // index of this object (if several is created)
                 char* configStr,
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
    
  status_              = 0;
  asynStatusId_        = -1;
  axesCounter_         = 0;
  ecmcSampleRateHz_    = getEcmcSampleRate();
  dataSourcesLinked_   = 0;
  // Config defaults
  cfgDbgMode_          = 0;

  parseConfigStr(configStr); // Assigns all configs
  initAsyn();
}

ecmcSafetyGroup::~ecmcSafetyGroup() {   
}

void ecmcSafetyGroup::parseConfigStr(char *configStr) {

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

      // ECMC_PLUGIN_RAMP_DOWN_ENTRY_OPTION_CMD (string)
      if (!strncmp(pThisOption, ECMC_PLUGIN_RAMP_DOWN_ENTRY_OPTION_CMD, strlen(ECMC_PLUGIN_RAMP_DOWN_ENTRY_OPTION_CMD))) {
        pThisOption += strlen(ECMC_PLUGIN_RAMP_DOWN_ENTRY_OPTION_CMD);
        printf("RAMP_DOWN_CMD=%s",pThisOption);
        //cfgDbgMode_ = atoi(pThisOption);
      } 

      // ECMC_PLUGIN_AXES_STANDSTILL_ENTRY_OPTION_CMD (string)
      if (!strncmp(pThisOption, ECMC_PLUGIN_AXES_STANDSTILL_ENTRY_OPTION_CMD, strlen(ECMC_PLUGIN_AXES_STANDSTILL_ENTRY_OPTION_CMD))) {
        pThisOption += strlen(ECMC_PLUGIN_AXES_STANDSTILL_ENTRY_OPTION_CMD);
        printf("STANDSTILL_STAT=%s",pThisOption);
        //cfgDbgMode_ = atoi(pThisOption);
      } 

      pThisOption = pNextOption;
    }
    free(pOptions);
  }
}

void ecmcSafetyGroup::connectToDataSource() {
  ///* Check if already linked (one call to enterRT per loaded FFT lib (FFT object))
  //    But link should only happen once!!*/
  //if( dataSourcesLinked_ ) {
  //  return;
  //}
  //
  //// Get dataItem
  //dataItem_        = (ecmcDataItem*) getEcmcDataItem(cfgDataSourceStr_);
  //if(!dataItem_) {
  //  throw std::runtime_error( "Data item NULL." );
  //}
  //
  //dataItemInfo_ = dataItem_->getDataItemInfo();
//
  //// Register data callback
  //callbackHandle_ = dataItem_->regDataUpdatedCallback(f_dataUpdatedCallback, this);
  //if (callbackHandle_ < 0) {
  //  throw std::runtime_error( "Failed to register data source callback.");
  //}
//
  //// Check data source
  //if( !dataTypeSupported(dataItem_->getEcmcDataType()) ) {
  //  throw std::invalid_argument( "Data type not supported." );
  //}
//
  //// Add oversampling
  //cfgDataSampleRateHz_ = cfgSampleRateHz_ * dataItem_->getEcmcDataSize()/dataItem_->getEcmcDataElementSize();
  //setDoubleParam(asynSRateId_, cfgDataSampleRateHz_);
  //callParamCallbacks();
//
 // dataSourcesLinked_ = 1;
 // updateStatus(IDLE);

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

  return;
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
