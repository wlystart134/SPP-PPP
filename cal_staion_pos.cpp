#include<iostream>
#include<cmath>
#include<vector>

#include "coordinateConvert.hpp"
#include "constantvalue.hpp"
#include "read_nav.hpp"
#include "cal_sat_pos_nav.hpp"
#include "cal_staion_pos.hpp"
#include "model.hpp"

/*****************************************************************************
 * Name        : distRec2Sat
 * Description : compute the distance from receiver to satellite ;
 *               计算卫地距
 * Parameters  :
 * Name                           |Da|Unit|Description
 * XYZ recposXYZ                   I  N/A  接收机坐标
 * XYZ satposXYZ                   I  N/A  卫星坐标
 * return value(double)            O  N/A  计算卫地距
 *
 *****************************************************************************/
double distRec2Sat(XYZ recposXYZ, XYZ satposXYZ){
    double dist, dx, dy, dz;

    dx = recposXYZ.x-satposXYZ.x;
    dy = recposXYZ.y-satposXYZ.y;
    dz = recposXYZ.z-satposXYZ.z;
    dist = dx*dx + dy*dy + dz*dz;   // 计算视距

    return std::sqrt(dist);
}

/*****************************************************************************
 * Name        : LineOfSightVector
 * Description : compute the line of sight vector from receiver to satellite ;
 *               计算单位视线向量
 * Parameters  :
 * Name                           |Da|Unit|Description
 * XYZ recposXYZ                   I  N/A  接收机坐标
 * XYZ satposXYZ                   I  N/A  卫星坐标
 * return value(XYZ)               O  N/A  单位视线向量
 *
 *****************************************************************************/
XYZ LineOfSightVector(XYZ recposXYZ, XYZ satposXYZ){
    double dist, dx, dy, dz;

    dx = satposXYZ.x - recposXYZ.x;
    dy = satposXYZ.y - recposXYZ.y;
    dz = satposXYZ.z - recposXYZ.z;
    dist = std::sqrt(dx*dx + dy*dy + dz*dz);   // 计算视距

    return XYZ{dx/dist, dy/dist, dz/dist};
}

/*****************************************************************************
 * Name        : MeasurementWeights
 * Description : 采用高度角对测量值进行定权
 *               
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * double elev                                    I  N/A  高度角
 * double elevMask = 10                           I  N/A  截止高度角
 * return value(double)                           O  N/A  测量值权重阵对角线元素
 *
 *****************************************************************************/
double MeasurementWeights(double elev, double elevMask){
    // 采用 RTKLIB 默认的定权方式 σ² = a² + (b/sinE)²:
    // 低高度角的多路径与大气残余误差按 1/sinE 放大,10° 处权重比 90° 低约 17 倍;
    double a = 0.3;      // 常数噪声项
    double b = 0.3;      // 高度角相关噪声项
    double sinE = std::sin(elev);

    double sigma2 = a*a + b*b/(sinE*sinE);

    return 1.0/sigma2;
}

/*****************************************************************************
 * Name        : matrixT
 * Description : 矩阵转置;
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * std::vector<std::vector<double>>               I  N/A  二维矩阵
 * return value(std::vector<std::vector<double>>) O  N/A  转置二维矩阵
 *
 *****************************************************************************/
std::vector<std::vector<double>> matrixT(std::vector<std::vector<double>> &matrix){
    std::vector<std::vector<double>> mT;
    int nrow,ncol;      // 行数和列数
    nrow = static_cast<int>(matrix.size());
    ncol = static_cast<int>(matrix[0].size());
    mT.resize(ncol,std::vector<double>(nrow));

    for(int i=0;i<nrow;i++){
        for(int j=0;j<ncol;j++){
            mT[j][i] = matrix[i][j];
        }
    }
    return mT;
}

/*****************************************************************************
 * Name        : multiMatrixdiagMatrix
 * Description : 矩阵与对角矩阵相乘;
 *               最小二乘计算站坐标
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * std::vector<std::vector<double>> &H            I  N/A  矩阵
 * std::vector<double> weights                    I  N/A  对角矩阵的对角元素
 * std::vector<std::vector<double>> &HW           O  N/A  结果矩阵
 *
 *****************************************************************************/
void multiMatrixdiagMatrix(std::vector<std::vector<double>> &H, std::vector<double> &weights,std::vector<std::vector<double>> &HW){
    int nrow, ncol,length;
    nrow = static_cast<int>(H.size());        // 行数
    ncol = static_cast<int>(H[0].size());     // 列数
    HW.resize(nrow,std::vector<double>(ncol));

    length = static_cast<int>(weights.size());

    if(ncol!=length){
        throw std::invalid_argument("multiMatrixdiagMatrix:矩阵与对角矩阵相乘维数不等");
    }

    for(int i=0;i<nrow;i++){
        for(int j=0;j<ncol;j++){
            HW[i][j] = H[i][j]*weights[j];
        }
    }
} 


/*****************************************************************************
 * Name        : mVectorVector
 * Description : 向量相乘;
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * std::vector<double> &matrixX      I  N/A  矩阵X
 * std::vector<std::vector<double>> &matrixY      I  N/A  矩阵Y
 * std::vector<double> weights                    I  N/A  对角矩阵的对角元素
 * std::vector<std::vector<double>> &HW           O  N/A  结果矩阵
 *
 *****************************************************************************/
 double mVectorVector(std::vector<double> vector1,std::vector<double> vector2){
    double res=0.0;

    int len1,len2;
    len1 = static_cast<int>(vector1.size());
    len2 = static_cast<int>(vector2.size());
    if(len1!=len2){
        throw std::invalid_argument("mVectorVector: the dim of two vectors is not complied!");
    }

    for(int i=0;i<len1;i++){
        res += vector1[i]*vector2[i];
    }
    return res;
}

/*****************************************************************************
 * Name        : mVectorVector
 * Description : 向量相乘;
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * std::vector<double> &matrixX      I  N/A  矩阵X
 * std::vector<std::vector<double>> &matrixY      I  N/A  矩阵Y
 * std::vector<double> weights                    I  N/A  对角矩阵的对角元素
 * std::vector<std::vector<double>> &HW           O  N/A  结果矩阵
 *
 *****************************************************************************/
void multiMatrixVector(std::vector<std::vector<double>> &H, std::vector<double> &weights,std::vector<double> &res){
    int ndim = static_cast<int>(H.size());
    int ncol = static_cast<int>(H[0].size());
    int length = static_cast<int>(weights.size());
    res.resize(ndim);
    if(ncol!=length){
        throw std::invalid_argument("multiMatrixVector: matrix can't multiply Vector, their columns are not same!");
    }
    
    for(int i=0;i<ndim;i++){
        res[i] = mVectorVector(H[i], weights);
    }
}

/*****************************************************************************
 * Name        : mxy
 * Description : 矩阵相乘;
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * std::vector<std::vector<double>> &matrixX      I  N/A  矩阵X
 * std::vector<std::vector<double>> &matrixY      I  N/A  矩阵Y
 * std::vector<double> weights                    I  N/A  对角矩阵的对角元素
 * std::vector<std::vector<double>> &HW           O  N/A  结果矩阵
 *
 *****************************************************************************/
void mxy(std::vector<std::vector<double>> &matrixX, std::vector<std::vector<double>> &matrixY, std::vector<std::vector<double>> &matrixXY){
    int nrowX,ncolX;      // X矩阵行列数
    int nrowY,ncolY;      // Y矩阵行列数

    nrowX = static_cast<int>(matrixX.size());
    ncolX = static_cast<int>(matrixX[0].size());
    nrowY = static_cast<int>(matrixY.size());
    ncolY = static_cast<int>(matrixY[0].size());

    matrixXY.resize(nrowX,std::vector<double>(ncolY));

    if(ncolX!=nrowY){
        throw std::invalid_argument("mxy: matrixX's ncol is not same with matrixY's nrow!");
    }
    std::vector<std::vector<double>> matrixYT = matrixT(matrixY);   // 对Y矩阵进行转置方便，后面矩阵相乘
    for(int i=0;i<nrowX;i++){
        for(int j=0;j<ncolY;j++){
            matrixXY[i][j] = mVectorVector(matrixX[i], matrixYT[j]);
        }
    }
}

/*****************************************************************************
 * Name        : cholesky_solveL
 * Description : cholesky分解正定矩阵，A=LLT，解算L（下三角形矩阵）
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * std::vector<std::vector<double>> &A            I  N/A  正定矩阵
 * std::vector<double> &b                         I  N/A  向量
 * array_4 unknown                                I  N/A  未知量
 *
 *****************************************************************************/
void choleshky_solveL(std::vector<std::vector<double>> &A, std::vector<std::vector<double>> &L){
    double value;
    int ndim = static_cast<int>(A.size());
    if (ndim == 0) return;
    
    L.assign(ndim, std::vector<double>(ndim, 0.0));
    
    for(int i = 0; i < ndim; i++){
        // 1. 计算 L 矩阵的对角元素
        value = A[i][i];
        for(int j = 0; j < i; j++){
            value -= L[i][j] * L[i][j];
        }
        
        if (value <= 0.0) {
            throw std::runtime_error("Matrix is not positive definite: pivot " + std::to_string(i)
                                     + " = " + std::to_string(value));
        }
        L[i][i] = std::sqrt(value);
        
        // 2. 计算 L 矩阵的当前列（第 i 列）下方的元素
        for(int k = i + 1; k < ndim; k++){
            value = A[k][i];
            for(int m = 0; m < i; m++){
                value -= L[k][m] * L[i][m];
            }
            L[k][i] = value / L[i][i];
        }
    }
}

/*****************************************************************************
 * Name        : choleshky_solveRes
 * Description : cholesky分解正定矩阵，A=LLT，解算L（下三角形矩阵）
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * std::vector<std::vector<double>> &A            I  N/A  正定矩阵
 * std::vector<double> &b                         I  N/A  向量
 * array_4 unknown                                I  N/A  未知量
 *
 *****************************************************************************/
void choleshky_solveRes(std::vector<std::vector<double>> &A, std::vector<double> &b, std::vector<double> &unknown){
    int ndim = static_cast<int>(A.size());
    unknown.resize(ndim);

    // 分解正定矩阵A，求解下三角矩阵L
    std::vector<std::vector<double>> L;
    choleshky_solveL(A,L);

    // LLTx = b; 令LTx = y;得到Ly = b;
    // 前向代换，求得y
    std::vector<double> y(ndim);
    double value;      // 中间值，方便计算
    for(int i=0;i<ndim;i++){
        value = b[i];
        for(int j=0;j<i;j++){
            value -= L[i][j]*y[j];
        }
        y[i] = value / L[i][i];
    }

    // 回带LTx = y;
    for(int k=ndim-1;k>=0;k--){
        value = y[k];
        for(int t=k+1;t<ndim;t++){
            value -= L[t][k]*unknown[t];
        }
        unknown[k] = value / L[k][k];
    }
}

/*****************************************************************************
 * Name        : positiveDefiniteMatrix_inv
 * Description : 正定矩阵求逆（cholesky方法求解）
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * std::vector<std::vector<double>> &A            I  N/A  正定矩阵
 * std::vector<std::vector<double>> &A_inv        I  N/A  正定矩阵的逆矩阵
 *
 *****************************************************************************/
void positiveDefiniteMatrix_inv(std::vector<std::vector<double>> &A,std::vector<std::vector<double>> &A_inv){
    std::vector<std::vector<double>> L;
    std::vector<std::vector<double>> M,MT;
    double value=0.0;
    int ndim = static_cast<int>(A.size());  

    M.resize(ndim,std::vector<double>(ndim));
    MT.resize(ndim,std::vector<double>(ndim));  
    // cholesky分解
    choleshky_solveL(A, L);

    // Q = inv(A) = inv(LLT),令M = inv(L)
    // 求解M
    for(int col=0;col<ndim;col++){
        M[col][col] = 1.0 / L[col][col];
        // 逐行求元素row = col+1,...
        for(int row=col+1;row<ndim;row++){
            for(int k=col;k<row;k++){
                value += L[row][k]*M[k][col];
            }

            M[row][col] = -value / L[row][row];
        }
    }

    MT = matrixT(M);
    mxy(MT,M,A_inv);
}

/*****************************************************************************
 * Name        : MeasurementEquationSolution
 * Description : compute the station position by Lstq;
 *               最小二乘计算站坐标
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * std::vector<double> &y                         I  N/A  修正后的模型值
 * std::vector<std::vector<double>> &design       I  N/A  设计矩阵
 * std::vector<double> &unknown                   I  N/A  未知量
 * std::vector<double> weights                    I  N/A  权重
 * std::vector<std::vector<double>>               O  N/A  法方程矩阵
 *
 *****************************************************************************/
std::vector<std::vector<double>> MeasurementEquationSolution(std::vector<double> &y, std::vector<std::vector<double>> &design, std::vector<double> &unknown,std::vector<double> weights={1,1,1,1}){
    // 观测方程y = Hx;
    // 最小二乘解算x = inv((HTWH))*HTWy;
    // 计算HTW,HTWH
    std::vector<std::vector<double>> HTW, HTWH,designT;
    std::vector<double> HTWy;

    designT = matrixT(design);  // 设计矩阵的转置
    multiMatrixdiagMatrix(designT, weights, HTW);
    mxy(HTW,design, HTWH);  // 法方程系数HTWH
    multiMatrixVector(HTW, y, HTWy);

    // cholesky分解
    choleshky_solveRes(HTWH,HTWy,unknown);

    return HTWH;
}

/*****************************************************************************
 * Name        : calculateDOP
 * Description : compute the station position by Lstq;
 *               最小二乘计算单个历元下的站坐标(仅利用GPS系统)
 * Parameters  :
 * Name                                                 |Da|Unit|Description
 * std::vector<std::vector<double>> &A                   I  N/A  法方程矩阵
 * std::vector<std::vector<double>> &H                   I  N/A  观测方程系数阵
 * std::vector<double> &prefit                           I  N/A  y = HX+v
 * std::vector<double> unknown                           I  N/A  求解出的未知参数
 * std::vector<double> weights                           I  N/A  权重
 * return value(std::unordered_map<std::string,double>)  O  N/A  精度评估结果
 *                                        sigma0, PDOP, TDOP, GDOP, HDOP, VTOP;
 *****************************************************************************/
std::unordered_map<std::string,double> calculateDOP(std::vector<std::vector<double>> &A,std::vector<std::vector<double>> &design,
        std::vector<double> &prefit, std::vector<double> &unknown, std::vector<double> weights){
    std::unordered_map<std::string,double> DOP;
    // 方程个数
    int ndim = static_cast<int>(prefit.size());
    // 精度评估
    double sigma0 = 0;  // 单位权重误差
    // 模型残差
    std::vector<double> residul;
    residul.resize(ndim);

    std::vector<double> HX;    // 模型值
    multiMatrixVector(design,unknown,HX);

    double VTWV=0;
    for(int k=0;k<ndim;k++){
        // v = y-HX
        residul[k] = prefit[k] - HX[k];
        VTWV += residul[k]*residul[k]*weights[k];   // VTWV = v^T*W*v = Σ v²·p,残差要平方
    }
    if(ndim>4){
        sigma0 = std::sqrt(VTWV / ((int)prefit.size() - (int)unknown.size()));
        DOP["sigma0"] = sigma0;     // 单位权中误差
    }

    std::vector<std::vector<double>> A_inv;
    // 对法方程求逆
    positiveDefiniteMatrix_inv(A, A_inv);
    if(int(A.size())>=4){
        DOP["PDOP"] = std::sqrt(A_inv[0][0] + A_inv[1][1] +A_inv[2][2]);
        DOP["TDOP"] = std::sqrt(A_inv[3][3]);
        DOP["GDOP"] = std::sqrt(A_inv[0][0] + A_inv[1][1] +A_inv[2][2] + A_inv[3][3]);
    }
    
    return DOP;
}

/*****************************************************************************
 * Name        : singleComputeSolution_Lstq
 * Description : compute the station position by Lstq;
 *               最小二乘计算单个历元下的站坐标(仅利用GPS系统)
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * obsHeader obsheader                            I  N/A  观测数据头文件
 * obsRecord epoch                                I  N/A  单个观测历元数据
 * navRecordEntry navEntry                        I  N/A  导航星历文件
 * std::vector<std::string> freqlists={"C1C"}     I  N/A  默认选择的测距类型
 * double elevMask=10                             I  N/A  截止高度角
 * return value(solutionRes)       O  N/A  单个历元下该站点的解算结果
 *
 *****************************************************************************/
solutionRes singleComputeSolution_Lstq(obsHeader obsheader, obsRecord &epoch, navRecordEntry navEntry,
        std::vector<std::string> freqlists,double elevMask){
    double GPSf1 = (154. * 10.23e6);
    double speedOfLight = constantvalue::physical::SpeedOfLight;

    solutionRes res{};      // 用于初始化当前解算结果
    double elevMask_rad = elevMask*constantvalue::physical::Pi / 180;   // 截止高度角
    int currGpsWeek = epoch.obstime.gpsweek;    // 当前历元时间
    double currGpsSow = epoch.obstime.seconds;
    XYZ prePos = obsheader.aproxPosition;   // 记录当前站坐标（初始值），方便后面迭代计算
    navRecord *nearestRecord;               // 查找最近历元的选定PRN卫星轨道参数
    satSingleObs currSatRecord;             // 当前历元下的某行观测数据
    int count=0;                            // 记录当前可用卫星的数量
    std::vector<SatState> validsatinfo;     // 用于记录当前历元可用卫星的状态信息
    std::vector<double> obsValue;           // 用于记录当前可用卫星对应的观测值
    std::vector<double> currElev;           // 用于记录当前可用卫星对应的高度角
    std::vector<double> currAzim;           // 用于记录当前可用卫星对应的方位角
    std::vector<double> currTGD;            // 用于记录当前可用卫星对应的TGD值
    std::vector<double> weights;            // 用于记录当前观测值权重
    double transmissionTime;                    // 信号传播时间


    if(int(freqlists.size())==1){// 单频
        //int idx = obsheader.sysObs['G'].obs2idx[freqlists[0]];  // 当前的测距类型
        res.gpst.gpsweek = currGpsWeek; // 当前历元
        res.gpst.seconds = currGpsSow;
        res.gpst.dow = int(currGpsSow / 86400);



        for(int i=0;i<epoch.numSatellites;i++){

            currSatRecord = epoch.satList[i];
            auto it = currSatRecord.obsValue.find(freqlists[0]);    // 查找是否含有freqlist中的测距信号；

            if(currSatRecord.system!='G'){// 当前只处理GPS卫星
                continue;
            }else if(it==currSatRecord.obsValue.end()){// 该测距信号没有记录值
                continue;
            }
            double tk;  // 相对参考历元的时间差
            nearestRecord = const_cast<navRecord*>(selectClosestRecord(currSatRecord.system, currGpsWeek, currGpsSow, 
                                                currSatRecord.prn,navEntry.navDataRecords, tk));
            // selectClosestRecord 找不到该 PRN 的有效记录时会返回 nullptr,必须先判空,否则空指针解引用;
            if(nearestRecord == nullptr){
                continue;
            }
            if(nearestRecord->SVhealth!=0){ // 跳过不健康的卫星数据
                continue;
            }

            // 获取当前的卫星计算结果(粗略计算，因为此处使用观测历元时间来计算卫星状态)
            SatState currNearesrSat = calNavSatState(currGpsWeek,currGpsSow, nearestRecord);

            // 计算当前历元的卫星高度角
            double elev,azim;
            CompSatElAz(prePos,currNearesrSat.position,&elev,&azim);
            if(elev<elevMask_rad){ // 低于截止高度角
                continue;
            }else{
                currTGD.push_back(nearestRecord->TGD[0]);   // 单频用户需要改正TGD
            }
            count++;                                    // 可用记录增加

            
            obsValue.push_back(*(it->second));          // 保存当前卫星的观测值
            // 我需要知道发射时刻的时间；
            double dts;   // 卫星钟差;  
            dts = currNearesrSat.clock;                 // 用当前的观测时刻的时间来计算钟差，由于传播时间*a1后的量级在1e-12，
                                                        // 因此可以用此刻的钟差代替发射时刻的钟差。对于测距的影响仅为毫米级以下，可忽略不计；
            transmissionTime = *(it->second) / constantvalue::physical::SpeedOfLight;
            if(currGpsSow<transmissionTime+dts){
                // sow - transmissionTime - dts<0,周数要减1;
                currNearesrSat = calNearestNavSatState(currSatRecord.system, currGpsWeek-1,86400*7+currGpsSow-transmissionTime-dts,
                                                        currSatRecord.prn, navEntry.navDataRecords);
            }else{
                currNearesrSat = calNearestNavSatState(currSatRecord.system, currGpsWeek,currGpsSow-transmissionTime-dts,
                                                        currSatRecord.prn, navEntry.navDataRecords);
            }
            validsatinfo.push_back(currNearesrSat);     // 保存卫星状态

        }

        res.numSatInclude = count;
        // 判断当前卫星数量是否足以解算
        if(res.numSatInclude<5){
            res.flag = 1;
            return res;
        }

        // 构建观测方程y = HX + v, X = [dx,dy,dz,c*dtr]
        std::vector<double> unknown;                  // 接收未知参数
        double increment3D = 1e5;   // 三维增量值
        int max_iter = 30;                  // 最大迭代次数
        double tolerance = 1e-6;            // 三维位置的限差（相较于上一个坐标）
        int i;
        std::vector<double> prefit;         // 等于观测值减去模型值P - ρ + c*dts + relativity - I - T -c*TGD
        std::vector<std::vector<double>> design;        // 设计矩阵[-l, -m, -n, 1],其中视线向量[l,m,n]
        std::vector<std::vector<double>> HTWH;

        for(i=0;i<max_iter && increment3D>tolerance; i++){
            double sod, tau;     // 一天内秒数, 信号传播时间
            double dist,tropDelaymeters,ionoDelaymeters;    // 用于接收当前迭代中的卫地距，对流层和电离层延迟量
            BLH recBLH;
            double elev,azim;
            std::vector<double> singlefreqTGD;
            
            currAzim.clear();   // 清除之前的记录
            currElev.clear();
            weights.clear();
            prefit.clear();
            design.clear();

            for(int j=0;j<count;j++){ // 遍历每个观测卫星，误差改正并构建模型值
                SatState earthCorrSat = validsatinfo[j];      // 用于接收地球自转改正后的卫星位置
                // 先用当前站坐标估传播时间,再做地球自转改正;
                dist = distRec2Sat(prePos,validsatinfo[j].position);
                tau = dist / constantvalue::physical::SpeedOfLight;     // 更新信号传播时间
                correctEarthRotation(earthCorrSat.position, tau);    // 进行地球自转改正
                
                // 观测方程里的几何距离用"改正后"的卫星位置重算,
                dist = distRec2Sat(prePos,earthCorrSat.position);

                recBLH = XYZ2BLH(prePos);       // 测站大地坐标BLH

                // 筛选合适满足高度角条件的卫星
                CompSatElAz(prePos,earthCorrSat.position,&elev,&azim);
                currElev.push_back(elev);   // 记录当前观测卫星的高度角和方位角（rad）
                currAzim.push_back(azim);
                weights.push_back(MeasurementWeights(elev,elevMask));

                // 对流层改正值
                tropDelaymeters = troposphericCorrection(recBLH,elev);
                
                sod = epoch.obstime.seconds - epoch.obstime.dow*86400.0;  // 一天内秒数(周内秒 - 周几*86400)
                // 总电子含量
                double totalElec = ionosphericCorrection(sod,prePos,earthCorrSat.position,navEntry.header);
                ionoDelaymeters = 40.3 * totalElec / (GPSf1*GPSf1*std::pow(10,-16));    // 电离层延迟量，单位m

                double y = obsValue[j] - dist + speedOfLight*earthCorrSat.clock + earthCorrSat.relativity
                            - ionoDelaymeters - tropDelaymeters - currTGD[j]*speedOfLight;
                prefit.push_back(y);

                XYZ unitSight = LineOfSightVector(prePos,earthCorrSat.position);
                std::vector<double> designCoef{-unitSight.x, -unitSight.y, -unitSight.z, 1};    // 每一个观测方程中的系数向量
                design.push_back(designCoef);    
            }

            // 解算未知参数[dx,dy,dz,c*dtr]
            HTWH = MeasurementEquationSolution(prefit,design,unknown,weights);
            // 保存当前钟差结果
            res.dtR = unknown[3];

            // 三维变化量
            increment3D = unknown[0]*unknown[0] + unknown[1]*unknown[1] + unknown[2]*unknown[2];

            // 更新当前解算位置
            prePos.x += unknown[0];
            prePos.y += unknown[1];
            prePos.z += unknown[2];
        }
        
        // 判断是否迭代成功
        if(i>=max_iter && increment3D>tolerance){
            res.flag = 2;   // 无法收敛
            return res;
        }

        // 记录天顶对流层延迟(映射到天顶方向,与卫星无关);
        res.ZTD = troposphericCorrection(XYZ2BLH(prePos), constantvalue::physical::Pi/2);

        // 保存定位结果
        res.soluteXYZ = prePos;
        res.soluteBLH = XYZ2BLH(prePos);
        // 定位误差NEU
        std::vector<double> neuPos;
        CompPosNEU(obsheader.aproxPosition,prePos,neuPos); 
        res.solutionNEU.dN = neuPos[0];
        res.solutionNEU.dE = neuPos[1];
        res.solutionNEU.dU = neuPos[2];
        
        // 精度评估(恰好 4 颗卫星时自由度为 0,没有多余观测,跳过评估,防止 0/0 和病态矩阵求逆)
        if(res.numSatInclude > (int)unknown.size()){
            double sigma0 = 0;  // 单位权重误差
            // 模型残差
            std::vector<double> residul;
            residul.resize(int(prefit.size()));

            std::vector<double> HX;    // 模型值
            multiMatrixVector(design,unknown,HX);

            double VTWV=0;
            for(int k=0;k<(int)prefit.size();k++){
                // v = y-HX ; VTWV = v^T*W*v = Σ v²*p
                residul[k] = prefit[k] - HX[k];
                VTWV += residul[k]*residul[k]*weights[k];
            }

            sigma0 = std::sqrt(VTWV / (res.numSatInclude - (int)unknown.size()));
            // 计算精度衰减因子
            std::unordered_map<std::string,double> DOP;
            DOP = calculateDOP(HTWH,design,prefit,unknown,weights);

            res.sigma0 = sigma0;
            res.pdop = DOP["PDOP"];
            res.tdop = DOP["TDOP"];
            res.gdop = DOP["GDOP"];
        }
    }

    return res;
}

/*****************************************************************************
 * Name        : ComputeSolution
 * Description : compute the station position by Lstq;
 *               最小二乘计算单个历元下的站坐标(仅利用GPS系统)
 * Parameters  :
 * Name                                          |Da|Unit|Description
 * obsRecordEntry obsEntry                        I  N/A  观测文件数据
 * navRecordEntry navEntry                        I  N/A  导航星历文件数据
 * std::vector<std::string> freqlists={"C1C"}     I  N/A  默认选择的测距类型
 * double elevMask=10                             I  N/A  截止高度角
 * return value(std::vector<solutionRes>)         O  N/A  单个历元下该站点的解算结果
 *
 *****************************************************************************/
std::vector<solutionRes> ComputeSolution(obsRecordEntry obsEntry, navRecordEntry navEntry,
        std::vector<std::string> freqlists,double elevMask){
    std::vector<solutionRes> resList;   // 定义解算结果列表
    solutionRes res;        // 中间变量来接收每个历元的结果
    
    int NumEpoch = static_cast<int>(obsEntry.obsDataRecords.size());

    // 遍历每个观测历元
    for(int i=0;i<NumEpoch;i++){
        try{
            res = singleComputeSolution_Lstq(obsEntry.header, obsEntry.obsDataRecords[i],
                    navEntry,freqlists,elevMask);
        }catch(const std::exception& e){
            // 个别历元法方程矩阵非正定(几何构型差/数值病态),跳过该历元而不是终止整个解算;
            res = solutionRes{};
            res.gpst = obsEntry.obsDataRecords[i].obstime;
            res.flag = 3;
            std::cout << "warning: epoch " << res.gpst.gpsweek << " " << res.gpst.seconds
                      << "s solve failed, skipped (" << e.what() << ")" << std::endl;
        }
        resList.push_back(res);
    }
    
    return resList;
}