#ifndef READ_NAV_HPP
#define READ_NAV_HPP

#include<iostream>
#include<string>
#include<vector>
#include<fstream>
#include<array>
#include "reader_tool.hpp"
#include "timeConvert.hpp"


using array_4 = std::array<double,4>;

// broadcast file header structure
struct navHeader{

    double version;             // file version;
    char fileType;              // filetype N: GNSS NAV DATA
    char system;                // system combination

    std::array<double,3> gal;   //Galileo ionospheric correction

    array_4 gpsA;               //GPS ionospheric correction
    array_4 gpsB;               //GPS ionospheric correction
            
    array_4 bdsA;               //BDS ionospheric correction
    array_4 bdsB;               //BDS ionospheric correction
            
    array_4 qzsA;               //QZSS ionospheric correction
    array_4 qzsB;               //QZSS ionospheric correction

    array_4 GPUT;               //TIME SYSTEM CORR
    array_4 GLUT;               //TIME SYSTEM CORR
    array_4 GAUT;               //TIME SYSTEM CORR
    array_4 GAGP;               //TIME SYSTEM CORR
    array_4 BDUT;               //TIME SYSTEM CORR
    array_4 QZUT;               //TIME SYSTEM CORR

    // LEAP SECONDS
    int leapSeconds;
};

// broadcast file datas structure
struct navRecord {

    GPST	Ttoc;			// TOC(已统一换算成 GPST 的周+周内秒;原记录是各系统自己的时标,见 CalSys2GPST)
    char system;
    int    PRN;
    double a0, a1, a2;    	                // First block row
    int    IODE;                            // Second block row
    double crs, deltan, M0; 
    double cuc, e, cus, sqrta;    	        // Third block row
    double toe, cic, OMEGA0, cis;    	// Fourth block row
    double i0, crc, omega, OMEGADOT;				// Fifth block row
    double IDOT;									// Sixth block row
    int	   codesOnL2, GPSweek, L2Pdataflag;		// 星历周是系统时标下的周:GPS 为 GPST 周,BDS 为 BDT 周(=GPST 周-1356);
    double SVaccuracy;								// Seventh block row (5th for GLONASS since RINEX 3.05)
    int	   SVhealth;	
    std::array<double, 2> TGD{};
    int	   IODC;	
    double transTime;
    double fitInterval;								// Eight block row
};

// navigation File content
struct navRecordEntry {
    navHeader header;
    std::vector<navRecord> navDataRecords;
};

std::vector<double> arry2vector(array_4 arr);
void readNavHeader(std::ifstream& is_file,navRecordEntry& recordEntry);
void readNav_DataRecord(std::ifstream& is_file,navRecordEntry& recordEntry);
bool readNav_firstlineRecord(std::string line,navRecordEntry& recordEntry);
navRecordEntry readRinexNav(std::ifstream& is_file);

#endif