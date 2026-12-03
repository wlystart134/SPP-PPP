#ifndef COORDINATE_CONVERT_HPP
#define COORDINATE_CONVERT_HPP

#include<iostream>
#include<vector>

// Coordinates handling structure
typedef struct{
    double x=0.0;
    double y=0.0;
    double z=0.0;
}XYZ;
typedef struct{
    double latitude=0.0;
    double longitude=0.0;
    double height=0.0;
}BLH;
typedef struct{
    double dN=0.0;
    double dE=0.0;
    double dU=0.0;
}NEU;

// Coordinates conversion functions
XYZ BLH2XYZ(const BLH positionBLH);
BLH XYZ2BLH(const XYZ positionXYZ);

void BLH2NEUMat(const BLH positionBLH, std::vector<double> &Mat);       // 输出参数必须用引用,按值传参改的是副本;
void CompPosNEU(const XYZ Xr, const XYZ Xs,std::vector<double> &positionNEU);
void CompSatElAz(const XYZ Xr, const XYZ Xs, double *Elev, double *Azim);

#endif
