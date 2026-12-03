#ifndef PRINT_FORMAT_HPP
#define PRINT_FORMAT_HPP
#include<iostream>
#include<fstream>

#include "cal_sat_pos_nav.hpp"
#include "read_obs.hpp"
#include "cal_staion_pos.hpp"

// 打印广播星历的卫星状态
void printSatStates(std::ofstream &os_file, const SatState& res);
void printSatStatesList(std::ofstream &os_file, std::vector<SatState> &res);
// 打印定位解算的结果
void printSolRes(std::ofstream &os_file, const solutionRes& res);
void printSolResList(std::ofstream &os_file, std::vector<solutionRes> &res);
#endif