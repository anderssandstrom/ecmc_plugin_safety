#include "ecmcSS1SafetyGroup.h"
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <map>
#include <string>
#include <cstdio>
#include <unistd.h>

static ecmcAxisBase objects[3];
#ifndef NO_AXIS_TABLE
ecmcAxisBase* axes[ECMC_MAX_AXES]={&objects[0],&objects[1],&objects[2]};
#endif
static std::array<int,3> stops{}, disables{}, limits{}, active{}, interlocks{};
static std::array<double,3> maxVel{};
static int reads=0;
static bool watchHandover=false;
static uint8_t ramp=0xff, limit=0xff, feedback=0xaa;
static std::map<std::string,ecmcDataItem> io;
void* getEcmcDataItem(char* name){auto it=io.find(name);return it==io.end()?nullptr:&it->second;}
double getEcmcSampleRate(){return 1000;}
int getAxisValid(int i){return i>=0&&i<3;}
int getAxisEnabled(int i,int* v){++reads;*v=objects[i].state.statusWord_.enable&&objects[i].state.statusWord_.enabled;return 0;}
int getAxisTrajVelo(int i,double* v){++reads;*v=objects[i].state.currentVelocitySetpoint;return 0;}
int getAxisEncVelo(int i,double* v){++reads;*v=objects[i].state.currentVelocityActual;return 0;}
int setAxisEnable(int i,int v){if(!v)++disables[i];objects[i].state.statusWord_.enable=v;return 0;}
int setAxisExtMaxVelo(int i,double v,int a){++limits[i];maxVel[i]=v;active[i]=a;return 0;}
int setAxisEmergencyStopInterlock(int i,int v){++stops[i];if(watchHandover && i==0) assert(v!=0);interlocks[i]=v;return 0;}
static std::array<double,3> emergencyDec{{10,20,30}};
static bool failDecRead=false, failDecWrite=false;
int getAxisEmergDeceleration(int i,double* v){if(failDecRead)return 1;*v=emergencyDec[i];return 0;}
int setAxisEmergDeceleration(int i,double v){if(failDecWrite)return 1;emergencyDec[i]=v;return 0;}
static void enable(int i){objects[i].state.statusWord_.enable=true;objects[i].state.statusWord_.enabled=true;}
int main(){
 io["ec0.s1.ramp"].info.data=&ramp;
 io["ec0.s1.limit"].info.data=&limit;
 io["ec0.s2.feedback"].info.data=&feedback;
 char port[]="test";
 ecmcSS1SafetyGroup group("test","ec0.s1.ramp.0","ec0.s2.feedback.0","ec0.s1.limit.0",500,"",port);
 group.addAxis(0,.01,0,-1);
 group.addAxis(1,.01,0,1);
 group.addAxis(2,.01,0,2);
 group.validate();
 for(int i=0;i<3;++i)enable(i);
 group.execute();
 assert((feedback&1)==0);
 assert(limits[0]==0 && limits[1]==1 && limits[2]==1);
 assert(active[1]==0 && active[2]==0);
 limit&=~1u;
 for(double sign:{-1.,1.}) for(int source=0;source<2;++source) {
   for(int i=0;i<3;++i){enable(i);objects[i].state.currentVelocityActual=0;objects[i].state.currentVelocitySetpoint=0;}
   auto& s=objects[2].state;
   (source?s.currentVelocityActual:s.currentVelocitySetpoint)=sign*2;
   group.execute();
   assert(objects[0].state.statusWord_.enable);
   assert(objects[1].state.statusWord_.enable);
   assert(!objects[2].state.statusWord_.enable);
   assert(active[1]==1&&active[2]==1&&maxVel[1]==.95&&maxVel[2]==1.9);
   // PLC overwrites enable and limit between cycles.
   enable(2);active[2]=0;maxVel[2]=99;
   int d=disables[2],l=limits[2];group.execute();
   assert(disables[2]>d&&limits[2]==l+1&&active[2]==1&&maxVel[2]==1.9);
 }
 // Verify diagnostic transitions independently of the cyclic disable action.
 for(int i=0;i<3;++i){objects[i].state.currentVelocityActual=0;objects[i].state.currentVelocitySetpoint=0;}
 group.execute();
 fflush(stdout);
 FILE* log=tmpfile();
 assert(log);
 int saved=dup(STDOUT_FILENO);
 assert(saved>=0);
 int rc=dup2(fileno(log),STDOUT_FILENO);
 assert(rc>=0);
 for(int episode=0;episode<2;++episode){
   objects[2].state.statusWord_.enable=false;
   objects[2].state.currentVelocityActual=3;
   for(int cycle=0;cycle<10;++cycle){
     int d=disables[2];
     group.execute();
     assert(disables[2]>d && !objects[2].state.statusWord_.enable);
   }
   enable(2);
   group.execute();
   assert(!objects[2].state.statusWord_.enable);
   group.execute();
   objects[2].state.currentVelocityActual=0;
   group.execute();
 }
 fflush(stdout);
 rc=dup2(saved,STDOUT_FILENO);
 assert(rc>=0);
 close(saved);
 rewind(log);
 std::string output;
 char line[512];
 while(fgets(line,sizeof(line),log)) output+=line;
 fclose(log);
 auto count=[&](const std::string& needle){
   int n=0;
   for(size_t pos=0;(pos=output.find(needle,pos))!=std::string::npos;pos+=needle.size()) ++n;
   return n;
 };
 assert(count("Axis 2, velo too high")==4);
 assert(count("Axis 2, velocity violation cleared")==2);
 for(int i=0;i<3;++i){objects[i].state.currentVelocityActual=0;objects[i].state.currentVelocitySetpoint=0;enable(i);}
 ramp&=~1u;
 for(int cycle=0;cycle<5;++cycle){
   for(int i=0;i<3;++i){enable(i);interlocks[i]=0;}
   group.execute();
   for(int i=0;i<3;++i){assert(!objects[i].state.statusWord_.enable);assert(interlocks[i]==1);}
 }
 group.execute();
 assert(feedback==0xab); // neighbouring bits preserved
 ramp|=1;limit|=1;group.execute();
 for(int i=0;i<3;++i)assert(interlocks[i]==0);
 assert(active[1]==0&&active[2]==0);
 // Consecutive trips must restore the original per-axis configuration.
 for(double velocity:{.0001,.5}) {
   enable(0);
   objects[0].state.currentVelocitySetpoint=velocity;
   ramp&=~1u;
   group.execute();
   const double temporary=emergencyDec[0];
   assert(temporary>0 && temporary<10);
   group.execute();
   assert(emergencyDec[0]==temporary);
   // Exercise early release above the configured standstill threshold.
   // The tiny trip velocity itself is already classified as standstill.
   objects[0].state.currentVelocitySetpoint=.02;
   ramp|=1u;
   group.execute();
   assert(interlocks[0]==1 && emergencyDec[0]==temporary);
   // A second trip before standstill must not overwrite the saved value.
   ramp&=~1u;
   group.execute();
   assert(emergencyDec[0]==temporary);
   ramp|=1u;
   objects[0].state.currentVelocitySetpoint=0;
   group.execute();
   assert(!objects[0].state.statusWord_.enable);
   assert(emergencyDec[0]==10 && emergencyDec[1]==20 && emergencyDec[2]==30);
   assert(interlocks[0]==0);
 }
 // Failed reads or writes must not replace the configured value.
 for(int failure=0;failure<2;++failure) {
   enable(0);
   objects[0].state.currentVelocitySetpoint=.1;
   failDecRead=failure==0;
   failDecWrite=failure==1;
   ramp&=~1u;
   group.execute();
   assert(interlocks[0]==1 && emergencyDec[0]==10);
   failDecRead=failDecWrite=false;
   objects[0].state.currentVelocitySetpoint=0;
   group.execute();
   ramp|=1u;
   group.execute();
   assert(interlocks[0]==0 && emergencyDec[0]==10);
 }
 // Restoration failure must retain the interlock and retry.
 enable(0);
 objects[0].state.currentVelocitySetpoint=.1;
 ramp&=~1u;
 group.execute();
 const double temporary=emergencyDec[0];
 objects[0].state.currentVelocitySetpoint=0;
 ramp|=1u;
 failDecWrite=true;
 group.execute();
 assert(interlocks[0]==1 && emergencyDec[0]==temporary);
 failDecWrite=false;
 group.execute();
 assert(interlocks[0]==0 && emergencyDec[0]==10);
 // Two groups sharing axis zero, with independent ramp inputs.
 uint8_t ramp2=0xff, feedback2=0xaa;
 io["ec0.s1.ramp2"].info.data=&ramp2;
 io["ec0.s2.feedback2"].info.data=&feedback2;
 char port2[]="test2";
 ecmcSS1SafetyGroup group2("test2","ec0.s1.ramp2.0","ec0.s2.feedback2.0","empty",250,"",port2);
 group2.addAxis(0,.01,0,-1);
 group2.validate();
 for(bool reverse:{false,true}) {
   enable(0);
   objects[0].state.currentVelocitySetpoint=.1;
   ramp&=~1u;
   group.execute();
   const double first=emergencyDec[0];
   group2.execute();
   assert(interlocks[0]==1);
   ramp2&=~1u;
   group2.execute();
   const double second=emergencyDec[0];
   assert(second>first);
   objects[0].state.currentVelocitySetpoint=0;
   if(reverse) ramp2|=1u; else ramp|=1u;
   group.execute();group2.execute();
   assert(interlocks[0]==1 && emergencyDec[0]==second);
   ramp|=1u;ramp2|=1u;
   group.execute();group2.execute();
   assert(interlocks[0]==0 && emergencyDec[0]==10);
 }
 // Same-cycle handover at standstill, in both configured group orders.
 for(bool reverse:{false,true}) {
   ecmcSS1SafetyGroup* ordered[] = {reverse?&group2:&group, reverse?&group:&group2};
   auto cycle=[&]() {
     for(auto* g:ordered) g->sampleRampDown();
     for(auto* g:ordered) if(g->rampDownRequested()) g->executeSampled();
     for(auto* g:ordered) if(!g->rampDownRequested()) g->executeSampled();
   };
   for(bool fromSecond:{false,true}) {
     enable(0);
     objects[0].state.currentVelocitySetpoint=.1;
     (fromSecond?ramp2:ramp)&=~1u;
     cycle();
     const double temporary=emergencyDec[0];
     assert(interlocks[0]==1 && temporary<10);
     objects[0].state.currentVelocitySetpoint=0;
     (fromSecond?ramp2:ramp)|=1u;
     (fromSecond?ramp:ramp2)&=~1u;
     watchHandover=true;
     cycle();
     watchHandover=false;
     assert(interlocks[0]==1 && emergencyDec[0]==temporary);
     ramp|=1u;ramp2|=1u;
     cycle();
     assert(interlocks[0]==0 && emergencyDec[0]==10);
   }
 }
#ifdef EXPECT_DIRECT
 assert(reads==0);
#else
 assert(reads>0);
#endif
 std::cout<<"PASS: production group, mixed axes, thresholds, cyclic overrides, feedback, release; getter reads="<<reads<<"\n";
}
