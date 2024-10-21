#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdio>
#include <netcdf>
#include "deadfuelmoisture.h"
#include "timer.h"

using namespace std;

constexpr const char* INPUT_FILE = "../../data/input_dfm.nc";
constexpr const char* OUTPUT_FILE = "../../data/output_dfm.nc"; 

template <typename TVal>
struct GridDFMData
{
    size_t T, N, M; // T timesteps, NxM Grid
    vector<TVal> yearData, monthData, dayData, hourData, tempData, rhData, srData, pptData, fmData;

    explicit GridDFMData(size_t T, size_t N, size_t M)
        : T(T), N(N), M(M),
          yearData(T), monthData(T), dayData(T), hourData(T),
          tempData(T * N * M), rhData(T * N * M), srData(T * N * M),
          pptData(T * N * M), fmData(T)
    {
    }

    void moveDataToDevice()
    {
#pragma acc enter data copyin(this, yearData, monthData, dayData, hourData, tempData, rhData, srData, pptData, fmData)
    }
};

// Read NetCDF File
GridDFMData<float> ReadNetCDF(const string &filename = INPUT_FILE)
{
    try
    {
        // Open the NetCDF file
        netCDF::NcFile ncFile(filename, netCDF::NcFile::read);

        // Get the dimensions
        netCDF::NcDim timeDim = ncFile.getDim("time");
        netCDF::NcDim southNorthDim = ncFile.getDim("south_north");
        netCDF::NcDim westEastDim = ncFile.getDim("west_east");

        GridDFMData<float> data(timeDim.getSize(), southNorthDim.getSize(), westEastDim.getSize());

        // Get the variables
        netCDF::NcVar yearVar = ncFile.getVar("Year");
        netCDF::NcVar monthVar = ncFile.getVar("Month");
        netCDF::NcVar dayVar = ncFile.getVar("Day");
        netCDF::NcVar hourVar = ncFile.getVar("Hour");
        netCDF::NcVar tVar = ncFile.getVar("T");
        netCDF::NcVar rhVar = ncFile.getVar("RH");
        netCDF::NcVar srVar = ncFile.getVar("SR");
        netCDF::NcVar pptVar = ncFile.getVar("PPT");

        // Read the data from the variables into the vectors
        yearVar.getVar(&data.yearData[0]);
        monthVar.getVar(&data.monthData[0]);
        dayVar.getVar(&data.dayData[0]);
        hourVar.getVar(&data.hourData[0]);
        tVar.getVar(&data.tempData[0]);
        rhVar.getVar(&data.rhData[0]);
        srVar.getVar(&data.srData[0]);
        pptVar.getVar(&data.pptData[0]);

        // Close the NetCDF file
        ncFile.close();

        return data;
    }
    catch (netCDF::exceptions::NcHdfErr &e)
    {
        cerr << "NetCDF Error: " << e.what() << endl;
        exit(EXIT_FAILURE);
    }
}

void NelsonModel()
{
    printf("Reading data from file...");
    auto data = ReadNetCDF();
    printf("\tDone\n");

    const size_t T = data.T, N = data.N, M = data.M; // T timesteps, NxM Grid

    printf("Memory Allocation Beginning...");

    // Input Data
    vector<DeadFuelMoisture> OneHourFM(N * M, {0.2, "One Hour"});
    vector<DeadFuelMoisture> TenHourFM(N * M, {0.64, "Ten Hour"});
    vector<DeadFuelMoisture> HundredHourFM(N * M, {2.0, "Hundred Hour"});
    vector<DeadFuelMoisture> ThousandHourFM(N * M, {6.4, "Thousand Hour"});

    // Output Data
    vector<double> oneHourMedians(T * N * M);
    vector<double> fuelTemperatures(T * N * M);
    vector<double> tenHourMedians(T * N * M);
    vector<double> hundredHourMedians(T * N * M);
    vector<double> thousandHourMedians(T * N * M);

    printf("\tDone\n");


    printf("\nRunning on %zu Timesteps with a grid size of %zux%zu\n", T, N, M);

    data.moveDataToDevice();

#pragma acc data copy(OneHourFM[0 : N * M], TenHourFM[0 : N * M], HundredHourFM[0 : N * M], ThousandHourFM[0 : N * M])
    {
#pragma acc parallel loop collapse(2)
        for (size_t i = 0; i < N; ++i)
        {
            for (size_t j = 0; j < M; ++j)
            {
                size_t index = i * M + j;

                OneHourFM[index].setAdsorptionRate(0.462252733);
                TenHourFM[index].setAdsorptionRate(0.079548303);
                HundredHourFM[index].setAdsorptionRate(0.06);
                ThousandHourFM[index].setAdsorptionRate(0.06);

                OneHourFM[index].setMaximumLocalMoisture(0.35);
                TenHourFM[index].setMaximumLocalMoisture(0.35);
                HundredHourFM[index].setMaximumLocalMoisture(0.35);
                ThousandHourFM[index].setMaximumLocalMoisture(0.35);

                const size_t fmDataSize = data.fmData.size();
                const auto fm = fmDataSize ? data.fmData[0] : 0;
                OneHourFM[index].setMoisture(fm / 100.);
                TenHourFM[index].setMoisture(fm / 100.);
                HundredHourFM[index].setMoisture(fm / 100.);
                ThousandHourFM[index].setMoisture(fm / 100.);
            }
        }

        for (size_t t = 0; t < T; ++t)
        {
            Timer timer;
            printf("\nTimestep: %zu/%zu...", (t + 1), T);

            double year = data.yearData[t];
            double month = data.monthData[t];
            double day = data.dayData[t];
            double hour = data.hourData[t];

#pragma acc parallel loop collapse(2)
            for (size_t i = 0; i < N; ++i)
            {
                for (size_t j = 0; j < M; ++j)
                {
                    const size_t index_data = t * N * M + i * M + j;
                    const size_t index_fm = i * M + j;
                    double temp = data.tempData[index_data];
                    double rh = data.rhData[index_data];
                    double sr = data.srData[index_data];
                    double ppt = data.pptData[index_data];
                    double fm = data.fmData.size() ? data.fmData[t] : 0;
                    double bpr = 0.02179999999;

                    OneHourFM[index_fm].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    oneHourMedians[index_data] = OneHourFM[index_fm].medianRadialMoisture() * 100.0;
                    // TODO: Fuel Moisture
                    fuelTemperatures[index_data] = OneHourFM[index_fm].surfaceTemperature();

                    TenHourFM[index_fm].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    tenHourMedians[index_data] = TenHourFM[index_fm].medianRadialMoisture() * 100.0;

                    HundredHourFM[index_fm].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    hundredHourMedians[index_data] = HundredHourFM[index_fm].medianRadialMoisture() * 100.0;

                    ThousandHourFM[index_fm].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    thousandHourMedians[index_data] = ThousandHourFM[index_fm].medianRadialMoisture() * 100.0;
                }
            }
            printf("\tDone\n");
        }
    }

    netCDF::NcFile outputFile(OUTPUT_FILE, netCDF::NcFile::replace);

    // Get the dimensions
    auto timeDim = outputFile.addDim("time", T);
    auto southNorthDim = outputFile.addDim("south_north", N);
    auto westEastDim = outputFile.addDim("west_east", M);

    auto oneHourMediansData = outputFile.addVar("oneHourMedians", netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
    auto fuelTemperaturesData = outputFile.addVar("fuelTemperatures", netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
    auto tenHourMediansData = outputFile.addVar("tenHourMedians", netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
    auto hundredHourMediansData = outputFile.addVar("hundredHourMedians", netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
    auto thousandHourMediansData = outputFile.addVar("thousandHourMedians", netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});

    oneHourMediansData.putVar(&oneHourMedians[0]);
    fuelTemperaturesData.putVar(&fuelTemperatures[0]);
    tenHourMediansData.putVar(&tenHourMedians[0]);
    hundredHourMediansData.putVar(&hundredHourMedians[0]);
    thousandHourMediansData.putVar(&thousandHourMedians[0]);

    outputFile.close();
}

int main()
{
    Timer t(true);
    NelsonModel();
    return EXIT_SUCCESS;
}
