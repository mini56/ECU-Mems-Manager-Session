#pragma once
// Shared GUI/worker policy for MEMS 2J only. Bit 0 denotes background
// RAM demand. Overview and Actuators use only their own targeted windows.
namespace Mems2JAcquisition {
enum Scope { Full=1, Overview=2, Injection=5, Settings=9, Errors=17, Actuators=32, AnalysisFile=64, PassivePage=128, ConnectionTest=256, Workshop=513, WorkshopCrank=1024, WorkshopSwitch=2048, WorkshopBattery=4096, WorkshopLambda=8192, WorkshopMap=16384, WorkshopThrottle=32768, WorkshopWarmup=65536, WorkshopFaultRead=131072, WorkshopPowerdownRead=262144 };
inline int requestedScope(int page,bool recording){return recording&&page!=Workshop?Full:page;}
inline bool ramRequired(int scope){return (scope&1)!=0||scope==Overview||scope==Actuators;}
}
