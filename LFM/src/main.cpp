#include "livefuelmoisture.h"
#include "utctime.h"

using namespace utctime;
// #include "nfdrs4.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>

int LFM();
LiveFuelMoisture GsiFM;
LiveFuelMoisture HerbFM;
LiveFuelMoisture WoodyFM;

int main()
{
    LFM();
    return 0;
}

int LFM()
{
    int Year, Month, Day, Hour, RegObsHr = 0, nConsectiveSnowDays = 0;
    double Temp, RH, SR, PPT, BPR = 0.02179999999;
    bool prcpAsAmnt = true;
    double Lat=39.5;
    double MGSI, MHERB, MWOOD;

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
    // Initialize LFM models
    GsiFM.Initialize(Lat, true, false);
    HerbFM.Initialize(Lat, true, false);
    WoodyFM.Initialize(Lat, false, false);
    GsiFM.SetLFMParameters(GsiFM.GetMaxGSI(), GsiFM.GetGreenupThreshold(), GsiFM.GetMinLFMVal(), GsiFM.GetMaxLFMVal());
    HerbFM.SetLFMParameters(HerbFM.GetMaxGSI(), HerbFM.GetGreenupThreshold(), HerbFM.GetMinLFMVal(), HerbFM.GetMaxLFMVal());
    WoodyFM.SetLFMParameters(WoodyFM.GetMaxGSI(), WoodyFM.GetGreenupThreshold(), WoodyFM.GetMinLFMVal(), WoodyFM.GetMaxLFMVal());
    // Loop through each weather row and run the Nelson model
    for (int i = 1; i < data.size(); i++) {
        printf(">> Iteration %d <<\n", i);
        // Read data
        int Year = data[i][0];
        int Month = data[i][1];
        int Day = data[i][2];
        int Hour = data[i][3];
        double Temp = data[i][4];
        double RH = data[i][5];
        int Julian = data[i][6];
        double MinTemp = data[i][7];
        double MaxTemp = data[i][8];
        double MinRH = data[i][9];
        double CummPrecip = data[i][10];
        double Prec24 = data[i][11];
        bool SnowDay = data[i][12];

        double GsiPrecDays = data[i][13];
        double HerbPrecDays = data[i][14];
        double WoodyPrecDays = data[i][15];

        UTCTime thisUtcTime(Year, Month, Day, Hour, 0, 0);

        // Calculate consecutive snow days
        if (SnowDay)
            nConsectiveSnowDays++;
        else
            nConsectiveSnowDays = 0;
        // Update LFM and KBDI once a day at the specific hour
        if (Hour == RegObsHr) {
            GsiFM.Update(Temp, MaxTemp, MinTemp, RH, MinRH, Julian, GsiPrecDays, thisUtcTime.timestamp());
            HerbFM.Update(Temp, MaxTemp, MinTemp, RH, MinRH, Julian, HerbPrecDays, thisUtcTime.timestamp());
            WoodyFM.Update(Temp, MaxTemp, MinTemp, RH, MinRH, Julian, WoodyPrecDays, thisUtcTime.timestamp());
            double MCHERB = HerbFM.GetMoisture(nConsectiveSnowDays >= 5 ? true : false);
            double MCWOOD = WoodyFM.GetMoisture(nConsectiveSnowDays >= 5 ? true : false);
            printf("HERB FM = %4.4f \n", MCHERB);
            printf("WOOD FM = %4.4f \n", MCWOOD);
            // Calculate the daily KBDI that is used for the drought fuel loading
            // KBDI = iCalcKBDI(Prec24, (int)MaxTemp, CummPrecip, YKBDI, AvgPrecip);
            // YKBDI = KBDI;
        }   
    }
    return 0;
}
