#include "livefuelmoisture.h"
#include "utctime.h"
#include "nfdrs4.h"

using namespace utctime;

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cstring>

template <typename TVal>
struct GridLFMData
{
    size_t T, N, M; // T timesteps, NxM Grid
    std::vector<TVal> yearData, monthData, dayData, hourData, tempData;

    explicit GridLFMData(size_t T, size_t N, size_t M)
        : T(T), N(N), M(M),
          yearData(T), monthData(T), dayData(T), hourData(T),
          tempData(T * N * M), rhData(T * N * M), srData(T * N * M)
    {
    }

    void moveDataToDevice()
    {
#pragma acc enter data copyin(this, yearData, monthData, dayData, hourData, tempData, rhData, srData, pptData, fmData)
    }
};

const int N = 100; // Number of grid points in x-direction
const int M = 100; // Number of grid points in y-direction
NFDRS4 nfdrs4;

using vd = std::vector<double>;
using vvd = std::vector<vd>;

int LFM();

std::vector<std::vector<LiveFuelMoisture>> GsiFM(N, std::vector<LiveFuelMoisture>(M));
std::vector<std::vector<LiveFuelMoisture>> HerbFM(N, std::vector<LiveFuelMoisture>(M));
std::vector<std::vector<LiveFuelMoisture>> WoodyFM(N, std::vector<LiveFuelMoisture>(M));

int main()
{
    // nfdrs4;
    LFM();
    return 0;
}

int LFM()
{
    const int num_time_steps = 1000; // Number of time steps
    const int num_vars = 16;         // Number of variables per data point
    double Lat = 39.5;
    int RegObsHr = 0;
    int KBDI, YKBDI, StartKBDI, KBDIThreshold;

    // 4D vector to hold data[N][M][num_time_steps][num_vars]
    std::vector<std::vector<std::vector<std::vector<double>>>> data(
        N, std::vector<std::vector<std::vector<double>>>(M,
                                                         std::vector<std::vector<double>>(num_time_steps, std::vector<double>(num_vars))));

    std::vector<std::vector<std::vector<double>>> MCHERB_array(
        N, std::vector<std::vector<double>>(M, std::vector<double>(num_time_steps)));
    std::vector<std::vector<std::vector<double>>> MCWOOD_array(
        N, std::vector<std::vector<double>>(M, std::vector<double>(num_time_steps)));

    std::vector<std::vector<int>> nConsecutiveSnowDays(N, std::vector<int>(M, 0));

    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < M; j++)
        {
            GsiFM[i][j].Initialize(Lat, true, false);
            HerbFM[i][j].Initialize(Lat, true, false);
            WoodyFM[i][j].Initialize(Lat, false, false);

            // Set LFM parameters
            GsiFM[i][j].SetLFMParameters(GsiFM[i][j].GetMaxGSI(), GsiFM[i][j].GetGreenupThreshold(),
                                         GsiFM[i][j].GetMinLFMVal(), GsiFM[i][j].GetMaxLFMVal());
            HerbFM[i][j].SetLFMParameters(HerbFM[i][j].GetMaxGSI(), HerbFM[i][j].GetGreenupThreshold(),
                                          HerbFM[i][j].GetMinLFMVal(), HerbFM[i][j].GetMaxLFMVal());
            WoodyFM[i][j].SetLFMParameters(WoodyFM[i][j].GetMaxGSI(), WoodyFM[i][j].GetGreenupThreshold(),
                                           WoodyFM[i][j].GetMinLFMVal(), WoodyFM[i][j].GetMaxLFMVal());
        }
    }

    for (int t = 0; t < num_time_steps; t++)
    {
        for (int i = 0; i < N; i++)
        {
            for (int j = 0; j < M; j++)
            {
                // Read variables from data vector
                int Year = static_cast<int>(data[i][j][t][0]);
                int Month = static_cast<int>(data[i][j][t][1]);
                int Day = static_cast<int>(data[i][j][t][2]);
                int Hour = static_cast<int>(data[i][j][t][3]);
                double Temp = data[i][j][t][4];
                double RH = data[i][j][t][5];
                int Julian = static_cast<int>(data[i][j][t][6]);
                double MinTemp = data[i][j][t][7];
                double MaxTemp = data[i][j][t][8];
                double MinRH = data[i][j][t][9];
                double CummPrecip = data[i][j][t][10];
                double Prec24 = data[i][j][t][11];
                bool SnowDay = static_cast<bool>(data[i][j][t][12]);
                double GsiPrecDays = data[i][j][t][13];
                double HerbPrecDays = data[i][j][t][14];
                double WoodyPrecDays = data[i][j][t][15];

                // Simplified timestamp
                double timestamp = Year * 1e8 + Month * 1e6 + Day * 1e4 + Hour * 1e2;

                // Calculate consecutive snow days
                if (SnowDay)
                    nConsecutiveSnowDays[i][j]++;
                else
                    nConsecutiveSnowDays[i][j] = 0;

                // Update LFM models once a day at the specific hour
                if (Hour == RegObsHr)
                {
                    GsiFM[i][j].Update(Temp, MaxTemp, MinTemp, RH, MinRH, Julian, GsiPrecDays, timestamp);
                    HerbFM[i][j].Update(Temp, MaxTemp, MinTemp, RH, MinRH, Julian, HerbPrecDays, timestamp);
                    WoodyFM[i][j].Update(Temp, MaxTemp, MinTemp, RH, MinRH, Julian, WoodyPrecDays, timestamp);

                    bool isSnowDay = nConsecutiveSnowDays[i][j] >= 5;

                    double MCHERB = HerbFM[i][j].GetMoisture(isSnowDay);
                    double MCWOOD = WoodyFM[i][j].GetMoisture(isSnowDay);

                    // Store results
                    MCHERB_array[i][j][t] = MCHERB;
                    MCWOOD_array[i][j][t] = MCWOOD;
                    
                    KBDI = nfdrs4.iCalcKBDI(pcp24, (int)MaxTemp, CummPrecip, YKBDI, AvgPrecip);
                    YKBDI = KBDI;
                }
            }
        }
    }

    return 0;
}
