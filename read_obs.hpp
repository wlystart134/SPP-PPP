#ifndef READ_OBS_HPP
#define READ_OBS_HPP
#include<iostream>
#include<array>
#include<vector>
#include<unordered_map>
#include<map>
#include<optional>

#include "timeConvert.hpp"
#include "coordinateConvert.hpp"
// 站点运动状态类型
// RINEX 3.04 标准定义的测站标记(Marker)类型
// 描述 GNSS 观测点所依附的物理载体或平台
enum class MARKERTYPE {
    GEODETIC,       // Earth-fixed, high-precision monument (固定于地球的高精度测量标志)
    NON_GEODETIC,   // Earth-fixed, low-precision monument (固定于地球的低精度测量标志)
    NON_PHYSICAL,   // Generated from network processing (由网络处理生成的虚拟点)
    SPACEBORNE,     // Orbiting space vehicle (在轨航天器/星载)
    GROUND_CRAFT,   // Mobile terrestrial vehicle (地面移动交通工具，如测量车)
    WATER_CRAFT,    // Mobile water craft (水面移动船只)
    AIRBORNE,       // Aircraft, balloon, etc. (航空器、气球等)
    FIXED_BUOY,     // "Fixed" on water surface (固定在水面的浮标)
    FLOATING_BUOY,  // Floating on water surface (漂浮在水面的浮标)
    FLOATING_ICE,   // Floating ice sheet, etc. (浮冰等)
    GLACIER,        // "Fixed" on a glacier (固定在冰川上)
    BALLISTIC,      // Rockets, shells, etc (火箭、炮弹等弹道载体)
    ANIMAL,         // Animal carrying a receiver (携带接收机的动物)
    HUMAN           // Human being (人携带)
};
// 存储导航系统测距码
struct sysObsInfo {
    int numObs;
    std::vector<std::string> obsTypes;              // 测距码类型
    std::unordered_map<std::string,int> obs2idx;    // 类型到下标的映射，方便查找
    std::unordered_map<std::string,double> lambda;  // 载波测量值到波长的映射，方便恢复测距（米）
};
// 观测数据头文件
struct obsHeader {
    double version;
    char fileType;
    char system;

    MARKERTYPE markerType=MARKERTYPE::GEODETIC;   // 判断站点动静状态,默认是静态的；

    std::string antSerial;    // 天线序列号
    std::string antType;      // 天线型号

    std::array<double,3> antDeltaHEN;   // 标石 → ARP 的偏心
    XYZ aproxPosition;        // 站点近似坐标
    double aproxPositionError;          // 初始站的精度设置

    std::map<char,sysObsInfo> sysObs;   // system:G C E R

    double interval;          // 采样间隔
    std::string refTimeSystem = "GPS";  // 默认参考时间系统是GPST
    double FirstEpochHeader;
    double LastEpochHeader;
};
// 观测数据中单颗卫星对应的一个历元观测
struct satSingleObs {
    char system;
    int  prn;
    std::map<std::string,std::optional<double>> obsValue;

    int usable = 0;         // 是否使用标志,默认不使用
    double elev = 0.0;      // 高度角
    double azim = 0.0;      // 方位角
};
// 观测数据块
struct obsRecord {
    GPST obstime;
    int epochFlag;               // 历元标记，0->正常;
                                  // 1->上一个历元到当前历元之间发生掉电 / 接收机重启; >1特殊事件
    int numSatellites;            // 可见卫星数
    double ReceiverClockOffset;   // 接收机钟差

    std::vector<satSingleObs> satList;   // 当前历元下所能观测到卫星的观测值

};
// 观测文件完整内容
struct obsRecordEntry {
    obsHeader header;
    std::vector<obsRecord> obsDataRecords;
};

// 读取观测文件的头文件
void readObsHeader(std::ifstream &is_file,obsRecordEntry &recordEntry);
// 解析单个卫星的观测行;
void readObsSingleRecord(const obsHeader &headerinfo,const std::string &satLine,obsRecord &epoch);
// 读取单个历元下的所有卫星观测数据(epochLine 是已经读到的 '>' 开头的历元行);
obsRecord readObsRecord(std::ifstream &is_file,const obsHeader &headerinfo,const std::string &epochLine);
// 读取整个观测文件
obsRecordEntry readRinexObs(std::ifstream& is_file);
#endif
