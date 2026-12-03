#include<iostream>
#include<cmath>
#include<map>
#include<stdexcept>

#include "cal_sat_pos_nav.hpp"
#include "constantvalue.hpp"

/*****************************************************************************
 * Name        : selectClosestRecord
 * Description : choose the closest nav record to current time;
 * Parameters  :
 * Name                                  |Da|Unit|Description
 * char line                              I  N/A  sysytem to choose
 * int  currGpsWeek                       I  N/A  the gpsweek at current time
 * double currGpsSec                      I  N/A  the gpsweek'seconds at current time
 * int prn                                I  N/A  the satllite prn to choose
 * const std::vector<navRecord>& records  I  N/A  the nav data records
 * double& tk                             I  N/A  the absolute time difference
 * Returned value (const navRecord*)      O  N/A  Return the closest record
 *                            
 *****************************************************************************/
const navRecord* selectClosestRecord(char system, int currGpsWeek, double currGpsSec,
    int prn,const std::vector<navRecord>& records,double& tk){
    const navRecord* bestRecord = nullptr;

    double bestDt = 1e8;    // 初始化最近时间差
    for(const auto& record : records){
        if(record.SVhealth!=0) continue;        // 当前卫星不可用
        if(record.system!=system || record.PRN!=prn) continue;

        double tdiff = (currGpsWeek-record.Ttoc.gpsweek)*86400.0 +
                (currGpsSec-record.Ttoc.seconds);

        if(std::abs(bestDt) > std::abs(tdiff)){
            bestDt = tdiff;         // 更新最近时间差;
            bestRecord = &record;   // 当前最近的参考历元数据;
        }
    }

    tk = bestDt;    // 循环结束后输出最小时间差;
    return bestRecord;
}

/*****************************************************************************
 * Name        : calNavSatState
 * Description : calculate the satellite state(XYZ posiyion, XYZ velocity, clock, relativity);
 * Parameters  :
 * Name                                  |Da|Unit|Description
 * char system                            I  N/A  sysytem to choose
 * int  currGpsWeek                       I  N/A  the gpsweek at current time
 * double currGpsSec                      I  N/A  the gpsweek'seconds at current time
 * int prn                                I  N/A  the satllite prn to choose
 * const std::vector<navRecord>& records  I  N/A  the nav data records
 * Returned value (SatState)              O  N/A  Return the satellite state
 *                                        0 -> X, 1 -> Y, 2 -> Z
 *****************************************************************************/
SatState calNavSatState(int currGpsWeek, double currGpsSec,const navRecord* recordPtr){
    SatState currState;
    currState.gpsWeek = currGpsWeek;
    currState.sow = currGpsSec;
    double tk;   // 相对 TOC,用于钟差;
    if(recordPtr==nullptr){
        // 没有找合适的历元计算卫星状态值
        return SatState{'#',0,currGpsWeek,currGpsSec,{9999.0, 9999.0, 9999.0},{9999.0, 9999.0, 9999.0},9999.0,0,0};
    }

    currState.system = recordPtr->system;
    currState.prn = recordPtr->PRN;
    // 轨道参数以 toe(M0 的参考历元)为基准,钟差参数以 Ttoc 为基准,两者要分开;
    double t_abs = currGpsWeek*604800.0 + currGpsSec; 
    double tkOrb = t_abs - (recordPtr->Ttoc.gpsweek*604800.0 + recordPtr->toe); // 相对 toe,用于轨道;
    // 按 ICD 规则做 ±半周回绕,避免跨周界时 tk 出现 ±604800s 的跳变;
    if(tkOrb > 302400.0) tkOrb -= 604800.0;
    else if(tkOrb < -302400.0) tkOrb += 604800.0;
    tk = t_abs - (recordPtr->Ttoc.gpsweek * 604800.0  + recordPtr->Ttoc.seconds);
    
    // 针对GPS的地球框架参数
    const double mu = 3.986005e+14;  		// WGS-84 万有引力常数G与地球总质量M的乘积 (m3/s2)
    const double om_e = 7.2921151467e-5;  	// WGS-84 地球自转速率 (rad/s)

    // 1 计算卫星运动的平均角速度n
    double n0 = std::sqrt(mu)/pow(recordPtr->sqrta,3);  // 参考历元下的平均角速度
    double n = n0+recordPtr->deltan;                    // 角速度摄动改正
 
    // 2 计算观测瞬间卫星的平近点角M
    double M = recordPtr->M0 + n*tkOrb;   // M0 是 toe 时刻的平近点角,时间差要用相对 toe 的 tkOrb;
 
    // 3 计算偏近点角
    // 采用牛顿迭代求解
    int max_iter = 1000;         // 最大迭代次数
    double tol = 1e-18;          // 收敛精度
    double E = M;                // 设定偏近点初始值
    for(int i=0;i<max_iter;i++){
        double f = E - M - recordPtr->e * std::sin(E);     // f(E) = E - M - e*sinE
        double f_prime = 1 - recordPtr->e * std::cos(E);   // 导数f’(E) = 1 - e*cosE
        double delta = f / f_prime;                        // 迭代修正量
        E -= delta;                                        // 更新E
        // 检查收敛
        if(std::abs(delta) < tol) break;
    }

    double E_deviration = n / (1 - recordPtr->e * std::cos(E)); // 对时间求导
 
    // 4 计算真近点角f
    double f = std::atan2(std::sqrt(1-recordPtr->e*recordPtr->e)*std::sin(E), std::cos(E)-recordPtr->e);
    if(f<0){
        f += 2*constantvalue::physical::Pi;
    }
    if(f>2*constantvalue::physical::Pi){
        f -= 2*constantvalue::physical::Pi;
    }
    // 真近点角随时间变化率: df/dt = dE/dt*sqrt(1-e^2)/(1-e*cosE);
    double f_derivation = E_deviration * std::sqrt(1.0-recordPtr->e*recordPtr->e)
                            / (1.0 - recordPtr->e*std::cos(E));
 
    // 5 计算升交角距u
    double u0 = recordPtr->omega + f;
 
    // 6 计算摄动改正项
    // 计算三个改正项
    double delta_u = recordPtr->cuc*std::cos(2 * u0) + recordPtr->cus*std::sin(2 * u0); //升交角距改正量
    double delta_r = recordPtr->crc*std::cos(2 * u0) + recordPtr->crs*std::sin(2 * u0); // 轨道半长轴改正量
    double delta_i = recordPtr->cic*std::cos(2 * u0) + recordPtr->cis*std::sin(2 * u0); // 轨道倾角改正量
    // 进行摄动改正
    double u = u0+delta_u;                                                               // 升交角距
    double r = recordPtr->sqrta*recordPtr->sqrta*(1-recordPtr->e*std::cos(E))+delta_r;   // 卫星矢径
    double i = recordPtr->i0 + delta_i + recordPtr->IDOT*tkOrb;                          // 轨道倾角

    // 各项变化率
    double u_deviration = f_derivation * (1 - 2 * recordPtr->cuc*std::sin(2 * u0) + 2 * recordPtr->cus*std::cos(2 * u0));
    
    double r_deviration = E_deviration * recordPtr->sqrta * recordPtr->sqrta * recordPtr->e * std::sin(E) +
                         2 * u_deviration * ( -1 * recordPtr->crc*std::sin(2 * u0) + recordPtr->crs*std::cos(2 * u0));
    
    double i_deviration = 2 * u_deviration * ( -1 * recordPtr->cic*std::sin(2 * u0) + recordPtr->cis*std::cos(2 * u0)) + recordPtr->IDOT;

                                                       
    // 7 计算卫星在轨道面坐标系中的位置
    double x = r * std::cos(u);         // X position
    double y = r * std::sin(u);        // Y position
    // 轨道面内速度: vx = dr/dt*cos(u) - r*sin(u)*du/dt;  vy = dr/dt*sin(u) + r*cos(u)*du/dt;
    double xDot = r_deviration * std::cos(u) - r * std::sin(u) * u_deviration;
    double yDot = r_deviration * std::sin(u) + r * std::cos(u) * u_deviration;

    // 8 计算观测瞬间升交点的经度L
    double L = recordPtr->OMEGA0+(recordPtr->OMEGADOT-om_e)*tkOrb - om_e*recordPtr->toe;
    double LDot = recordPtr->OMEGADOT-om_e;
 
    // 9 计算卫星在瞬时地球坐标系中的位置
    currState.position.x = x * std::cos(L) - y * std::cos(i) * std::sin(L);   // X position
    currState.position.y = x * std::sin(L) + y * std::cos(i) * std::cos(L);   // Y position
    currState.position.z = y * std::sin(i);                                   // Z position
 
    // 10 计算卫星的速度（用数值方法计算）
    currState.velocity[0] = xDot*std::cos(L) - x*std::sin(L)*LDot - yDot*std::cos(i) * std::sin(L) +
                            y*std::sin(i)*i_deviration*std::sin(L) - y*std::cos(i)*std::cos(L)*LDot;

    currState.velocity[1] = xDot*std::sin(L) + x*std::cos(L)*LDot + yDot*std::cos(i)*std::cos(L) - 
                            y*std::sin(i)*i_deviration*std::cos(L) - y*std::cos(i) *std::sin(L)*LDot;

    currState.velocity[2] = yDot*std::sin(i) + y*std::cos(i)*i_deviration;

    // 修正由于地球自转对于卫星运动速度的影响(ECEF坐标系下)
    currState.velocity[0] -= om_e * currState.position.y;
    currState.velocity[1] += om_e * currState.position.x;

    // 计算钟差
    currState.clock = recordPtr->a0 + recordPtr->a1 * tk + recordPtr->a2 * tk * tk;

    // 计算相对论改正,单位:m
    double relativityF = -2 * std::sqrt(mu) / (constantvalue::physical::SpeedOfLight);
    currState.relativity = relativityF * recordPtr->e * recordPtr->sqrta * std::sin(E);

    return currState;
}

/*****************************************************************************
 * Name        : calNavSatState
 * Description : calculate the satellite state(XYZ posiyion, XYZ velocity, clock, relativity);
 * Parameters  :
 * Name                                  |Da|Unit|Description
 * char system                            I  N/A  sysytem to choose
 * int  currGpsWeek                       I  N/A  the gpsweek at current time
 * double currGpsSec                      I  N/A  the gpsweek'seconds at current time
 * int prn                                I  N/A  the satllite prn to choose
 * const std::vector<navRecord>& records  I  N/A  the nav data records
 * Returned value (SatState)              O  N/A  Return the satellite state
 *                                        0 -> X, 1 -> Y, 2 -> Z
 *****************************************************************************/
SatState calNearestNavSatState(char system, int currGpsWeek, double currGpsSec, int prn,
                                     const std::vector<navRecord>& records){
    SatState currState;
    currState.gpsWeek = currGpsWeek;
    currState.sow = currGpsSec;
    double tk;   // 相对 TOC,用于钟差;
    const navRecord* recordPtr = selectClosestRecord(system, currGpsWeek, currGpsSec, prn,records,tk);
    if(recordPtr==nullptr){
        // 没有找合适的历元计算卫星状态值
        return SatState{'#',0,currGpsWeek,currGpsSec,{9999.0, 9999.0, 9999.0},{9999.0, 9999.0, 9999.0},9999.0,0};
    }

    currState = calNavSatState(currGpsWeek, currGpsSec, recordPtr);

    return currState;
}

/*****************************************************************************
 * Name        : BRDC2SP3
 * Description : 把广播星历导航数据转换成 SP3 风格的卫星状态列表;
 * 
 * Name                           |Da|Unit|Description
 * navRecordEntry &navEntry        I  N/A  导航星历数据(记录的 TOC 已统一换算到 GPST)
 * double sampling                 I  s    采样间隔,必须大于 0
 * Returned value                  O  N/A  卫星状态列表
 *
 *****************************************************************************/
std::vector<SatState> BRDC2SP3(navRecordEntry &navEntry,double sampling){
    if(sampling <= 0){
        throw std::invalid_argument("BRDC2SP3: sampling must be positive!");
    }

    std::vector<SatState> satStateList;
    const std::vector<navRecord> &records = navEntry.navDataRecords;
    if(records.empty()){
        return satStateList;    // 没有星历记录,返回空列表;
    }

    // 1 确定采样日:统计每条记录 TOC 所在的"天",取记录数最多的那一天(众数日);
    std::map<long long,int> dayCount;
    for(const auto &rec : records){
        long long dayIdx = static_cast<long long>(
            std::floor((rec.Ttoc.gpsweek*604800.0 + rec.Ttoc.seconds)/86400.0));
        dayCount[dayIdx]++;
    }
    long long bestDay = 0;
    int bestCnt = -1;
    for(const auto &dc : dayCount){
        if(dc.second > bestCnt){
            bestCnt = dc.second;
            bestDay = dc.first;
        }
    }
    double dayStartAbs = bestDay*86400.0;   // 采样日 0 时(GPST 绝对秒);

    // 2 按(系统,PRN)给记录分组:每个采样历元只在本卫星的记录里找最近 TOC,
    //   避免对全部记录做全表扫描(全天采样时历元数 x 卫星数很大);
    std::map<std::pair<char,int>, std::vector<navRecord>> satRecords;
    for(const auto &rec : records){
        satRecords[{rec.system, rec.PRN}].push_back(rec);
    }

    // 3 历元优先逐历元、逐卫星计算状态(与 SP3 文件的排列一致);
    int numEpochs = static_cast<int>(86400.0/sampling);   // 0h~24h 含首端点;
    for(int k=0;k<numEpochs;k++){
        double tAbs = dayStartAbs + k*sampling;
        int week = static_cast<int>(tAbs/604800.0);           // 最后的 24h 历元可能跨到下一周,这里统一换算;
        double sow = tAbs - week*604800.0;

        for(auto &sat : satRecords){
            char sys = sat.first.first;
            int prn = sat.first.second;
            double tk;    // 相对最近 TOC 的有符号时间差;
            const navRecord* recordPtr = selectClosestRecord(sys, week, sow, prn, sat.second, tk);
            if(recordPtr == nullptr){
                continue;   // 该卫星在这个历元附近没有可用星历,跳过;
            }
            SatState state = calNavSatState(week, sow, recordPtr);
            // 时效检查:离最近 TOC 超过 1.5h 的状态标记为不可用,供下游解算筛除;
            state.usable = (std::abs(tk) <= 5400.0) ? 1 : 0;
            satStateList.push_back(state);
        }
    }

    return satStateList;
}

