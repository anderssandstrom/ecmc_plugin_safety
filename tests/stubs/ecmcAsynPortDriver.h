#pragma once
using epicsInt32=int;
enum asynStatus {asynSuccess,asynError};
struct asynUser {int reason;};
enum {asynInt32Mask=1,asynFloat64Mask=2,asynFloat32ArrayMask=4,asynFloat64ArrayMask=8,asynEnumMask=16,asynDrvUserMask=32,asynOctetMask=64,asynInt8ArrayMask=128,asynInt16ArrayMask=256,asynInt32ArrayMask=512,asynUInt32DigitalMask=1024,ASYN_CANBLOCK=1,asynParamInt32=0};
struct asynPortDriver {
 template<class... T> asynPortDriver(T...){}
 virtual ~asynPortDriver()=default;
 virtual asynStatus readInt32(asynUser*,epicsInt32*){return asynError;}
 asynStatus createParam(int,const char*,int,int* id){*id=0;return asynSuccess;}
 void setIntegerParam(int,int){}
 void callParamCallbacks(){}
};
