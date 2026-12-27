/*************************************************************************\
* Copyright (c) 2023 Paul Scherrer Institute
* ecmc is distributed subject to a Software License Agreement found
* in file LICENSE that is included with this distribution. 
*
*  ecmcSafetyPlg.h
*
*  Created on: jan 29, 2024
*      Author: anderssandstrom
*
\*************************************************************************/
#ifndef ECMC_SAFETY_GROUP_PLG_H_
#define ECMC_SAFETY_GROUP_PLG_H_

#include <stdexcept>
#include "ecmcDataItem.h"
#include "ecmcAsynPortDriver.h"
#include "ecmcSafetyPlgDefs.h"
#include <string>
#include "ecmcAxisBase.h"
#include "ecmcDefinitions.h"
#include <vector>

typedef struct {
  bool               error              : 1;
  bool               rampDownCmdActive  : 1;
  bool               axesAtStandstill   : 1;
  bool               limitVeloCmdActive : 1;
  int                dummy              : 28;
} ecmcSafetyStatusWd;

class safetyAxis {
  public:
  safetyAxis(int axisId,
             double velostandstillLimit,             
             int standStillTimeMs,
             double veloMaxLimit) {
    veloStandstillLimit_ = velostandstillLimit;
    axisId_              = axisId;    
    standStillTimeMs_    = standStillTimeMs;
    veloMaxLimit_        = veloMaxLimit;
    veloMaxLimitEnabled_ = veloMaxLimit > 0;
    printEnableStat_     = 1;
  }

  safetyAxis(int axisId,
             double velostandstillLimit,             
             int standStillTimeMs) {
    veloStandstillLimit_ = velostandstillLimit;
    axisId_              = axisId;    
    standStillTimeMs_    = standStillTimeMs;
    veloMaxLimit_        = -1;
    veloMaxLimitEnabled_ = 0;
    printEnableStat_     = 1;
  }

  const ecmcAxisDataStatus* status_ = nullptr;
  int readEnabled(int* enabled) const;
  int readTraj(double* value) const;
  int readEnc(double* value) const;

  double  veloStandstillLimit_;
  double  veloMaxLimit_;  // disable with -1
  int     axisId_;
  int     standStillTimeMs_;
  int     printEnableStat_;
  bool    maxVeloViolationLogged_ = false;
  bool    stopRequested_ = false;
  int     veloMaxLimitEnabled_;
};



class ecmcSS1SafetyGroup : public asynPortDriver {
 public:

  /** ecmc Safty Plg class
   * This object can throw: 
   *    - bad_alloc
   *    - out_of_range
  */
  ecmcSS1SafetyGroup(const char *name,
                     const char *ec_rampdown_cmd,
                     const char *ec_standstill_status,
                     const char *ec_limit_velo,
                     int time_delay_ms,
                     const char *cfg_string,
                     char* portName);
                      
  ~ecmcSS1SafetyGroup();  

  // Call just before realtime because then all data sources should be available
  void                  validate();
  void                  addAxis(int axisId,
                                double veloLimit,
                                int standStillTimeMs,
                                double veloMaxLimit);
  void                  execute();
  void                  sampleRampDown();
  bool                  rampDownRequested() const { return rampDownCmd_ != 0; }
  void                  executeSampled();
  virtual asynStatus    readInt32(asynUser *pasynUser, epicsInt32 *value);
  std::string           getName();

 private:
  void                  validateCfgs();
  void                  validateAxes();
  void                  connectToDataSources();
  void                  setAxesSafetyInterlocks(int stop);
  void                  setAxesDisable();
  void                  setAxesStandstillStatus(int standstill);
  bool                  checkAxesStandstill();
  bool                  checkAxesDisabled();
  bool                  checkAxisStandstill(safetyAxis* axis);
  bool                  checkAxisStandstillAndDisableIfNeeded(safetyAxis* axis);
  bool                  checkAxesStandstillAndDisableIfNeeded();
  void                  checkAxesMaxVeloAndDisableIfNeeded();
  void                  setAxesMaxVelo();
  bool                  checkAxisMaxVelo(safetyAxis* axis);
  void                  resetPrintoutStatus();
  void                  parseConfigStr(const char *configStr);
  void                  initAsyn();
  void                  refreshAsyn();
  void                  exeRampDown();
  void                  exeLimitVelo();
  double                ecmcSampleRateHz_;
  int                   dataSourcesLinked_;  // To avoid link several times
  int                   objectId_;           // Unique object id
  int                   cycleCounter_;
  int                   rampDownCmd_;
  int                   rampDownCmdOld_;
  int                   limitVeloCmdOld_;
  int                   limitVeloCmd_;

  // Config options
  int                   cfgDbgMode_;         // Config: allow dbg printouts

  // Asyn
  int                   asynStatusId_;
  ecmcSafetyStatusWd    status_;
  int*                  ptrStatus_;

  int                   axesCounter_;
  std::vector<safetyAxis*>  axes_;
  // Built during validation, never allocated or changed in the RT loop.
  std::vector<safetyAxis*>  velocityAxes_;
  
  char*                 sName_;
  char*                 sEcRampDownCmdNameOrg_;
  char*                 sEcAxesStandStillStatOrg_;
  char*                 sEcLimitVeloOrg_;
  char*                 sConfig_;
  
  int                   delayMs_;
  int                   masterId_;
  int                   slaveIdRampDown_;
  int                   bitRampDown_;
  int                   slaveIdStandStill_;
  int                   bitStandStill_;
  int                   slaveIdLimitVelo_;
  int                   bitLimitVelo_;

  int                   limitMaxVeloEnable_;
  int                   axesDisabled_;
  int                   axesAreStandstill_;
  int                   axesAreStandstillOld_;
  int                   printEnableStatus_;

  char                  aliasRampDown_[EC_MAX_OBJECT_PATH_CHAR_LENGTH];
  char                  aliasStandStill_[EC_MAX_OBJECT_PATH_CHAR_LENGTH];
  char                  aliasLimitVelo_[EC_MAX_OBJECT_PATH_CHAR_LENGTH];

  ecmcDataItemInfo          *ecEntryRampDown_;
  ecmcDataItemInfo          *ecEntryStandstill_;
  ecmcDataItemInfo          *ecEntryLimitVelo_;
  bool                  oldStop_;
  static std::string    to_string(int value);

};

#endif  /* ECMC_SAFETY_GROUP_PLG_H_ */
