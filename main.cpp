#include "deadfuelmoisture.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>

int NelsonModel();
DeadFuelMoisture OneHourFM;
DeadFuelMoisture TenHourFM;
DeadFuelMoisture HundredHourFM;
DeadFuelMoisture ThousandHourFM;

int main()
{
    NelsonModel();
    return 1;
}

int NelsonModel()
{
    double fmc1 = 0, fmc10 = 0, fmc100 = 0, fmc1000 = 0;
    double year, month, day, hour, temp, rh, sr, ppt, bpr = 0.02179999999;
    // Read CSV file
    std::ifstream file("data.csv");
    if (!file.is_open()) {
        std::cout << "Error opening file" << std::endl;
        return 1;
    }
    std::vector<std::vector<double>> data;
    std::string line, word;
    while (getline(file, line)) {
        std::vector<double> row;
        std::stringstream ss(line);
        while (getline(ss, word, ',')) {
            row.push_back(std::stod(word));
        }
        data.push_back(row);
    }
    file.close();
    // Initialize FM models
    OneHourFM.initializeParameters(0.2, "One Hour");
    TenHourFM.initializeParameters(0.64, "Ten Hour");
    HundredHourFM.initializeParameters(2.0, "Hundred Hour");
    ThousandHourFM.initializeParameters(6.4, "Thousand Hour"); 
    OneHourFM.setAdsorptionRate(0.462252733);
    TenHourFM.setAdsorptionRate(0.079548303);
    HundredHourFM.setAdsorptionRate(0.06);
    ThousandHourFM.setAdsorptionRate(0.06);
    OneHourFM.setMaximumLocalMoisture(0.35);
    TenHourFM.setMaximumLocalMoisture(0.35);
    HundredHourFM.setMaximumLocalMoisture(0.35);
    ThousandHourFM.setMaximumLocalMoisture(0.35);
    OneHourFM.setMoisture(data[0][8]/100.);
    TenHourFM.setMoisture(data[0][8]/100.);
    HundredHourFM.setMoisture(data[0][8]/100.);
    ThousandHourFM.setMoisture(data[0][8]/100.);
    // Loop through each weather row and run the Nelson model
    for (int i = 1; i < data.size(); i++) {
        double year = data[i][0];
        double month = data[i][1];
        double day = data[i][2];
        double hour = data[i][3];
        double temp = data[i][4];
        double rh = data[i][5];
        double sr = data[i][6];
        double ppt = data[i][7];
        double fm = data[i][8];
        OneHourFM.update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
        fmc1 = OneHourFM.medianRadialMoisture() * 100;
        TenHourFM.update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
        fmc10 = TenHourFM.medianRadialMoisture() * 100;
        HundredHourFM.update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
        fmc100 = HundredHourFM.medianRadialMoisture() * 100;
        ThousandHourFM.update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
        fmc1000 = ThousandHourFM.medianRadialMoisture() * 100;
        printf(">> Iteration %d <<\n", i);
        printf("1-h FM:    Nelson = %4.4f \n", fmc1);
        printf("10-h FM:   Nelson = %4.4f Observation = %4.4f\n", fmc10, fm);
        printf("100-h FM:  Nelson = %4.4f \n", fmc100);
        printf("1000-h FM: Nelson = %4.4f \n", fmc1000);
    }
    return 0;
}