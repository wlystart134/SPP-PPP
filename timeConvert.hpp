#ifndef TIME_CONVERT_HPP
#define TIME_CONVERT_HPP

#include<iostream>
#include<string>
#include<ctime>
#include<cmath>

// Time handling structure
typedef struct {
	int			year;   // 年份
	int		    doy;    // 年积日
    double      sod;    // 一天内的秒数
} TTime;
typedef struct {
	int			gpsweek;    // GPS周
	int         dow;       // 周中天数
    double      seconds;    // 周内秒数
} GPST;
typedef struct{
    int year;
    int month;
    int day;
    int hour;
    int minute;
    double sec;
}UTCtime;


// Time handling
int Normalize_Year(int year);
bool Is_leapyear(int year);
// 纯日历换算(与时间系统无关,不含闰秒改正):年月日时分秒 -> MJD;
double Cal2MJD(int year,int month,int day,int hour,int min,double sec);
double UTC2MJD(int year,int month,int day,int hour,int min,double sec);   // 兼容旧接口,内部就是 Cal2MJD;
// 把"某个时间系统下的年月日时分秒"统一换算成 GPST(周+周内秒);
GPST CalSys2GPST(const std::string& timeSystem,int year,int month,int day,int hour,int min,double sec);
UTCtime MJD2UTC(double mjd);
GPST MJD2GPST(double mjd);
double GPST2MJD(const GPST gpst);
TTime UTC2TTime(const UTCtime utc);
UTCtime TTime2UTC(const TTime tt);
TTime MJD2TTime(double mjd);
double TTime2MJD(const TTime tt);

#endif


                   