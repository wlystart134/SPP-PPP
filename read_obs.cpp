#include<iostream>
#include<fstream>
#include<stdexcept>

#include "reader_tool.hpp"
#include "timeConvert.hpp"
#include "read_obs.hpp"

/*****************************************************************************
 * Name        : readObsHeader
 * Description : read the Header of the Observatgion file;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * std::ifstream& is_file          I  N/A  observation Rinex file stream to read
 * return value(obsHeader)         O  N/A  the contents of observation header
 *
 *****************************************************************************/
void readObsHeader(std::ifstream &is_file,obsRecordEntry &recordEntry){
    obsHeader headerinfo;
    if(!is_file.is_open()){
        throw std::runtime_error("\nObs File can't be opened normally!\n");
    }

    std::string line;
    while(std::getline(is_file,line)){
        if(line.find("RINEX VERSION / TYPE")!=std::string::npos){
            headerinfo.version = readTool::readDouble(line,1,9);        // 文件版本
            headerinfo.fileType = readTool::readText(line,21,21)[0];    // 文件类型
            headerinfo.system = readTool::readText(line,41,41)[0];      // 星座类型

        }else if(line.find("ANT # / TYPE")!=std::string::npos){
            // 接收机天线型号
            headerinfo.antSerial =  readTool::readText(line,1,20);
            headerinfo.antType =  readTool::readText(line,21,40);
        }else if(line.find("ANTENNA: DELTA H/E/N")!=std::string::npos){
            // ARP和标石的偏差
            headerinfo.antDeltaHEN[0] =  readTool::readDouble(line,1,14);
            headerinfo.antDeltaHEN[1] =  readTool::readDouble(line,15,28);
            headerinfo.antDeltaHEN[2] =  readTool::readDouble(line,29,42);
        }else if(line.find("APPROX POSITION XYZ")!=std::string::npos){
            // 站点近似坐标
            headerinfo.aproxPosition.x =  readTool::readDouble(line,1,14);
            headerinfo.aproxPosition.y =  readTool::readDouble(line,15,28);
            headerinfo.aproxPosition.z =  readTool::readDouble(line,29,42);
        }else if(line.find("SYS / # / OBS TYPES")!=std::string::npos){
            // 关于载波相位的波长值还未填写；
            std::string system = readTool::readText(line,1,1);
            if(system.empty()){
                continue;
            }
            char systemflag = system[0];
            headerinfo.sysObs[systemflag].numObs = readTool::readInt(line,4,6);     // 不同类型观测值的数量

            int count = headerinfo.sysObs[systemflag].numObs;
            int j = 1;      // 代表某系统一行中的某个观测类型的序号，起始为1
            for(int i=1;i<=count;i++){
                std::string tba = readTool::readText(line,3+j*4, 6+j*4);   // type band attribute
                headerinfo.sysObs[systemflag].obsTypes.push_back(tba);
                headerinfo.sysObs[systemflag].obs2idx[tba] = i;             // 测量类型对应下标
                j++;//读取下一个观测类型

                if(i%13==0 && i<count){
                    // 类型数超过 13 时,下一行是第 1 列为空的续行,读进来继续;
                    std::getline(is_file, line);
                    j = 1;
                }
            }
        }else if(line.find("INTERVAL")!=std::string::npos){
            headerinfo.interval = readTool::readDouble(line,1,18);
        }else if(line.find("TIME OF FIRST OBS")!=std::string::npos){
            int year, month, day, hour, min;
            double sec;

            year  = readTool::readInt(line, 1, 6);
            month = readTool::readInt(line, 7, 12);
            day   = readTool::readInt(line, 13, 18);
            hour  = readTool::readInt(line, 19, 24);
            min   = readTool::readInt(line, 25, 30);
            sec   = readTool::readDouble(line, 31, 43);   // 秒字段是小数格式(如 0.0000000),不能用 readInt;

            headerinfo.refTimeSystem = readTool::readText(line,49,51);

            // 该历元是 refTimeSystem 时标下的时间,这里只按日历换算存成 MJD(与星历比较时用 CalSys2GPST 统一时标);
            headerinfo.FirstEpochHeader = Cal2MJD(year, month, day, hour, min,sec);
        }else if(line.find("TIME OF LAST OBS")!=std::string::npos){
            int year, month, day, hour, min;
            double sec;

            year  = readTool::readInt(line, 1, 6);
            month = readTool::readInt(line, 7, 12);
            day   = readTool::readInt(line, 13, 18);
            hour  = readTool::readInt(line, 19, 24);
            min   = readTool::readInt(line, 25, 30);
            sec   = readTool::readDouble(line, 31, 43);
            headerinfo.LastEpochHeader = Cal2MJD(year, month, day, hour, min,sec);
        }else if(line.find("END OF HEADER")!=std::string::npos){
            break;    // 头文件读取结束;
        }
    }

    recordEntry.header = headerinfo;
    return;
}

/*****************************************************************************
 * Name        : readObsRecord
 * Description : read one epoch of the Observation file;
 *               解析已经读到的 '>' 历元行,再顺序读取 numSatellites 条卫星观测行;
 *               时间逻辑:历元的年月日时分秒按头文件 TIME OF FIRST OBS 标注的时标
 *               (混合文件通常是 GPS)换算成 GPST,不是 UTC;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * std::ifstream& is_file          I  N/A  observation Rinex file stream to read
 * const obsHeader &headerinfo     I  N/A  observation Rinex file Header
 * const std::string &epochLine    I  N/A  已经读到的 '>' 开头的历元行
 * return value(obsRecord)         O  N/A  single epoch observation datas
 *
 *****************************************************************************/
obsRecord readObsRecord(std::ifstream &is_file,const obsHeader &headerinfo,const std::string &epochLine){
    obsRecord epoch{};    // 零初始化;

    if(!is_file.is_open()){
        throw std::runtime_error("\nObs File can't be opened normally!\n");
    }

    // 解析历元行 '>' 之后的 年 月 日 时 分 秒(列号按 '>' 占第 1 列计算);
    int year, month, day, hour, min;
    double sec;

    year  = readTool::readInt(epochLine, 3, 6);
    month = readTool::readInt(epochLine, 8, 9);
    day   = readTool::readInt(epochLine, 11, 12);
    hour  = readTool::readInt(epochLine, 14, 15);
    min   = readTool::readInt(epochLine, 17, 18);
    sec   = readTool::readDouble(epochLine, 20, 29);

    // 关键:历元的"年月日时分秒"是 TIME OF FIRST OBS 标注的时标,不是 UTC;
    epoch.obstime = CalSys2GPST(headerinfo.refTimeSystem, year, month, day, hour, min, sec);

    epoch.epochFlag     = readTool::readInt(epochLine, 32, 32);       // 0->正常 1->电源故障;
                                                                      // 2-5->特殊记录历元;
    epoch.numSatellites = readTool::readInt(epochLine, 33, 35);
    if(epochLine.size() > 39){
        epoch.ReceiverClockOffset = readTool::readDouble(epochLine, 44, 56);   // 接收机钟差(可缺省);
    }

    // 历元标志 2-5 表示后面跟的是特殊记录行(相位偏移/外部事件等),
    // 此时数量字段是特殊记录的条数而不是卫星数;真实卫星数据在其后
    // flag=0 的重复历元行中,由外层循环继续读取;
    if(epoch.epochFlag >= 2){
        std::string specialLine;
        for(int i=0;i<epoch.numSatellites;i++){
            if(!std::getline(is_file,specialLine)){
                throw std::runtime_error("obs file ended in the middle of an epoch!");
            }
        }
        return epoch;   // 卫星列表为空,调用方跳过该历元;
    }

    // 顺序读取本历元下每颗卫星的观测行(读几行由 numSatellites 决定,不靠找 '>' 来对齐);
    epoch.satList.reserve(epoch.numSatellites);
    for(int i=0;i<epoch.numSatellites;i++){
        std::string satLine;
        if(!std::getline(is_file,satLine)){
            throw std::runtime_error("obs file ended in the middle of an epoch!");
        }
        readObsSingleRecord(headerinfo, satLine, epoch);
    }

    return epoch;
}

/*****************************************************************************
 * Name        : readObsSingleRecord
 * Description : read one satellite's observation line into the epoch;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * const obsHeader &headerinfo     I  N/A  observation Rinex file Header
 * const std::string &satLine      I  N/A  该卫星的观测行
 * obsRecord &epoch                I/O     解析结果放入该历元的卫星列表
 *
 *****************************************************************************/
void readObsSingleRecord(const obsHeader &headerinfo,const std::string &satLine,obsRecord &epoch){
    satSingleObs singleObs{};

    singleObs.system = readTool::readText(satLine, 1, 1)[0];
    singleObs.prn    = readTool::readInt(satLine, 2, 3);

    auto it = headerinfo.sysObs.find(singleObs.system); // 当前系统观测情况(数量,类型)
    sysObsInfo currInfo;
    if(it != headerinfo.sysObs.end()){
        currInfo = it->second;
    }else{
        throw std::runtime_error("obs system not defined in header: " + std::string(1, singleObs.system));
    }

    // 逐列读取观测值;缺测字段是空格,跳过即可;
    for(int j=0;j<currInfo.numObs;j++){
        int start = 4 + j*16;
        if(start > (int)satLine.size()){
            break; 
        }
        int end = start + 13;    // 数值部分共 14 列(只取数值,不含后面的 LLI 和 SSI);
        if(readTool::readText(satLine, start, end).empty()){
            continue;   // 该观测量缺测;
        }
        singleObs.obsValue[currInfo.obsTypes[j]] = readTool::readDouble(satLine, start, end);
    }

    epoch.satList.push_back(singleObs);
}

/*****************************************************************************
 * Name        : readRinexObs
 * Description : read the rinex format of the Observation file;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * std::ifstream& is_file          I  N/A  file stream to read
 * return value                    O  N/A  observation file datas
 *
 *****************************************************************************/
obsRecordEntry readRinexObs(std::ifstream& is_file){
    // 读取头文件
    obsRecordEntry obsinfo{};
    readObsHeader(is_file,obsinfo);

    std::string line;
    while(std::getline(is_file,line)){
        // 只找 '>' 开头的历元行;找到后把这一行传给 readObsRecord,
        if(line.empty() || line[0]!='>'){
            continue;   // 跳过空行和非历元行;
        }
        try{
            obsRecord epoch = readObsRecord(is_file,obsinfo.header,line);
            if(epoch.satList.empty()){
                continue;   // flag>=2 的特殊记录历元,没有卫星数据;
            }
            obsinfo.obsDataRecords.push_back(epoch);
        }catch(const std::exception& e){
            // 文件在历元中途结束(下载不完整/接收机中断):
            // 最后这个不完整历元的卫星行数不够,保留之前已完整读取的历元,停止读取即可;
            std::cout << "warning: obs file truncated at epoch \"" << line.substr(1, 20)
                      << "...\", keep " << obsinfo.obsDataRecords.size() << " epochs (" << e.what() << ")" << std::endl;
            break;
        }
    }

    return obsinfo;
}
