#include<iostream>
#include <iomanip>

#include "print_format.hpp"
#include "constantvalue.hpp"
#include "cal_staion_pos.hpp"


/*****************************************************************************
 * Name        : printSatStates
 * Description : print the satellites'states;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * std::ofstream &os_file          I  N/A  the file stream to write
 * const solutionRes& res          I  N/A  the solution for single satellite
 * 
 *****************************************************************************/
void printSatStates(std::ofstream &os_file, const SatState& res){
    // 静态标记：只打印一次表头
    static bool header_printed = false;

    if (!os_file.is_open())
    {
        return; // 文件没打开，直接退出
    }

    // 第一次调用：输出表头（和数据行宽度严格一一对应）
    if (!header_printed)
    {
        os_file << "# prn"
            << std::setw(10) << "GPSWeek"
            << std::setw(14) << "GPSsec"
            << std::setw(14) << "X(m)"
            << std::setw(14) << "Y(m)"
            << std::setw(14) << "Z(m)"
            << std::setw(14) << "Vx(m/s)"
            << std::setw(14) << "Vy(m/s)"
            << std::setw(14) << "Vz(m/s)"
            << std::setw(12) << "clk(us)"
            << std::setw(12) << "relativity(m)"
            << "\n";
        header_printed = true;
    }

    // 固定格式 + 固定宽度
    os_file << std::fixed
        << std::setw(3) << res.system
        << std::setw(2)<<std::setfill('0') << res.prn
        << std::setfill(' ')
        << std::setw(10) << res.gpsWeek
        << std::setw(14) << std::setprecision(6) << res.sow
        << std::setprecision(4)
        << std::setw(14) << res.position.x
        << std::setw(14) << res.position.y
        << std::setw(14) << res.position.z
        << std::setprecision(6)
        << std::setw(14) << res.velocity[0]
        << std::setw(14) << res.velocity[1]
        << std::setw(14) << res.velocity[2]
        << std::setw(12) << res.clock*1e6
        << std::setw(12) << res.relativity
        << "\n";
    os_file.flush();
}

/*****************************************************************************
 * Name        : printSatStatesList
 * Description : print the satellites'states list;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * std::ofstream &os_file          I  N/A  the file stream to write
 * std::vector<SatState> &res      I  N/A  the solution list for single satellite
 * 
 *****************************************************************************/
void printSatStatesList(std::ofstream &os_file, std::vector<SatState> &res){
    if (!os_file.is_open())
    {
        return; // 文件没打开，直接退出
    }

    // 打印逐个历元
    int length = res.size();
    for(int i=0;i<length;i++){
        printSatStates(os_file,res[i]);
    }

    os_file.close();

}


/*****************************************************************************
 * Name        : printSolRes
 * Description : print the positioning solution results;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * std::ofstream &os_file          I  N/A  the file stream to write
 * const solutionRes& res          I  N/A  the solution for single epoch
 * 
 *****************************************************************************/
void printSolRes(std::ofstream &os_file, const solutionRes& res)
{
    // 静态标记：只打印一次表头
    static bool header_printed = false;

    if (!os_file.is_open())
    {
        return; // 文件没打开，直接退出
    }

    // 第一次调用：输出表头（和数据行宽度严格一一对应）
    if (!header_printed)
    {
        os_file << "#"
            << std::setw(8) << "GPSWeek"
            << std::setw(10) << "GPSsec"
            << std::setw(14) << "dN(m)"
            << std::setw(14) << "dE(m)"
            << std::setw(14) << "dU(m)"
            << std::setw(16) << "Lat(deg)"
            << std::setw(16) << "Lon(deg)"
            << std::setw(16) << "H(m)"
            << std::setw(16) << "X(m)"
            << std::setw(16) << "Y(m)"
            << std::setw(16) << "Z(m)"
            << std::setw(14) << "dtR(m)"
            << std::setw(10) << "sigma0"
            << std::setw(10) << "nsatvisual"
            << std::setw(10) << "PDOP"
            //<< std::setw(10) << "HDOP"
            //<< std::setw(10) << "VDOP"
            << std::setw(10) << "TDOP"
            << std::setw(10) << "GDOP"
            //<< std::setw(12) << "sigmaN"
            //<< std::setw(12) << "sigmaE"
            //<< std::setw(12) << "sigmaU"
            << std::setw(12) << "ZTD(m)"
            << std::setw(4) << "flag"
            << "\n";
        header_printed = true;
    }
    if(res.flag==1){
        os_file << std::fixed
            << std::setw(8) << res.gpst.gpsweek
            << std::setw(10) << std::setprecision(6) << res.gpst.seconds
            << " The number of satellites is not enough!\n";
    }else if(res.flag==2){
        os_file << std::fixed
            << std::setw(8) << res.gpst.gpsweek
            << std::setw(10) << std::setprecision(6) << res.gpst.seconds
            << " The formular of Obersation can't converge!\n";
    }else if(res.flag==3){
        os_file << std::fixed
            << std::setw(8) << res.gpst.gpsweek
            << std::setw(10) << std::setprecision(6) << res.gpst.seconds
            << " Normal matrix is not positive definite, solve failed!\n";
    }else{
        // 固定格式 + 固定宽度
        os_file << std::fixed
            << std::setw(8) << res.gpst.gpsweek
            << std::setw(10) << std::setprecision(2) << res.gpst.seconds
            << std::setprecision(6)
            << std::setw(14) << res.solutionNEU.dN
            << std::setw(14) << res.solutionNEU.dE
            << std::setw(14) << res.solutionNEU.dU
            << std::setw(16) << res.soluteBLH.latitude * 180.0 / constantvalue::physical::Pi
            << std::setw(16) << res.soluteBLH.longitude * 180.0 / constantvalue::physical::Pi
            << std::setw(16) << res.soluteBLH.height
            << std::setw(16) << res.soluteXYZ.x
            << std::setw(16) << res.soluteXYZ.y
            << std::setw(16) << res.soluteXYZ.z
            << std::setw(14) << res.dtR
            << std::setw(10) << res.sigma0
            << std::setw(10) << res.numSatInclude
            << std::setw(10) << res.pdop
            //<< std::setw(10) << res.hdop
            //<< std::setw(10) << res.vdop
            << std::setw(10) << res.tdop
            << std::setw(10) << res.gdop
            //<< std::setw(12) << res.sigmaNEU[0]
            //<< std::setw(12) << res.sigmaNEU[1]
            //<< std::setw(12) << res.sigmaNEU[2]
            << std::setw(12) << res.ZTD
            << std::setw(4) << res.flag
            << "\n";
    }
    

    os_file.flush();
}

/*****************************************************************************
 * Name        : printSolResList
 * Description : print the station's positionsing solution list;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * std::ofstream &os_file          I  N/A  the file stream to write
 * std::vector<solutionRes> &res   I  N/A  the solution list for single observation epoch
 * 
 *****************************************************************************/
void printSolResList(std::ofstream &os_file, std::vector<solutionRes> &res){
    if (!os_file.is_open())
    {
        return; // 文件没打开，直接退出
    }

    // 打印逐个历元
    int length = res.size();
    for(int i=0;i<length;i++){
        printSolRes(os_file,res[i]);
    }

    os_file.close();
}

