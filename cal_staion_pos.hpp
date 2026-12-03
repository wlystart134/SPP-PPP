#ifndef CAL_STATION_POS_HPP
#define CAL_STATION_POS_HPP

#include<iostream>
#include<vector>
#include<unordered_map>
#include "timeConvert.hpp"
#include "coordinateConvert.hpp"
#include "read_obs.hpp"
#include "cal_sat_pos_nav.hpp"

// 定位解算结果
struct solutionRes {
    GPST gpst;
    XYZ soluteXYZ;
    BLH soluteBLH;
    NEU solutionNEU;

    int numSatInclude;  // 参与解算的卫星数
    int flag = 0;       // 解的状态标志；0->正常 1->卫星数不够
                        //          2->无法收敛 3->法方程非正定,解算异常
    double sigma0;      // 后验单位权中误差
    std::array<double,3> sigmaNEU;
    
    double dtR;         // 接收机钟差(m)
    double hdop;        // 水平精度衰减因子
    double vdop;        // 垂直精度衰减因子
    double tdop;        // 时间精度衰减因子
    double pdop;        // 三维精度衰减因子
    double gdop;        // 几何精度衰减因子

    double ZTD;         // 天顶对流层延迟
};
// 计算卫地距
double distRec2Sat(XYZ recposXYZ, XYZ satposXYZ);
// 计算单位视线向量
XYZ LineOfSightVector(XYZ recposXYZ, XYZ satposXYZ);
// 高度角定权
double MeasurementWeights(double elev, double elevMask = 10);  
// 矩阵转置
std::vector<std::vector<double>> matrixT(std::vector<std::vector<double>> &matrix);
// 矩阵相乘工具
// 正定矩阵的求逆
void positiveDefiniteMatrix_inv(std::vector<std::vector<double>> &A,std::vector<std::vector<double>> &A_inv);
// cholesky方法分解正定矩阵，求解下三角矩阵L
void choleshky_solveL(std::vector<std::vector<double>> &A, std::vector<std::vector<double>> &L);
// AX=b,A为正定矩阵,求解X
void choleshky_solveRes(std::vector<std::vector<double>> &A, std::vector<double> &b, std::vector<double> &unkonwn);
// 矢量相乘
double mVectorVector(std::vector<double>,std::vector<double>);  // 向量相乘
// 矩阵和对角矩阵相乘
void multiMatrixdiagMatrix(std::vector<std::vector<double>> &H, std::vector<double> &weights,std::vector<std::vector<double>> &HW);
// 矩阵与向量相乘
void multiMatrixVector(std::vector<std::vector<double>> &H, std::vector<double> &weights,std::vector<double> &res);
// 矩阵相乘
void mxy(std::vector<std::vector<double>> &matrixX, std::vector<std::vector<double>> &matrixY, std::vector<std::vector<double>> &matrixXY);
                                  
// 最小二乘解算
std::vector<std::vector<double>> MeasurementEquationSolution(std::vector<double> &y, std::vector<std::vector<double>> &design, std::vector<double> &unknown,std::vector<double> weights);
// 精度评估
std::unordered_map<std::string,double> calculateDOP(std::vector<std::vector<double>> &A,std::vector<std::vector<double>> &design,
    std::vector<double> &prefit, std::vector<double> &unknown, std::vector<double> weights);
// 计算单个历元的站坐标
solutionRes singleComputeSolution_Lstq(obsHeader obsheader, obsRecord &epoch, navRecordEntry navEntry,
                                        std::vector<std::string> freqlists={"C1C"},double elevMask=10);
// 解算所有历元的站坐标
std::vector<solutionRes> ComputeSolution(obsRecordEntry obsEntry, navRecordEntry navEntry,
        std::vector<std::string> freqlists={"C1C"},double elevMask=10);
#endif