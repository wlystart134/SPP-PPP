#include<iostream>
#include<cmath>
#include<ctime>
#include "timeConvert.hpp"


/*****************************************************************************
 * Name        : Normalize_Year
 * Description : Get the year (Length is four);
 *               e.g. 12->2012,89->1989;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * int year                        I  N/A  Date
 * Returned value (int)            O  N/A  Year
 *****************************************************************************/
int Normalize_Year(int year) {
    if (year<80)    return year+2000;
    if (year>=80 && year < 100) return year+1900;
    return year;
}

/*****************************************************************************
 * Name        : Is_leapyear
 * Description : judge if the year is a leap year;
 * 
 * Parameters  :
 * Name                           |Da|Unit|Description
 * int year                        I  N/A  Year
 * Returned value (bool)           O  N/A  bool
 *****************************************************************************/
bool Is_leapyear(int year){
    if (year<0)
    {
        throw std::out_of_range("year must be positive!");
    }
    bool value = false;
    if(((year%4==0)&&(year%100!=0)) || year%400==0){
        value = true;
    }

    return value;
}

/*****************************************************************************
 * Name        : Cal2MJD
 * Description : 纯日历换算:把 年 月 日 时 分 秒 换算成 MJD,与时间系统无关(不含闰秒改正);
 *               注意:RINEX 里各系统历元的"年月日时分秒"并不是 UTC,要换算成周+周内秒请用 CalSys2GPST;
 * Parameters  : 同 UTC2MJD
 * Returned value (double)         O  N/A  days in Modified Julian Date
 *****************************************************************************/
double Cal2MJD(int year,int month,int day,int hour,int min,double sec){
    return UTC2MJD(year, month, day, hour, min, sec);
}

/*****************************************************************************
 * Name        : UTC2MJD
 * Description : convert the UTC to the MJD(JD=2400000.5);
 *               注意:名字虽带 UTC,实际是纯日历换算(无闰秒改正),语义上请用 Cal2MJD;
 *               the start time of JD is on Jan,1st,4713 BC; 
 *               the start time of MJD is on Nov,17st,1858;
 * Parameters  :
 * Name                           |Da|Unit|Description
 * int year                        I  N/A  Year
 * int month                       I  N/A  Month
 * int day                         I  N/A  Day
 * int hour                        I  N/A  hour of a day
 * int min                         I  N/A  minute of a day
 * double sec                      I  N/A  seconds of a day
 * Returned value (double)         O  N/A  days in Modified Julian Date
 *****************************************************************************/
double UTC2MJD(int year,int month,int day,int hour,int min,double sec){
    int y = Normalize_Year(year);
    int m = month;
    if(m<=2){
        y -= 1;
        m += 12;
    }
    
    return int(365.25*y) + int(30.6001*(m+1)) + day 
            + (hour + min/60.0 + sec/60.0/60.0)/24.0 
            + 1720981.5
            - 2400000.5;
}

/*****************************************************************************
 * Name        : MJD2UTC
 * Description : Get the UTC form MJD;
 *               
 * Parameters  :
 * Name                           |Da|Unit|Description
 * double mjd                      I  N/A  Modified Julian Date
 * Returned value (UTCtime)        O  N/A  YY/MM/DD/HH/mm/ss
 *****************************************************************************/
UTCtime MJD2UTC(double mjd){
    // 初始化UTC时间 
    UTCtime utc;
    double jd = mjd + 2400000.5;        // 转成儒略日
    int a = int(jd+0.5);                // 从中午12点转到午夜0点
    int b = a + 1537;                   // 起点偏移，方便转换
    int c = int((b-122.1)/365.25);      // 求得总年数
    int d = int(c*365.25);              // 求得总年数对应的总天数
    int e = int((b-d)/30.6001);         // 总月数

    double Day =  b-d-int(e*30.6001)+(jd+0.5-a);       // 天，包含时分秒

    utc.day = std::trunc(Day);                         // 整天数
    utc.hour = std::trunc((Day-utc.day)*24.0);         // 整小时
    double fracTotal = (Day-utc.day)*86400-utc.hour*3600;
    utc.minute = std::trunc(fracTotal/60);             // 整分钟
    utc.sec = fracTotal - utc.minute*60;               // 秒数
    
    utc.month = e-1-12*int((e/14));                    // 当前月份
    utc.year = c-4715-int((7+utc.month)/10);           // 当前年份

    return utc;
}

/*****************************************************************************
 * Name        : MJD2GPST
 * Description : Get the GPST form MJD;
 *               The GPST starts on 1/6/1980;(MJD=44244)
 *               gps week,day of week;seconds of a week
 * Parameters  :
 * Name                           |Da|Unit|Description
 * double mjd                      I  N/A  Modified Julian Date
 * Returned value (GPStime)        O  N/A  time of struct GPST
 *****************************************************************************/
GPST MJD2GPST(double mjd){
    GPST gpst;
    gpst.gpsweek = std::trunc((mjd - 44244)/7);     // GPS周
    gpst.dow = std::trunc(mjd - 44244 - gpst.gpsweek*7);   // 周中第几天
    gpst.seconds = (mjd-44244 - gpst.gpsweek*7)*86400;   // 周内秒数

    return gpst;
}

/*****************************************************************************
 * Name        : GPST2MJD
 * Description : Get the MJD form GPST;
 *               The GPST starts on 1/6/1980;(MJD=44244)
 * Parameters  :
 * Name                           |Da|Unit|Description
 * const GPST gpst                 I  N/A  time of struct GPST
 * Returned value (double)        O  N/A  Modified Julian Date
 *****************************************************************************/
double GPST2MJD(const GPST gpst){
    double mjd;
    mjd = gpst.gpsweek*7 + 44244 +gpst.seconds/86400;

    return mjd;
}

/*****************************************************************************
 * Name        : CalSys2GPST
 * Description : 把"某个时间系统下的年月日时分秒"统一换算成 GPST(周+周内秒);
 *               GPST/BDT/GST 都是连续时间系统(没有闰秒),同一份"年月日时分秒"
 *               在不同系统下相差一个常数偏移,周编号也不同;
 *               RINEX 规定:导航记录的历元、观测文件的历元,都用所属系统自己的时标;
 * Parameters  :
 * const std::string& timeSystem   I  N/A  时间系统:导航记录用系统字母 G/C/R/E/Q/J/I,
 *                                         观测文件用 TIME OF FIRST OBS 的 GPS/GLO/GAL/BDS/Pure
 * 其余参数同 UTC2MJD
 * Returned value (GPST)           O  N/A  统一换算到 GPST 的 周+周内秒
 *****************************************************************************/
GPST CalSys2GPST(const std::string& timeSystem,int year,int month,int day,int hour,int min,double sec){
    // 第 1 步:按同一张日历换算成 GPS 周框架的 周+周内秒
    // (GPS 周从 1980-01-06 起算,对任何日历日期都成立,这一步不含任何系统偏移);
    GPST t = MJD2GPST(Cal2MJD(year, month, day, hour, min, sec));

    // 第 2 步:加上该系统相对 GPST 的常数偏移(单位:s),周内秒超过一周要进到下一周;
    // 偏移依据(GPST=TAI-19,BDT=TAI-33,GPS-UTC=闰秒数):2017-01-01 起 TAI-UTC=37;
    double offset = 0.0;
    if(timeSystem=="GPS" || timeSystem=="G" || timeSystem=="Q" || timeSystem=="QZS"){
        offset = 0.0;       // GPS/QZSS 的历元本来就是 GPST;
    }else if(timeSystem=="C" || timeSystem=="BDS"){
        offset = 14.0;      // GPST = BDT + 14 s(GPST-UTC=18,BDT-UTC=4);另:BDT 周 = GPST 周 - 1356;
    }else if(timeSystem=="R" || timeSystem=="GLO"){
        offset = 18.0;      // GLONASS 历元是 UTC:GPST = UTC + 闰秒累计(2017-01-01 起 18 s);
    }else if(timeSystem=="E" || timeSystem=="GAL"){
        offset = 0.0;       // TODO: GST 与 GPST 只差一个小常数偏移,解析 Galileo 记录前先按 0 处理;
    }else{
        offset = 0.0;       // 未知时标(如 "Pure"),按 GPST 处理;
    }

    t.seconds += offset;
    if(t.seconds >= 604800.0){   // 一周 604800 s,越过周界要进周;
        t.seconds -= 604800.0;
        t.gpsweek += 1;
    }

    return t;
}


/*****************************************************************************
 * Name        : UTC2TTime
 * Description : Get the year,DOY,SOD form UTC;
 *               
 * Parameters  :
 * Name                           |Da|Unit|Description
 * const UTCtime utc              I  N/A  time of struct UTC
 * Returned value (TTime)         O  N/A  YY/DOY/SOD
 *****************************************************************************/
TTime UTC2TTime(const UTCtime utc){
    TTime tt;
    tt.year = utc.year;
    int pos=0;  // 表示非闰年；
    // The following array has the number of days for each month, for a normal year and for a leap year
    const int daysmonth[2][13]={{0,31,28,31,30,31,30,31,31,30,31,30,31},{0,31,29,31,30,31,30,31,31,30,31,30,31}};
    if (Is_leapyear(tt.year)){
        pos = 1;
    }

    // 计算年积日
    int doy=0;
    for(int i = 1;i<utc.month;i++){
        doy += daysmonth[pos][i];
    }
    doy += utc.day;
    tt.doy = doy;

    // 计算天内秒数
    tt.sod = utc.hour*3600.0 + utc.minute*60.0 + utc.sec;

    return tt;
}

/*****************************************************************************
 * Name        : TTime2UTC
 * Description : Get the UTC form year,DOY,SOD;
 *               
 * Parameters  :
 * Name                           |Da|Unit|Description
 * const UTCtime tt               I  N/A  TTime
 * Returned value (UTCtime)         O  N/A  utc time
 *****************************************************************************/
UTCtime TTime2UTC(const TTime tt){
    UTCtime utc;
    utc.year = tt.year;

    int pos=0;  // 表示非闰年；
    // The following array has the number of days for each month, for a normal year and for a leap year
    const int daysmonth[2][13]={{0,31,28,31,30,31,30,31,31,30,31,30,31},{0,31,29,31,30,31,30,31,31,30,31,30,31}};
    if (Is_leapyear(tt.year)){
        pos = 1;
    }

    int m=0;    //月份统计
    int totalDay = tt.doy;
    while(totalDay>daysmonth[pos][m+1]){
        m+=1;
        totalDay-=daysmonth[pos][m];
    }
    m+=1;
    utc.month = m;
    utc.day = totalDay;

    // 一天内的时间转换
    utc.hour = std::trunc(tt.sod/3600);
    utc.minute = std::trunc((tt.sod-utc.hour*3600)/60);
    utc.sec = tt.sod - int(tt.sod/60)*60;

    return utc;
}

/*****************************************************************************
 * Name        : MJD2TTime
 * Description : Get the TTime form MJD;
 *               
 * Parameters  :
 * Name                           |Da|Unit|Description
 * double mjd                       I  N/A  MJD
 * Returned value (TTime)           O  N/A  TTime
 *****************************************************************************/
TTime MJD2TTime(double mjd){
    TTime tt;
    UTCtime utc = MJD2UTC(mjd);

    tt = UTC2TTime(utc);
    return tt;
}

/*****************************************************************************
 * Name        : TTime2MJD
 * Description : Get the MJD form year,DOY,SOD;
 *               
 * Parameters  :
 * Name                           |Da|Unit|Description
 * const TTime tt                   I  N/A  TTime
 * Returned value (double)          O  N/A  MJD
 *****************************************************************************/
double TTime2MJD(const TTime tt){
    double tmp;

    tmp = int(365.25*(tt.year-1))+428+tt.doy;
    tmp = tmp + 1720981.5 + tt.sod/86400 - 2400000.5;

    return tmp;
}








