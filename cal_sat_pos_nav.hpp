#ifndef CAL_SAT_POS_NAV_HPP
#define CAL_SAT_POS_NAV_HPP

#include<vector>
#include<array>
#include "read_nav.hpp"
#include "coordinateConvert.hpp"

// 卫星状态信息
struct SatState {
    char system;
    int prn;
    int gpsWeek;
    double sow;
    XYZ position;
    std::array<double,3> velocity;
    double clock;
    double relativity;
    int usable = 1;
};

// 选择最近的卫星轨道参数块；
const navRecord* selectClosestRecord(char system, int currGpsWeek, double currGpsSec, int prn,
                                     const std::vector<navRecord>& records, double& tk);
// 计算广播星历中卫星的位置                                     
SatState calNavSatState(int currGpsWeek, double currGpsSec,const navRecord* recordPtr);
// 计算广播星历中最近历元的卫星的位置
SatState calNearestNavSatState(char system, int currGpsWeek, double currGpsSec, int prn,
                                     const std::vector<navRecord>& records);
// 广播星历转SP3
std::vector<SatState> BRDC2SP3(navRecordEntry &navEntry,double sampling);
#endif
