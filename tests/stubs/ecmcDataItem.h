#pragma once
#include <cstdint>
#include <cstddef>
enum ecmcEcDataType { ECMC_EC_B1, ECMC_EC_B2, ECMC_EC_B3, ECMC_EC_B4, ECMC_EC_U8, ECMC_EC_F64 };
inline bool getEcDataTypeIsInt(ecmcEcDataType t){return t==ECMC_EC_U8;}
struct ecmcDataItemInfo { uint8_t* data=nullptr; size_t dataElementSize=1,dataSize=1,dataBitCount=8; int dataPointerValid=1; ecmcEcDataType dataType=ECMC_EC_U8; };
struct ecmcDataItem { ecmcDataItemInfo info; bool writable=true; ecmcDataItemInfo* getDataItemInfo(){return &info;} bool getAllowWriteToEcmc(){return writable;} };
