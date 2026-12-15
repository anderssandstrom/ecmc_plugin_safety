#pragma once
struct ecmcAxisDataStatus {
 double currentVelocitySetpoint=0, currentVelocityActual=0;
 struct { bool enabled=false, enable=false; } statusWord_;
};
struct ecmcAxisBase { ecmcAxisDataStatus state; ecmcAxisDataStatus* getAxisStatusDataPtr(){return &state;} };
