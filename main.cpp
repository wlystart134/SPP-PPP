#include<iostream>
#include<fstream>
#include <iomanip>
#include<string>
#include<cstdlib>

#include "timeConvert.hpp"
#include "coordinateConvert.hpp"
#include "constantvalue.hpp"
#include "reader_tool.hpp"
#include "read_nav.hpp"
#include "cal_sat_pos_nav.hpp"
#include "read_obs.hpp"
#include "print_format.hpp"

int main(int argc, char *argv[]){
    /*if(argc < 5){
        std::cout << "parameters are not enough!\n\nplease input:\n"<< "e.g. spp.exe  system gpsweek  sow  prn\n";
        std::cout << "e.g. spp.exe    G     2443   86000  1  ";
        return 1;   // 参数不足必须退出,否则 argv[1] 为空指针,后面直接崩溃;
    }*/
    // 时间转换工具测试：
    /*UTCtime t;
    std::cout << "\n********************************************\n";
    std::cout<<"Please input UTC like YY MM DD HH mm ss :"<<std::endl;
    std::cin>>t.year>>t.month>>t.day>>t.hour>>t.minute>>t.sec;

    std::cout << "\n\n********************************************\n";
    double mjd = UTC2MJD(t.year,t.month,t.day,t.hour,t.minute,t.sec);
    std::cout << "UTC->MJD :"<< mjd << std::endl; 
    
    std::cout << "\n\n********************************************\n";
    UTCtime utc = MJD2UTC(mjd);
    std::cout << "MJD->UTC :\n" << "year:"<<utc.year<<std::endl
    <<"month:"<<utc.month<<std::endl
    <<"day:"<<utc.day<<std::endl
    <<"hour:"<<utc.hour<<std::endl
    <<"minute:"<<utc.minute<<std::endl
    <<"sec:"<<utc.sec<<std::endl;

    // MJD->GPST
    GPST gpst = MJD2GPST(mjd);
    std::cout << "\n\n********************************************\n";
    std::cout <<"MJD->GPST:"<< gpst.gpsweek 
    << ", "<<gpst.dow 
    <<", "<<gpst.seconds
    <<std::endl;
         
    // GPST->MJD
    std::cout << "\n\n********************************************\n";
    std::cout <<"GPST->MJD:"<<GPST2MJD(gpst);

    // UTC->TTime
    TTime t1 = UTC2TTime(t);
    std::cout << "\n\n********************************************\n";
    std::cout <<"UTC->TTime:\n"<<"Year:"<<UTC2TTime(t).year
    << std::endl << "DOY:" << UTC2TTime(t).doy
    << std::endl << "SOD:" << UTC2TTime(t).sod;

    // TTime->UTC
    UTCtime utc2t= TTime2UTC(t1);
    std::cout << "\n\n********************************************\n";
    std::cout << "TTime->UTC :\n" << "year:"<<utc2t.year<<std::endl
    <<"month:"<<utc2t.month<<std::endl
    <<"day:"<<utc2t.day<<std::endl
    <<"hour:"<<utc2t.hour<<std::endl
    <<"minute:"<<utc2t.minute<<std::endl
    <<"sec:"<<utc2t.sec<<std::endl;

    // TTime->MJD;
    std::cout << "\n\n********************************************\n";
    double mjd1 = TTime2MJD(t1);
    std::cout << "TTime->MJD :\n" << mjd1<<std::endl;
    // MJD->TTime;
    TTime tt2 = MJD2TTime(mjd1);
    std::cout << "\n\n********************************************\n";
    std::cout <<"MJD->TTime:\n"<<"Year:"<<tt2.year
    << std::endl << "DOY:" << tt2.doy
    << std::endl << "SOD:" << tt2.sod; */
    
    // 坐标转换工具测试：
    /*double lon_deg;
    double latitude_deg;
    double height;
    double PI = constantvalue::physical::Pi;
    std::cout<<"\n\n**************************************\n";
    std::cout<<"Please input BLH(deg deg m): ";
    std::cin>> latitude_deg>>lon_deg>>height;
    std::cout<<"\n**************************************\n";

    double lon_rad = lon_deg*PI/180.0;
    double latitude_rad = latitude_deg*PI/180.0;
    BLH positionBLH{latitude_rad,lon_rad,height};


    std::cout << std::fixed << std::setprecision(6);
    // BLH -> XYZ:
    std::cout<<"\n\n**************************************\n";
    XYZ positionXYZ = BLH2XYZ(positionBLH);
    std::cout<<"BLH("<<positionBLH.latitude<<", "
    <<positionBLH.longitude<<", "
    <<positionBLH.height<<")"<<std::endl;

    std::cout<<"BLH->XYZ: "<<std::endl
    <<"XYZ("<<positionXYZ.x<<", "
    <<positionXYZ.y<<", "
    <<positionXYZ.z<<")"<<std::endl;
    std::cout<<"\n**************************************\n";


    // XYZ -> BLH:
    std::cout<<"\n\n**************************************\n";
    BLH positionBLH2 = XYZ2BLH(positionXYZ);

    std::cout<<"XYZ->BLH: "<<std::endl
    <<"BLH("<<positionBLH2.latitude*180 / PI<<", "
    <<positionBLH2.longitude*180/PI<<", "
    <<positionBLH2.height<<")"<<std::endl;
    std::cout<<"\n**************************************\n";*/

    // ENU计算
    /*BLH recBLH;
    BLH satBLH;
    double PI = constantvalue::physical::Pi;

    std::cout<<"\n\n**************************************\n";
    std::cout<<"Please input reference position BLH(deg deg m): ";
    std::cin>> recBLH.latitude>>recBLH.longitude>>recBLH.height;
    
    std::cout<<"\nPlease input observation position BLH(deg deg m): ";
    std::cin>> satBLH.latitude>>satBLH.longitude>>satBLH.height;
    std::cout<<"\n**************************************\n";
    
    recBLH.latitude *= (PI/180);
    recBLH.longitude *= (PI/180);
    satBLH.latitude *= (PI/180);
    satBLH.longitude *= (PI/180);

    std::cout<<"\n\n**************************************\n";
    std::vector<double> NEU;
    XYZ recXYZ = BLH2XYZ(recBLH);
    XYZ satXYZ = BLH2XYZ(satBLH);

    CompPosNEU(recXYZ,satXYZ,NEU);
    std::cout<< "convert to NEU: ( " << NEU[0] << " ," << NEU[1] << " ," << NEU[2] << " )\n" ;

    double elev, azim;
    CompSatElAz(recXYZ, satXYZ, &elev, &azim);
    std::cout<<"Elevation (deg): " << elev*180 /PI <<", \n"<< "Azimuth (deg): " << azim*180 / PI;
    std::cout<<"\n**************************************\n"; */


    // 读取工具测试；
    /* std::string comment(20,'*');
    std::string words;
    std::cout<<"\n\n"<<"start"<<comment<<'\n';
    std::cout<<"please input a sentence:\n";
    std::getline(std::cin,words);
    std::cout<<"\n"<<comment<<"  end"<<'\n';

    std::cout<<"\n\n"<<"start"<<comment<<'\n';
    std::cout<<"please input the start and end position: ";
    int start,end;
    std::cin >> start >> end;
    std::string readpart = readTool::field(words,start,end);
    std::cout << "the result is : "<< readpart;
    std::cout<<"\n"<<comment<<"  end"<<'\n';

    std::cout<<"\n\n"<<"start"<<comment<<'\n';
    std::string trimpart = readTool::trim(readpart);
    std::cout << "the trim space result is : "<< trimpart;
    std::cout << "the length : "<< trimpart.size();
    std::cout<<"\n"<<comment<<"  end"<<'\n';

    // std::cout<<"\n\n"<<"start"<<comment<<'\n';
    // int intpart = readTool::readInt(words,start,end);
    // std::cout << "the integer result is : "<< intpart;
    // std::cout<<"\n"<<comment<<"  end"<<'\n';

    std::cout<<"\n\n"<<"start"<<comment<<'\n';
    double doublepart = readTool::readDouble(words,start,end);
    std::cout << "the double result is : "<< doublepart;
    std::cout<<"\n"<<comment<<"  end"<<'\n'; */
    
    // 读取NAV文件
    /*std::string filepath = "E:/SPP_PPT/SPP_project/datas/BRDC00IGS_R_20263220000_01D_MN.rnx";
    std::ifstream is_file;
    is_file.open(filepath);
    if(!is_file.is_open()){
        std::cout << "无法打开导航文件: " << filepath << std::endl;
        return 1;
    }

    std::string s(20,'*');
    navRecordEntry navinfo{};
    try{
        navinfo = readRinexNav(is_file);
    }catch(const std::exception& e){
        std::cout << "读取导航文件出错: " << e.what() << std::endl;
        is_file.close();
        return 1;
    }
        
        std::cout << std::setw(20)<<navinfo.header.version<<" ";
        std::cout << std::setw(20)<<navinfo.header.fileType<<" ";
        std::cout << std::setw(20)<<navinfo.header.system<<"\n";

        for(size_t i = 0; i < navinfo.navDataRecords.size() && i < 4; i++){
            std::cout<<"\n\n"<<s<<"\n";
            std::cout<<navinfo.navDataRecords[i].system;
            std::cout << std::setw(2)<<std::setfill('0') << navinfo.navDataRecords[i].PRN;
            std::cout << std::setfill(' ');   // 恢复默认填充,否则后面 setw 全补 0;
            std::cout << std::setw(8) << navinfo.navDataRecords[i].Ttoc.gpsweek;
            std::cout << std::setw(8) << navinfo.navDataRecords[i].Ttoc.seconds;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].a0;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].a1;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].a2;

            std::cout<< "\n";
            std::cout << std::setw(23) << std::right << navinfo.navDataRecords[i].IODE;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].crs;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].deltan;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].M0;

            std::cout<< "\n";
            std::cout << std::setw(23) << std::right << navinfo.navDataRecords[i].cuc;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].e;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].cus;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].sqrta;

            std::cout<< "\n";
            std::cout << std::setw(23) << std::right << navinfo.navDataRecords[i].toe;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].cic;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].OMEGA0;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].cis;

            std::cout<< "\n";
            std::cout << std::setw(23) << std::right << navinfo.navDataRecords[i].i0;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].crc;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].omega;
            std::cout << std::setw(19) << std::right << navinfo.navDataRecords[i].OMEGADOT;

            std::cout<<"\n"<<s<<"\n\n";
        }
    
    is_file.close(); */
    
    // SP3 打印卫星状态
    /*std::string filepath = "E:/SPP_PPT/SPP_project/datas/BRDC00IGS_R_20263220000_01D_MN.rnx";
    std::ifstream is_file(filepath);

    if(is_file.is_open()){
        navRecordEntry navinfo{};
        try{
            navinfo = readRinexNav(is_file);
        }catch(const std::exception& e){
            std::cout << "读取导航文件出错: " << e.what() << std::endl;
            return 1;
        }

        std::string printSp3FilePath = "E:/SPP_PPT/SPP_project/datas/Sp3_2026322.SP3";
        std::ofstream os_file(printSp3FilePath);
        std::vector<SatState> SatStateList = BRDC2SP3(navinfo,300);

        printSatStatesList(os_file, SatStateList);   

        if(os_file.is_open()){
            os_file.close();
        }
        is_file.close();
    }*/

    // 寻找最近历元
    /*std::string filepath = "E:/SPP_PPT/SPP_project/datas/BRDC00IGS_R_20263060000_01D_MN.rnx";
    std::ifstream is_file(filepath);

    if(is_file.is_open()){
        navRecordEntry navinfo{};
        try{
            navinfo = readRinexNav(is_file);
        }catch(const std::exception& e){
            std::cout << "读取导航文件出错: " << e.what() << std::endl;
            return 1;
        }

        
        char inputSystem;
        int inputGpsweek;
        double inputSOW;
        int inputPrn;
        try{
            inputSystem   = argv[1][0];
            inputGpsweek  = std::stoi(argv[2]);
            inputSOW      = std::strtod(argv[3], nullptr);
            inputPrn      = std::stoi(argv[4]);
        }catch(const std::exception& e){
            std::cout << "参数解析出错: " << e.what() << "\nplease input:\n"
                      << "e.g. spp.exe    G     2443   86000   1" << std::endl;
            return 1;
        }

        double tk;
        const navRecord* closet_ptr = selectClosestRecord(inputSystem,inputGpsweek,inputSOW,inputPrn,navinfo.navDataRecords,tk);
        if(closet_ptr == nullptr){
            std::cout << "no available record: system '" << inputSystem
                      << "', PRN " << inputPrn << std::endl;
            return 1;
        }
        std::string s(20,'*');
        std::cout<<"\n\n"<<s<<"\n";

        std::cout<<closet_ptr->system;
        std::cout << std::setw(2)<<std::setfill('0') << closet_ptr->PRN;
        std::cout << std::setfill(' ');   // 恢复默认填充,否则后面 setw 全补 0;
        std::cout << std::setw(8) << closet_ptr->Ttoc.gpsweek;
        std::cout << std::setw(8) << closet_ptr->Ttoc.seconds;
        std::cout << std::setw(19) << std::right << closet_ptr->a0;
        std::cout << std::setw(19) << std::right << closet_ptr->a1;
        std::cout << std::setw(19) << std::right << closet_ptr->a2;

        std::cout<< "\n";
        std::cout << std::setw(23) << std::right << closet_ptr->IODE;
        std::cout << std::setw(19) << std::right << closet_ptr->crs;
        std::cout << std::setw(19) << std::right << closet_ptr->deltan;
        std::cout << std::setw(19) << std::right << closet_ptr->M0;

        std::cout<< "\n";
        std::cout << std::setw(23) << std::right << closet_ptr->cuc;
        std::cout << std::setw(19) << std::right << closet_ptr->e;
        std::cout << std::setw(19) << std::right << closet_ptr->cus;
        std::cout << std::setw(19) << std::right << closet_ptr->sqrta;

        std::cout<< "\n";
        std::cout << std::setw(23) << std::right << closet_ptr->toe;
        std::cout << std::setw(19) << std::right << closet_ptr->cic;
        std::cout << std::setw(19) << std::right << closet_ptr->OMEGA0;
        std::cout << std::setw(19) << std::right << closet_ptr->cis;

        std::cout<< "\n";
        std::cout << std::setw(23) << std::right << closet_ptr->i0;
        std::cout << std::setw(19) << std::right << closet_ptr->crc;
        std::cout << std::setw(19) << std::right << closet_ptr->omega;
        std::cout << std::setw(19) << std::right << closet_ptr->OMEGADOT;

        std::cout<<"\n"<<s<<"\n\n";

        SatState currSatinfo = calNavSatState(inputSystem,inputGpsweek,inputSOW,inputPrn,navinfo.navDataRecords);
        std::cout<<"\n\n"<<s<<"\n";
        std::cout << "Sat Position : ["
             <<currSatinfo.position[0]<<" "
             <<currSatinfo.position[1]<<" "
             <<currSatinfo.position[2]<<" ]\n";
        
        std::cout << "Sat Velocity : ["
        <<currSatinfo.velocity[0]<<" "
        <<currSatinfo.velocity[1]<<" "
        <<currSatinfo.velocity[2]<<" ]\n";

        std::cout<<"Clock: " << currSatinfo.clock<<"\n";
        std::cout<<"Relativity: " << currSatinfo.relativity<<"\n";
    }else{
        std::cout << "无法打开导航文件: " << filepath << std::endl;
        return 1;
    }*/
    
    // 读取观测文件
    /*std::string filepath = "E:/SPP_PPT/SPP_project/datas/WUH200CHN_R_20263220000_01D_30S_MO.rnx";
    std::ifstream is_file(filepath);

    if(is_file.is_open()){
        try{
            obsRecordEntry obsfile = readRinexObs(is_file);
            std::cout << "obs time scale: " << obsfile.header.refTimeSystem << "\n";
            std::cout << "epochs read: " << obsfile.obsDataRecords.size() << "\n";

            if(obsfile.obsDataRecords.empty()){
                std::cout << "no epoch found in obs file!" << std::endl;
                return 1;
            }
            obsRecord firstEpoch = obsfile.obsDataRecords[0];   // 修复解析后,[0] 就是真正的第一个历元;
            std::cout << "first epoch: week " << firstEpoch.obstime.gpsweek
                      << ", sow " << firstEpoch.obstime.seconds
                      << ", sats: " << firstEpoch.numSatellites << std::endl;
            if(firstEpoch.satList.empty()){
                std::cout << "no satellite record in first epoch!" << std::endl;
                return 1;
            }
            // 按该卫星自己的系统查观测类型表(第一颗可能是 BDS 的 C01,不一定是 G);
            sysObsInfo obsvalue;
            auto it = obsfile.header.sysObs.find(firstEpoch.satList[1].system);
            if(it!= obsfile.header.sysObs.end()){
                obsvalue = it->second;
            }
        
            // 在该卫星有值的观测类型里找第一个打印(obsValue 是 map,缺测的类型没有键,直接 .value() 会抛异常);
            std::string shownType;
            double shownValue = 0.0;
            for(const auto &t : obsvalue.obsTypes){
                auto iv = firstEpoch.satList[5].obsValue.find(t);
                if(iv != firstEpoch.satList[5].obsValue.end() && iv->second.has_value()){
                    shownType = t;
                    shownValue = iv->second.value();
                    break;
                }
            }
            if(shownType.empty()){
                std::cout << "PRN: " << firstEpoch.satList[5].system << firstEpoch.satList[5].prn
                          << " (all obs missing)" << std::endl;
            }else{
                std::cout << "PRN: " << firstEpoch.satList[5].system << firstEpoch.satList[5].prn
                          << ", " << shownType << " : " << shownValue << std::endl;
            }
        }catch(const std::exception& e){
            std::cout << "读取观测文件出错: " << e.what() << std::endl;
            return 1;
        }
    }else{
        std::cout << "\n" << filepath + "can't be open normally!\n";
        return 1;
    }*/


    // spp解算
    std::string brdcfilepath = "E:/SPP_PPT/SPP_project/datas/BRDC00IGS_R_20263220000_01D_MN.rnx";
    std::string obsfilepath = "E:/SPP_PPT/SPP_project/datas/WUH200CHN_R_20263220000_01D_30S_MO.rnx";
    // 读取文件
    std::ifstream brdc_fs(brdcfilepath);
    std::ifstream obs_fs(obsfilepath);

    // 定位解算结果保存路径
    std::string solfilepath = "E:/SPP_PPT/SPP_project/datas/sol2026322.txt";
    std::ofstream sol_fs(solfilepath);

    if(!brdc_fs.is_open() && !obs_fs.is_open() && !sol_fs.is_open()){
        std::cout << "Nav/Obs/sol File can't be opened normally!\n";
        return 1;
    }
    navRecordEntry navEntry;
    obsRecordEntry obsEntry;
    std::vector<solutionRes> res;

    navEntry = readRinexNav(brdc_fs);
    obsEntry = readRinexObs(obs_fs);

    res = ComputeSolution(obsEntry, navEntry,{"C1C"},10);
    printSolResList(sol_fs,res);

    if(brdc_fs.is_open()) brdc_fs.close();
    if(obs_fs.is_open()) obs_fs.close();
    if(sol_fs.is_open()) sol_fs.close();
    return 0;            
}   