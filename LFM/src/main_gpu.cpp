#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdio>
#include <netcdf>
#include "livefuelmoisture.h"
#include "timer.h"
#include "utctime.h"
#include "nfdrs4.h"

using namespace std;
using namespace utctime;

template <typename TVal>
struct GridLFMData
{
    size_t T, N, M; // T timesteps, NxM Grid
    vector<TVal> yearData, monthData, dayData, hourData;
    vector<TVal> tempData, rhData;
    vector<TVal> julianData;
    vector<TVal> minTempData, maxTempData;
    vector<TVal> minRHData;
    vector<TVal> cummPrecipData;
    vector<TVal> prec24Data;
    vector<TVal> gsiPrecDaysData;
    vector<TVal> herbPrecDaysData;
    vector<TVal> woodyPrecDaysData;
    vector<bool> snowDayData;

    explicit GridLFMData(size_t T, size_t N, size_t M)
        : T(T), N(N), M(M),
          yearData(T), monthData(T), dayData(T), hourData(T),
          tempData(T * N * M), rhData(T * N * M),
          julianData(T),
          minTempData(T * N * M), maxTempData(T * N * M),
          minRHData(T * N * M),
          cummPrecipData(T * N * M),
          prec24Data(T * N * M),
          gsiPrecDaysData(T * N * M),
          herbPrecDaysData(T * N * M),
          woodyPrecDaysData(T * N * M),
          snowDayData(T * N * M)
    {
    }

    void moveDataToDevice()
    {
#pragma acc enter data copyin(this, \
                              yearData[0:T], monthData[0:T], dayData[0:T], hourData[0:T], julianData[0:T], \
                              tempData[0:T*N*M], rhData[0:T*N*M], \
                              minTempData[0:T*N*M], maxTempData[0:T*N*M], minRHData[0:T*N*M], \
                              cummPrecipData[0:T*N*M], prec24Data[0:T*N*M], \
                              gsiPrecDaysData[0:T*N*M], herbPrecDaysData[0:T*N*M], woodyPrecDaysData[0:T*N*M], \
                              snowDayData[0:T*N*M])
    }
};

// Read NetCDF File
GridLFMData<float> ReadNetCDF(const string &filename = "../../data/input_lfm.nc")
{
    try
    {
        // Open the NetCDF file
        netCDF::NcFile ncFile(filename, netCDF::NcFile::read);

        // Get the dimensions
        netCDF::NcDim timeDim = ncFile.getDim("time");
        netCDF::NcDim southNorthDim = ncFile.getDim("south_north");
        netCDF::NcDim westEastDim = ncFile.getDim("west_east");

        size_t T = timeDim.getSize();
        size_t N = southNorthDim.getSize();
        size_t M = westEastDim.getSize();

        GridLFMData<float> data(T, N, M);

        // Get the variables
        netCDF::NcVar yearVar = ncFile.getVar("Year");
        netCDF::NcVar monthVar = ncFile.getVar("Month");
        netCDF::NcVar dayVar = ncFile.getVar("Day");
        netCDF::NcVar hourVar = ncFile.getVar("Hour");
        netCDF::NcVar tempVar = ncFile.getVar("Temp");
        netCDF::NcVar rhVar = ncFile.getVar("RH");
        netCDF::NcVar julianVar = ncFile.getVar("Julian");
        netCDF::NcVar minTempVar = ncFile.getVar("MinTemp");
        netCDF::NcVar maxTempVar = ncFile.getVar("MaxTemp");
        netCDF::NcVar minRHVar = ncFile.getVar("MinRH");
        netCDF::NcVar cummPrecipVar = ncFile.getVar("CummPrecip");
        netCDF::NcVar prec24Var = ncFile.getVar("Prec24");
        netCDF::NcVar snowDayVar = ncFile.getVar("SnowDay");
        netCDF::NcVar gsiPrecDaysVar = ncFile.getVar("GsiPrecDays");
        netCDF::NcVar herbPrecDaysVar = ncFile.getVar("HerbPrecDays");
        netCDF::NcVar woodyPrecDaysVar = ncFile.getVar("WoodyPrecDays");

        // Read the data from the variables into the vectors
        yearVar.getVar(&data.yearData[0]);
        monthVar.getVar(&data.monthData[0]);
        dayVar.getVar(&data.dayData[0]);
        hourVar.getVar(&data.hourData[0]);
        julianVar.getVar(&data.julianData[0]);

        tempVar.getVar(&data.tempData[0]);
        rhVar.getVar(&data.rhData[0]);
        minTempVar.getVar(&data.minTempData[0]);
        maxTempVar.getVar(&data.maxTempData[0]);
        minRHVar.getVar(&data.minRHData[0]);
        cummPrecipVar.getVar(&data.cummPrecipData[0]);
        prec24Var.getVar(&data.prec24Data[0]);
        snowDayVar.getVar(&data.snowDayData[0]);
        gsiPrecDaysVar.getVar(&data.gsiPrecDaysData[0]);
        herbPrecDaysVar.getVar(&data.herbPrecDaysData[0]);
        woodyPrecDaysVar.getVar(&data.woodyPrecDaysData[0]);

        // Close the NetCDF file
        ncFile.close();

        return data;
    }
    catch (netCDF::exceptions::NcException &e)
    {
        cerr << "NetCDF Error: " << e.what() << endl;
        exit(EXIT_FAILURE);
    }
}

void LFMModel()
{
    printf("Reading data from file...");
    auto data = ReadNetCDF();
    printf("\tDone\n");

    const size_t T = data.T, N = data.N, M = data.M; // T timesteps, NxM Grid

    printf("Memory Allocation Beginning...\n");

    // Initialize Live Fuel Moisture models
    vector<LiveFuelMoisture> GsiFM(N * M);
    vector<LiveFuelMoisture> HerbFM(N * M);
    vector<LiveFuelMoisture> WoodyFM(N * M);

    // Output Data
    vector<double> MCHERB_array(T * N * M);
    vector<double> MCWOOD_array(T * N * M);

    // Initialize nConsecutiveSnowDays
    vector<int> nConsecutiveSnowDays(N * M, 0);

    printf("\tDone\n");

    printf("\nRunning on %zu Timesteps with a grid size of %zux%zu\n", T, N, M);

    data.moveDataToDevice();

#pragma acc data copy(GsiFM[0:N*M], HerbFM[0:N*M], WoodyFM[0:N*M], \
                      nConsecutiveSnowDays[0:N*M], \
                      MCHERB_array[0:T*N*M], MCWOOD_array[0:T*N*M])
    {
#pragma acc parallel loop collapse(2)
        for (size_t i = 0; i < N; ++i)
        {
            for (size_t j = 0; j < M; ++j)
            {
                size_t index = i * M + j;

                double Lat = 39.5; // Assuming a constant latitude
                GsiFM[index].Initialize(Lat, true, false);
                HerbFM[index].Initialize(Lat, true, false);
                WoodyFM[index].Initialize(Lat, false, false);

                // Set LFM parameters
                GsiFM[index].SetLFMParameters(GsiFM[index].GetMaxGSI(), GsiFM[index].GetGreenupThreshold(),
                                              GsiFM[index].GetMinLFMVal(), GsiFM[index].GetMaxLFMVal());
                HerbFM[index].SetLFMParameters(HerbFM[index].GetMaxGSI(), HerbFM[index].GetGreenupThreshold(),
                                               HerbFM[index].GetMinLFMVal(), HerbFM[index].GetMaxLFMVal());
                WoodyFM[index].SetLFMParameters(WoodyFM[index].GetMaxGSI(), WoodyFM[index].GetGreenupThreshold(),
                                                WoodyFM[index].GetMinLFMVal(), WoodyFM[index].GetMaxLFMVal());
            }
        }

        for (size_t t = 0; t < T; ++t)
        {
            Timer timer;
            printf("\nTimestep: %zu/%zu...", (t + 1), T);

            double Year = data.yearData[t];
            double Month = data.monthData[t];
            double Day = data.dayData[t];
            double Hour = data.hourData[t];
            double Julian = data.julianData[t];

#pragma acc parallel loop collapse(2)
            for (size_t i = 0; i < N; ++i)
            {
                for (size_t j = 0; j < M; ++j)
                {
                    size_t index_data = t * N * M + i * M + j;
                    size_t index = i * M + j;

                    double Temp = data.tempData[index_data];
                    double RH = data.rhData[index_data];
                    double MinTemp = data.minTempData[index_data];
                    double MaxTemp = data.maxTempData[index_data];
                    double MinRH = data.minRHData[index_data];
                    double CummPrecip = data.cummPrecipData[index_data];
                    double Prec24 = data.prec24Data[index_data];
                    bool SnowDay = data.snowDayData[index_data];
                    double GsiPrecDays = data.gsiPrecDaysData[index_data];
                    double HerbPrecDays = data.herbPrecDaysData[index_data];
                    double WoodyPrecDays = data.woodyPrecDaysData[index_data];

                    // TODO: remove this
                    double timestamp = Year * 1e8 + Month * 1e6 + Day * 1e4 + Hour * 1e2;

                    // Calculate consecutive snow days
                    if (SnowDay)
                        nConsecutiveSnowDays[index]++;
                    else
                        nConsecutiveSnowDays[index] = 0;

                    int RegObsHr = 0; // Assuming observation hour is 0
                    if (static_cast<int>(Hour) == RegObsHr)
                    {
                        bool isSnowDay = nConsecutiveSnowDays[index] >= 5;

                        GsiFM[index].Update(Temp, MaxTemp, MinTemp, RH, MinRH, Julian, GsiPrecDays, timestamp);
                        HerbFM[index].Update(Temp, MaxTemp, MinTemp, RH, MinRH, Julian, HerbPrecDays, timestamp);
                        WoodyFM[index].Update(Temp, MaxTemp, MinTemp, RH, MinRH, Julian, WoodyPrecDays, timestamp);

                        double MCHERB = HerbFM[index].GetMoisture(isSnowDay);
                        double MCWOOD = WoodyFM[index].GetMoisture(isSnowDay);

                        // Store results
                        MCHERB_array[index_data] = MCHERB;
                        MCWOOD_array[index_data] = MCWOOD;
                    }
                }
            }
            printf("\tDone\n");
        }
    }

    // Write output data to NetCDF file
    netCDF::NcFile outputFile("../../data/output_lfm.nc", netCDF::NcFile::replace);

    // Define dimensions
    auto timeDim = outputFile.addDim("time", T);
    auto southNorthDim = outputFile.addDim("south_north", N);
    auto westEastDim = outputFile.addDim("west_east", M);

    // Define variables
    auto MCHERBVar = outputFile.addVar("MCHERB", netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
    auto MCWOODVar = outputFile.addVar("MCWOOD", netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});

    // Write data to variables
    MCHERBVar.putVar(&MCHERB_array[0]);
    MCWOODVar.putVar(&MCWOOD_array[0]);

    // Close the NetCDF file
    outputFile.close();
}

int main()
{
    Timer t(true);
    LFMModel();
    return EXIT_SUCCESS;
}