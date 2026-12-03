#include<iostream>
#include<cmath>
#include "coordinateConvert.hpp"
#include "constantvalue.hpp"


/*****************************************************************************
 * Name        : BLH2XYZ
 * Description : Transforms from BLH to XYZ
 * Parameters  :
 * Name                           |Da|Unit|Description
 * const BLH &positionBLH           I  rad,rad,m Station position in BLH
 * XYZ positionXYZ                  O  m         Station position in XYZ
 *****************************************************************************/
XYZ BLH2XYZ(const BLH positionBLH){
    namespace wgs84c = constantvalue::wgs84;
    XYZ positionXYZ;
    // 计算卯酉圈半径N
    double w = std::sqrt(1.0-wgs84c::EccentricitySquared*std::sin(positionBLH.latitude)*std::sin(positionBLH.latitude));   // 辅助量w=sqrt(1-e²sin²B)
    double N = wgs84c::AxisWgs84 / w;
    
    // calculate X value;
    positionXYZ.x = (N + positionBLH.height)*std::cos(positionBLH.latitude)*std::cos(positionBLH.longitude);
    // calculate Y value;
    positionXYZ.y = (N + positionBLH.height)*std::cos(positionBLH.latitude)*std::sin(positionBLH.longitude);
    // calculate Z value;
    positionXYZ.z = (N*(1.0-wgs84c::EccentricitySquared)+ positionBLH.height)*std::sin(positionBLH.latitude);
    
    return positionXYZ;
}

/*****************************************************************************
 * Name        : XYZ2BLH
 * Description : Transforms from XYZ to BLH
 * Parameters  :
 * Name                           |Da|Unit|Description
 * const XYZ &positionXYZ           I  m         Station position in XYZ
 * BLH  positionBLH                 O  rad,rad,m Station position in BLH
 *****************************************************************************/
BLH XYZ2BLH(const XYZ positionXYZ){
    constexpr double latitudeTolerance = 1.0e-12;
    constexpr double heightTolerance = 1.0e-5;
    
    // dist(x,y)
    double sqrtXY = std::sqrt(positionXYZ.x*positionXYZ.x + positionXYZ.y*positionXYZ.y);
    
    double latitude = positionXYZ.z / sqrtXY;   //初始化纬度值
    double height = 0.0;                        // 初始化大地高
    double deltaLatitude = 1.0;
    double deltaHeight = 1.0;

    BLH positionBLH;
    // calculate Lontitude directly;
    positionBLH.longitude = std::atan2(positionXYZ.y, positionXYZ.x);

    // calculating latitude needs iterative algorithm;
    double secondEccentricitySquared = 1 / (1 - constantvalue::wgs84::EccentricitySquared) - 1;   //第二偏心率
    double c = constantvalue::wgs84::AxisWgs84 / std::sqrt(1 - constantvalue::wgs84::EccentricitySquared);

    double previousLatitude;
    double previousHeight;
    double p;               // 纬度B计算公式中的分母，分子简化为Z，方便计算;
    double NsinB,tanB;
    while(deltaLatitude > latitudeTolerance || deltaHeight > heightTolerance){
        previousLatitude = latitude;
        previousHeight = height;

        tanB = std::tan(latitude);
        NsinB = c*tanB / std::sqrt(1 + tanB*tanB + secondEccentricitySquared);
        p = sqrtXY / (1 + 
            (1/positionXYZ.z)*constantvalue::wgs84::EccentricitySquared*NsinB);
        
        // updated Latitude;
        latitude = std::atan2(positionXYZ.z, p);
        // updated Height;
        height = positionXYZ.z / std::sin(latitude) - 
            NsinB * (1 - constantvalue::wgs84::EccentricitySquared) / std::sin(latitude) ;

        deltaLatitude = std::abs(latitude - previousLatitude);
        deltaHeight = std::abs(height - previousHeight);
    }

    // save results;
    positionBLH.latitude = latitude;
    positionBLH.height = height;

    return positionBLH;
}

/*****************************************************************************
 * Name        : BLH2NEUMat
 * Description : Transforms from XYZ to NEU
 * Parameters  :
 * Name                          |Da|Unit|Description
 * const BLH &positionBLH         I  m  Station position in BLH
 * std::vector<double> mat        I  m  The matrix for conversion from XYZ to NEU
 *****************************************************************************/
void BLH2NEUMat(const BLH positionBLH, std::vector<double> &Mat){
    Mat.resize(9);

    // The values are saved by line;
    Mat[0] = -std::sin(positionBLH.latitude)*std::cos(positionBLH.longitude);
    Mat[1] = -std::sin(positionBLH.latitude)*std::sin(positionBLH.longitude);
    Mat[2] = std::cos(positionBLH.latitude);

    Mat[3] = -std::sin(positionBLH.longitude);
    Mat[4] = std::cos(positionBLH.longitude);
    Mat[5] = 0;

    Mat[6] = std::cos(positionBLH.latitude)*std::cos(positionBLH.longitude);
    Mat[7] = std::cos(positionBLH.latitude)*std::sin(positionBLH.longitude);
    Mat[8] = std::sin(positionBLH.latitude);

}

/*****************************************************************************
 * Name        : CompPosNEU
 * Description : Transforms from XYZ<->XYZ to NEU
 * Parameters  :
 * Name                           |Da|Unit|Description
 * const XYZ Xr                     I  m    receiver position in XYZ
 * const XYZ Xs                     I  m    satellite position in XYZ
 * double positionNEU[]             O  m Station position in NEU
 *                                  0->N,1->E,2->U;
 *****************************************************************************/
void CompPosNEU(const XYZ Xr, const XYZ Xs,std::vector<double> &positionNEU){
    double dX = Xs.x - Xr.x;
    double dY = Xs.y - Xr.y;
    double dZ = Xs.z - Xr.z;

    // get the position in BLH;
    BLH receiverPosBLH = XYZ2BLH(Xr);
    // calcute the conversion matrix from XYZ to NEU;
    std::vector<double> mat;
    BLH2NEUMat(receiverPosBLH,mat);
     
    // compute the position in NEU;
    positionNEU.resize(3);
    positionNEU[0] = mat[0]*dX + mat[1]*dY + mat[2]*dZ; 
    positionNEU[1] = mat[3]*dX + mat[4]*dY + mat[5]*dZ; 
    positionNEU[2] = mat[6]*dX + mat[7]*dY + mat[8]*dZ; 
}

/*****************************************************************************
 * Name        : CompSatElAz
 * Description : compute the elevation and azimuth of satellites
 * Parameters  :
 * Name                           |Da|Unit|Description
 * const XYZ Xr                     I  m    receiver position in XYZ
 * const XYZ Xs                     I  m    satellite position in XYZ
 * double *Elev                     O  rad  The elevation of satellite
 * double *Azim                     O  rad  The azimuth of satellite
 *****************************************************************************/
void CompSatElAz(const XYZ Xr, const XYZ Xs, double *Elev, double *Azim){
    std::vector<double> neu;
    CompPosNEU(Xr,Xs,neu);

    // compute the horizon distance;
    double horizontalDist =std::sqrt(neu[0]*neu[0] + neu[1]*neu[1]);

    // compute elevation;
    *Elev = std::atan2(neu[2],horizontalDist);

    // compute azimuth;
    *Azim = std::atan2(neu[1],neu[0]);
    if (*Azim < 0.0) {
        *Azim += 2.0 * constantvalue::physical::Pi; // 归化到 [0, 2pi)
    }
}













