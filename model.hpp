#ifndef MODEL_HPP
#define MODEL_HPP
#include<iostream>
#include "coordinateConvert.hpp"
#include "read_nav.hpp"

// 用简单公式和映射函数来计算对流层延迟
double troposphericCorrection(BLH positionBLH, double elevation);
// 计算电离层延迟量对应的总电子量（单位：TECU）
double ionosphericCorrection(double sod, XYZ recPosXYZ, XYZ satPosXYZ, navHeader headefinfo);
// 地球自转改正
void correctEarthRotation(XYZ &PositionXYZ, double dt);


#endif