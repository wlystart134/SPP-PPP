#include<iostream>
#include<string>
#include<cctype>

#include "read_nav.hpp"
#include "timeConvert.hpp"

std::vector<double> arry2vector(array_4 arr){
    std::vector<double> res;
    res.assign(arr.begin(),arr.end());
    return res;
}

/*****************************************************************************
 * Name        : readNavHeader
 * Description : read the Header of the Navigation file;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * std::ifstream& is_file          I  N/A  file stream to read
 * navRecordEntry& recordEntry     I  N/A  the contents of navigation header and datas
 *
 *****************************************************************************/
void readNavHeader(std::ifstream& is_file,navRecordEntry& recordEntry){
    std::string line;

    // 从文件第 1 行开始逐行读取,直到 END OF HEADER;
    while(std::getline(is_file,line)){
        if(line.find("RINEX VERSION / TYPE") != std::string::npos){
            recordEntry.header.version  = readTool::readDouble(line, 1, 20);
            recordEntry.header.fileType = readTool::readText(line, 21, 40)[0];
            recordEntry.header.system   = readTool::readText(line, 41, 60)[0];
        }
        else if(line.find("IONOSPHERIC CORR") != std::string::npos){
            // Galileo 电离层改正参数(3 个);
            if(line.find("GAL") != std::string::npos){
                for(int i=0;i<3;i++){
                    recordEntry.header.gal[i] = readTool::readDouble(line, 6+i*12, 17+i*12);
                }
            }
            // GPS alpha 参数;
            if(line.find("GPSA") != std::string::npos){
                for(int i=0; i<4; i++){
                    recordEntry.header.gpsA[i] = readTool::readDouble(line, 6+i*12, 17+i*12);
                }
            }
            // GPS beta 参数;
            if(line.find("GPSB") != std::string::npos){
                for(int i=0; i<4; i++){
                    recordEntry.header.gpsB[i] = readTool::readDouble(line, 6+i*12, 17+i*12);
                }
            }
            // BDS 参数(每颗卫星一行,这里只保留最后读到的);
            if(line.find("BDSA") != std::string::npos){
                for(int i=0; i<4; i++){
                    recordEntry.header.bdsA[i] = readTool::readDouble(line, 6+i*12, 17+i*12);
                }
            }
            if(line.find("BDSB") != std::string::npos){
                for(int i=0; i<4; i++){
                    recordEntry.header.bdsB[i] = readTool::readDouble(line, 6+i*12, 17+i*12);
                }
            }
            // QZSS 参数;
            if(line.find("QZSA") != std::string::npos){
                for(int i=0; i<4; i++){
                    recordEntry.header.qzsA[i] = readTool::readDouble(line, 6+i*12, 17+i*12);
                }
            }
            if(line.find("QZSB") != std::string::npos){
                for(int i=0; i<4; i++){
                    recordEntry.header.qzsB[i] = readTool::readDouble(line, 6+i*12, 17+i*12);
                }
            }
        }
        else if(line.find("TIME SYSTEM CORR") != std::string::npos){
            // 各系统行的列格式相同:a0, a1, 对应系统的周内秒，周数;
            if(line.find("GPUT") != std::string::npos){
                recordEntry.header.GPUT[0] = readTool::readDouble(line,6,22);
                recordEntry.header.GPUT[1] = readTool::readDouble(line,23,38);
                recordEntry.header.GPUT[2] = readTool::readDouble(line,39,45);
                recordEntry.header.GPUT[3] = readTool::readDouble(line,46,50);
            }
            else if(line.find("GLUT") != std::string::npos){
                recordEntry.header.GLUT[0] = readTool::readDouble(line,6,22);
                recordEntry.header.GLUT[1] = readTool::readDouble(line,23,38);
                recordEntry.header.GLUT[2] = readTool::readDouble(line,39,45);
                recordEntry.header.GLUT[3] = readTool::readDouble(line,46,50);
            }
            else if(line.find("GAUT") != std::string::npos){
                recordEntry.header.GAUT[0] = readTool::readDouble(line,6,22);
                recordEntry.header.GAUT[1] = readTool::readDouble(line,23,38);
                recordEntry.header.GAUT[2] = readTool::readDouble(line,39,45);
                recordEntry.header.GAUT[3] = readTool::readDouble(line,46,50);
            }
            else if(line.find("GAGP") != std::string::npos){
                recordEntry.header.GAGP[0] = readTool::readDouble(line,6,22);
                recordEntry.header.GAGP[1] = readTool::readDouble(line,23,38);
                recordEntry.header.GAGP[2] = readTool::readDouble(line,39,45);
                recordEntry.header.GAGP[3] = readTool::readDouble(line,46,50);
            }
            else if(line.find("BDUT") != std::string::npos){
                recordEntry.header.BDUT[0] = readTool::readDouble(line,6,22);
                recordEntry.header.BDUT[1] = readTool::readDouble(line,23,38);
                recordEntry.header.BDUT[2] = readTool::readDouble(line,39,45);
                recordEntry.header.BDUT[3] = readTool::readDouble(line,46,50);
            }
            else if(line.find("QZUT") != std::string::npos){
                recordEntry.header.QZUT[0] = readTool::readDouble(line,6,22);
                recordEntry.header.QZUT[1] = readTool::readDouble(line,23,38);
                recordEntry.header.QZUT[2] = readTool::readDouble(line,39,45);
                recordEntry.header.QZUT[3] = readTool::readDouble(line,46,50);
            }
        }
        else if(line.find("LEAP SECONDS") != std::string::npos){
            recordEntry.header.leapSeconds = readTool::readInt(line,1,6);
        }
        else if(line.find("END OF HEADER") != std::string::npos){
            break;  // 头文件读取结束;
        }
    }

    return;
}

/*****************************************************************************
 * Name        : readNav_firstlineRecord
 * Description : read the first line of datas block from the Navigation file;
 *               return true if the line is a recognized record first line;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * std::string line                I  N/A  first line string to read
 * navRecordEntry& recordEntry     I  N/A  the contents of navigation header and datas
 *
 *****************************************************************************/
bool readNav_firstlineRecord(std::string line,navRecordEntry& recordEntry){
    // RINEX 规定:数据块第一行的历元(年月日时分秒)是"该卫星所属系统自己的时间标";
    // GPS/QZS -> GPST,BDS -> BDT,GAL -> GST,GLO -> UTC(SU);
    // 目前只解析 GPS 和 BDS 卫星数据,其他星座返回 false(解析 GAL 前需先在 CalSys2GPST 补 GST 偏移);
    const char sys = line[0];
    if(sys != 'G'){
        return false;
    }

    navRecord singleRecord{};

    singleRecord.system = readTool::readText(line, 1, 1)[0];   // 卫星系统;
    singleRecord.PRN    = readTool::readInt(line, 2, 3);       // PRN(第 2~3 列);

    // TOC(第 5~23 列:年 月 日 时 分 秒),注意这是本系统时标下的时间;
    int year, month, day, hour, min, sec;
    year  = readTool::readInt(line, 5, 8);
    month = readTool::readInt(line, 9, 11);
    day   = readTool::readInt(line, 12, 14);
    hour  = readTool::readInt(line, 15, 17);
    min   = readTool::readInt(line, 18, 20);
    sec   = readTool::readInt(line, 21, 23);

    // 按系统时标统一换算成 GPST(GPS 不动,BDS 加 14 s),后面与观测历元比较时才在同一时标下;
    singleRecord.Ttoc = CalSys2GPST(std::string(1, sys), year, month, day, hour, min, sec);

    // 钟差 a0, a1, a2(第 24~80 列);
    singleRecord.a0 = readTool::readDouble(line, 24, 42);
    singleRecord.a1 = readTool::readDouble(line, 43, 61);
    singleRecord.a2 = readTool::readDouble(line, 62, 80);

    recordEntry.navDataRecords.push_back(singleRecord);
    return true;
}


/*****************************************************************************
 * Name        : readNavDataRecord
 * Description : read the data block of the Navigation file;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * std::ifstream& is_file          I  N/A  file stream to read
 * navRecordEntry& recordEntry     I  N/A  the contents of navigation header and datas
 *
 *****************************************************************************/
void readNav_DataRecord(std::ifstream& is_file,navRecordEntry& recordEntry){
    if(recordEntry.navDataRecords.empty()){
        return;   // 如果没有读取数据块的第一行时，需防止在空 vector 上调用 back();
    }
    navRecord &singleRecord = recordEntry.navDataRecords.back();
    std::string line;

    // 文件提前结束或读到空行时直接返回,避免对空行解析越界;
    auto getLine = [&is_file, &line](){
        return static_cast<bool>(std::getline(is_file,line)) && !line.empty();
    };

    // 读取第二行:IODE, Crs, Delta n, M0;
    if(!getLine()) return;
    singleRecord.IODE   = static_cast<int>(readTool::readDouble(line, 5, 23)); 
    singleRecord.crs    = readTool::readDouble(line, 24, 42);
    singleRecord.deltan = readTool::readDouble(line, 43, 61);
    singleRecord.M0     = readTool::readDouble(line, 62, 80);

    // 读取第三行:Cuc, e, Cus, sqrt(A);
    if(!getLine()) return;
    singleRecord.cuc   = readTool::readDouble(line, 5, 23);
    singleRecord.e     = readTool::readDouble(line, 24, 42);
    singleRecord.cus   = readTool::readDouble(line, 43, 61);
    singleRecord.sqrta = readTool::readDouble(line, 62, 80);

    // 读取第四行:Toe, Cic, OMEGA0, Cis;
    if(!getLine()) return;
    singleRecord.toe    = readTool::readDouble(line, 5, 23);
    singleRecord.cic    = readTool::readDouble(line, 24, 42);
    singleRecord.OMEGA0 = readTool::readDouble(line, 43, 61);
    singleRecord.cis    = readTool::readDouble(line, 62, 80);

    // 读取第五行:i0, Crc, omega, OMEGADOT;
    if(!getLine()) return;
    singleRecord.i0       = readTool::readDouble(line, 5, 23);
    singleRecord.crc      = readTool::readDouble(line, 24, 42);
    singleRecord.omega    = readTool::readDouble(line, 43, 61);
    singleRecord.OMEGADOT = readTool::readDouble(line, 62, 80);

    // 读取第六行:IDOT, L2 码, GPS 周, L2 P 数据标志;
    if(!getLine()) return;
    singleRecord.IDOT        = readTool::readDouble(line, 5, 23);
    singleRecord.codesOnL2   = static_cast<int>(readTool::readDouble(line, 24, 42));
    singleRecord.GPSweek     = static_cast<int>(readTool::readDouble(line, 43, 61));
    singleRecord.L2Pdataflag = static_cast<int>(readTool::readDouble(line, 62, 80));

    // 读取第七行:卫星精度, 卫星健康, TGD;第 4 个字段 GPS 是 IODC,BDS 是 TGD2(B3I);
    if(!getLine()) return;
    singleRecord.SVaccuracy = readTool::readDouble(line, 5, 23);
    singleRecord.SVhealth   = static_cast<int>(readTool::readDouble(line, 24, 42));
    singleRecord.TGD[0]     = readTool::readDouble(line, 43, 61);
    if(line.size() > 61){
        if(singleRecord.system == 'G'){
            singleRecord.IODC = static_cast<int>(readTool::readDouble(line, 62, 80));
        }else{
            singleRecord.TGD[1] = readTool::readDouble(line, 62, 80);
        }
    }

    // 读取第八行:发射时刻, 拟合区间;
    if(!getLine()) return;
    singleRecord.transTime   = readTool::readDouble(line, 5, 23);
    singleRecord.fitInterval = readTool::readDouble(line, 24, 42);

    return;
}

/*****************************************************************************
 * Name        : readRinexNav
 * Description : read the rinex format of the Navigation file;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * std::ifstream& is_file          I  N/A  file stream to read
 *
 *****************************************************************************/
navRecordEntry readRinexNav(std::ifstream& is_file){
    // 读取头文件
    navRecordEntry navinfo{};
    readNavHeader(is_file,navinfo);

    std::string line;
    while(std::getline(is_file,line)){
        // 记录起始行第 1 列是系统字母(G/R/E/C/I/J/S),续行以空格开头;
        if(line.empty() || !std::isalpha(static_cast<unsigned char>(line[0]))){
            continue;   // 跳过空行和续行;
        }
        // 第一行识别成功(目前只有 GPS)才继续读后面 7 行轨道参数;
        if(readNav_firstlineRecord(line, navinfo)){
            readNav_DataRecord(is_file, navinfo);
        }
    }
    
    return navinfo;
}
