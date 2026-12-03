#include<iostream>
#include<cmath>

#include "coordinateConvert.hpp"
#include "constantvalue.hpp"
#include "cal_sat_pos_nav.hpp"
#include "model.hpp"

/*****************************************************************************
 * Name        : troposphericCorrection
 * Description : compute the tropheric corrections;
 *               
 * Parameters  :
 * Name                           |Da|Unit|Description
 * BLH positionBLH                 I  N/A  the BLH position of station
 * double elevation                I  N/A  the elevation of satellite
 * return value(double)            O  N/A  the tropheric correction value
 *
 *****************************************************************************/
double troposphericCorrection(BLH positionBLH, double elevation){
    double tropDryNominal = 1.013*2.27*std::exp((-0.116e-03)*positionBLH.height);
    double tropWetNominal = 0.10;

    double tropWetMap = 1.001/sqrt(0.002001+sin(elevation)*sin(elevation));
    double tropDryMap = tropWetMap;

    return tropDryNominal*tropDryMap + tropWetNominal*tropWetMap;
}

/*****************************************************************************
 * Name        : ionosphericCorrection
 * Description : compute the ionospheric corrections;
 *               
 * Parameters  :
 * Name                           |Da|Unit|Description
 * BLH positionBLH                 I  N/A  the BLH position of station
 * double elevation                I  N/A  the elevation of satellite
 * return value(double)            O  N/A  the tropheric correction value
 *
 *****************************************************************************/
double ionosphericCorrection(double sod, XYZ recPosXYZ, XYZ satPosXYZ, navHeader headefinfo){
    double klobucharHeight = 350000;
    double earthRadius = constantvalue::wgs84::AxisWgs84;
    double GEOMAGNETIC_POLE_LAT = 78.3 * (3.14159265358979 / 180.);
    double GEOMAGNETIC_POLE_LON = 291. * (3.14159265358979 / 180.);
    double GPSf1 = (154. * 10.23e6);
    double satElev, satAzim;

    BLH recPosBLH, satPosBLH;
    recPosBLH = XYZ2BLH(recPosXYZ);
    satPosBLH = XYZ2BLH(satPosXYZ);
    CompSatElAz(recPosXYZ, satPosXYZ, &satElev, &satAzim);
    // 1 计算地心角
    double fm = std::acos(earthRadius*std::cos(satElev)/(earthRadius+klobucharHeight)) - satElev;
    // 2 计算穿刺点的地理纬度（球面余弦定理）
    double ilat = std::asin(std::sin(recPosBLH.latitude)*std::cos(fm) + 
                    std::cos(recPosBLH.latitude)*std::sin(fm)*std::cos(satAzim));
    // 3 计算穿刺点的地理经度（球面正弦定理）
    double ilon = recPosBLH.longitude + fm*std::sin(satAzim)/std::cos(ilat);
    while (ilon > M_PI)  ilon -= 2 * M_PI;
    while (ilon < -M_PI) ilon += 2 * M_PI;
    
    // 4 计算地磁纬度
    double gmlat = std::asin(std::sin(ilat)*std::sin(GEOMAGNETIC_POLE_LAT) + std::cos(ilat)*std::cos(GEOMAGNETIC_POLE_LAT)*std::cos(ilon-GEOMAGNETIC_POLE_LON));
    

    // 5 计算穿刺点的地方时
    double tsub = 43200*ilon/constantvalue::physical::Pi + sod;
    if (tsub>86400) tsub -= 86400;
    else if (tsub<0) tsub += 86400;

    // 6 斜距因子
    double slantFactor = 1.0/sqrt(1.0-pow(earthRadius/(earthRadius+klobucharHeight)*std::cos(satElev),2));

    // 7 斜路径延迟量（m）
    gmlat =gmlat/constantvalue::physical::Pi;

    double alpha = headefinfo.gpsA[0] + 
            headefinfo.gpsA[1] * gmlat +
            headefinfo.gpsA[2] * pow(gmlat,2) +
            headefinfo.gpsA[3] * pow(gmlat,3);
    double beta =  headefinfo.gpsB[0] + 
            headefinfo.gpsB[1] * gmlat +
            headefinfo.gpsB[2] * pow(gmlat,2) +
            headefinfo.gpsB[3] * pow(gmlat,3);

    if (alpha<0) alpha = 0;
    if (beta<72000) beta = 72000;
    //else if (beta>144000) beta = 144000;  //Uncomment this line to fix Klobuchar excessive period

    double x,y;
    x = 2.0*constantvalue::physical::Pi*(tsub-50400)/beta;
    if (fabs(x)<=1.57) {
            y = alpha * cos(x);
    } else {
            y = 0.0;
    }

    double ionoDelaymeters, ionoDelay;
    ionoDelaymeters = slantFactor*(5e-9+y)*constantvalue::physical::SpeedOfLight; // in L1 metres

    // 计算电离层总量TECU单位
    ionoDelay = ionoDelaymeters / 40.3 * GPSf1 * GPSf1 * std::pow(10,-16); // in TECUs
    return ionoDelay;
}


/*****************************************************************************
 * Name        : correctEarthRotation
 * Description : compute the position offset of XYZ caused by Earth Rotation;
 *              地固坐标系；ECEF        
 * Parameters  :
 * Name                           |Da|Unit|Description
 * XYZ positionXYZ                 I  N/A  the XYZ position of station
 * double dt                       I  N/A  the ECEF(t1)->ECEF(t2),dt = t2-t1
 *                                 t1时刻下的位置（ECEF(t1)）在ECEF(t2)下的位置表述；
 *****************************************************************************/
void correctEarthRotation(XYZ &PositionXYZ, double dt){
        const double om_e = 7.2921151467e-5;  	// WGS-84 地球自转速率 (rad/s)

        // 旋转必须用覆盖前的旧值算出新 x/y 再赋值,否则第二行会用到已更新的 x;
        double cosA = std::cos(-om_e*dt);
        double sinA = std::sin(-om_e*dt);
        double xNew = cosA*PositionXYZ.x - sinA*PositionXYZ.y;
        double yNew = sinA*PositionXYZ.x + cosA*PositionXYZ.y;
        PositionXYZ.x = xNew;
        PositionXYZ.y = yNew;
}

