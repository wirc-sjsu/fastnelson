#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdio>
#include <netcdf>
#include "deadfuelmoisture.h"
#include "timer.h"
// #include "device_vector.h"

using namespace std;

using vDFM = vector<DeadFuelMoisture>;
using vvDFM = vector<vDFM>;

using vf = vector<float>;
using vvf = vector<vector<float>>;
using vd = vector<double>;
using vvd = vector<vd>;

template <typename TVal>
struct GridNelsonData
{
    size_t T, N, M; // T timesteps, NxM Grid
    vector<TVal> yearData, monthData, dayData, hourData, tData, rhData, srData, pptData, fmData;

    explicit GridNelsonData(size_t T, size_t N, size_t M) : T(T), N(N), M(M), yearData(T), monthData(T), dayData(T), hourData(T), tData(T * N * M), rhData(T * N * M), srData(T * N * M), pptData(T * N * M), fmData(T)
    {}

    void moveDataToDevice()
    {
        #pragma acc enter data copyin(this, yearData, monthData, dayData, hourData, tData, rhData, srData, pptData, fmData)
    }
};

// Read NetCDF File
GridNelsonData<float> ReadNetCDF(const string &filename = "data.nc")
{
    try
    {
        // Open the NetCDF file
        netCDF::NcFile ncFile("data.nc", netCDF::NcFile::read);

        // Get the dimensions
        netCDF::NcDim timeDim = ncFile.getDim("time");
        netCDF::NcDim southNorthDim = ncFile.getDim("south_north");
        netCDF::NcDim westEastDim = ncFile.getDim("west_east");

        GridNelsonData<float> data(timeDim.getSize(), southNorthDim.getSize(), westEastDim.getSize());

        // size_t timeSize = timeDim.getSize();
        // size_t southNorthSize = southNorthDim.getSize();
        // size_t westEastSize = westEastDim.getSize();

        // cout << "timeSize: " << timeSize << endl;
        // cout << "southNorthSize: " << southNorthSize << endl;
        // cout << "westEastSize: " << westEastSize << endl;

        // Get the variables
        netCDF::NcVar yearVar = ncFile.getVar("Year");
        netCDF::NcVar monthVar = ncFile.getVar("Month");
        netCDF::NcVar dayVar = ncFile.getVar("Day");
        netCDF::NcVar hourVar = ncFile.getVar("Hour");
        netCDF::NcVar tVar = ncFile.getVar("T");
        netCDF::NcVar rhVar = ncFile.getVar("RH");
        netCDF::NcVar srVar = ncFile.getVar("SR");
        netCDF::NcVar pptVar = ncFile.getVar("PPT");

        // // Create vectors to store the data
        // vector<float> yearData(timeSize);
        // vector<float> monthData(timeSize);
        // vector<float> dayData(timeSize);
        // vector<float> hourData(timeSize);
        // vector<float> tData(timeSize * southNorthSize * westEastSize);
        // vector<float> rhData(timeSize * southNorthSize * westEastSize);
        // vector<float> srData(timeSize * southNorthSize * westEastSize);
        // vector<float> pptData(timeSize * southNorthSize * westEastSize);

        // // Read the data from the variables into the vectors
        // yearVar.getVar(&yearData[0]);
        // monthVar.getVar(&monthData[0]);
        // dayVar.getVar(&dayData[0]);
        // hourVar.getVar(&hourData[0]);
        // tVar.getVar(&tData[0]);
        // rhVar.getVar(&rhData[0]);
        // srVar.getVar(&srData[0]);
        // pptVar.getVar(&pptData[0]);

        yearVar.getVar(&data.yearData[0]);
        monthVar.getVar(&data.monthData[0]);
        dayVar.getVar(&data.dayData[0]);
        hourVar.getVar(&data.hourData[0]);
        tVar.getVar(&data.tData[0]);
        rhVar.getVar(&data.rhData[0]);
        srVar.getVar(&data.srData[0]);
        pptVar.getVar(&data.pptData[0]);

        // Close the NetCDF file
        ncFile.close();

        // // Print the data (for demonstration purposes)
        // for (size_t t = 0; t < timeSize; t++)
        // {
        //     cout << "Year(" << t << ") = " << data.yearData[t] << endl;
        //     cout << "Month(" << t << ") = " << data.monthData[t] << endl;
        //     cout << "Day(" << t << ") = " << data.dayData[t] << endl;
        //     cout << "Hour(" << t << ") = " << data.hourData[t] << endl;
        //     for (size_t j = 0; j < southNorthSize; j++)
        //     {
        //         for (size_t i = 0; i < westEastSize; i++)
        //         {
        //             size_t index = t * southNorthSize * westEastSize + j * westEastSize + i;
        //             cout << "T(" << t << ", " << j << ", " << i << ") = " << data.tData[index] << endl;
        //             cout << "RH(" << t << ", " << j << ", " << i << ") = " << data.rhData[index] << endl;
        //             cout << "SR(" << t << ", " << j << ", " << i << ") = " << data.srData[index] << endl;
        //             cout << "PPT(" << t << ", " << j << ", " << i << ") = " << data.pptData[index] << endl;
        //         }
        //     }
        // }
        return data;
    }
    catch (netCDF::exceptions::NcHdfErr &e)
    {
        cerr << "NetCDF Error: " << e.what() << endl;
        exit(EXIT_FAILURE);
    }
}

// Read CSV file
GridNelsonData<double> ReadCSVFile(const string &filename = "data.csv")
{
    GridNelsonData<double> data(7574, 1, 1);
    ifstream file("data.csv");
    if (!file.is_open())
    {
        cerr << "Error opening file" << endl;
        exit(EXIT_FAILURE);
    }
    string line, word;
    size_t t = 0;
    // printf("Data (%d, %d, %d): year(%d), t(%d)\n", data.T, data.N, data.M, data.yearData.size(), data.tData.size());
    // printf("Reading file...\n");
    while (getline(file, line) && t < data.T)
    {
        stringstream ss(line);
        // cout << "Line " << t << ": " << line << "\n";
        if(getline(ss, word, ','))
            data.yearData[t] = stod(word);

        if (getline(ss, word, ','))
            data.monthData[t] = stod(word);

        if (getline(ss, word, ','))
            data.dayData[t] = stod(word);

        if (getline(ss, word, ','))
            data.hourData[t] = stod(word);

        if (getline(ss, word, ','))
            data.tData[t] = stod(word);

        if (getline(ss, word, ','))
            data.rhData[t] = stod(word);

        if (getline(ss, word, ','))
            data.srData[t] = stod(word);

        if (getline(ss, word, ','))
            data.pptData[t] = stod(word);
        
        if (getline(ss, word, ','))
            data.fmData[t] = stod(word);
        
        // const size_t index = t;
        // double year = data.yearData[t];
        // double month = data.monthData[t];
        // double day = data.dayData[t];
        // double hour = data.hourData[t];
        // double temp = data.tData[index];
        // double rh = data.rhData[index];
        // double sr = data.srData[index];
        // double ppt = data.pptData[index];
        // double fm = data.fmData.size() ? data.fmData[index] : 0;
        // double bpr = 0.02179999999;

        // printf("%d, %d, %d, %d, %d, %d, %d, %d, %d\n", year, month, day, hour, temp, rh, sr, ppt, fm);

        ++t;
    }
    file.close();

    return data;
}

void NelsonModel()
{
    printf("Reading data from file...");
    // auto data = ReadCSVFile();
    auto data = ReadNetCDF();
    printf("\tDone\n");

    const size_t T = data.T, N = data.N, M = data.M; // T timesteps, NxM Grid

    // // Print the data (for demonstration purposes)
    // for (size_t t = 0; t < T; t++)
    // {
    //     cout << "Year(" << t << ") = " << data.yearData[t] << endl;
    //     cout << "Month(" << t << ") = " << data.monthData[t] << endl;
    //     cout << "Day(" << t << ") = " << data.dayData[t] << endl;
    //     cout << "Hour(" << t << ") = " << data.hourData[t] << endl;
    //     for (size_t j = 0; j < N; j++)
    //     {
    //         for (size_t i = 0; i < M; i++)
    //         {
    //             size_t index = t * N * M + j * M + i;
    //             cout << "T(" << t << ", " << j << ", " << i << ") = " << data.tData[index] << endl;
    //             cout << "RH(" << t << ", " << j << ", " << i << ") = " << data.rhData[index] << endl;
    //             cout << "SR(" << t << ", " << j << ", " << i << ") = " << data.srData[index] << endl;
    //             cout << "PPT(" << t << ", " << j << ", " << i << ") = " << data.pptData[index] << endl;
    //         }
    //     }
    // }

    // return;

    printf("Memory Allocation Beginning...\n");

    // Input Data
    vvDFM OneHourFM(N, vDFM(M, {0.2, "One Hour"}));
    vvDFM TenHourFM(N, vDFM(M, {0.64, "Ten Hour"}));
    vvDFM HundredHourFM(N, vDFM(M, {2.0, "Hundred Hour"}));
    vvDFM ThousandHourFM(N, vDFM(M, {6.4, "Thousand Hour"}));

    // Output Data (TODO: Mention in data region? - Nsight debug)
    vector<vvd> oneHourMedians(T, vvd(N, vd(M)));      // TxNxM
    vector<vvd> tenHourMedians(T, vvd(N, vd(M)));      // TxNxM
    vector<vvd> hundredHourMedians(T, vvd(N, vd(M)));  // TxNxM
    vector<vvd> thousandHourMedians(T, vvd(N, vd(M))); // TxNxM

    printf("Memory Allocation Done.\n\n");

    printf("\nRunning on %d Timesteps with a grid size of %dx%d\n", T, N, M);

    data.moveDataToDevice();

#pragma acc data copy(OneHourFM, TenHourFM, HundredHourFM, ThousandHourFM)
    {
#pragma acc parallel loop collapse(2)
        for (int i = 0; i < N; ++i)
        {
            for (int j = 0; j < M; ++j)
            {
                OneHourFM[i][j].setAdsorptionRate(0.462252733);
                TenHourFM[i][j].setAdsorptionRate(0.079548303);
                HundredHourFM[i][j].setAdsorptionRate(0.06);
                ThousandHourFM[i][j].setAdsorptionRate(0.06);

                OneHourFM[i][j].setMaximumLocalMoisture(0.35);
                TenHourFM[i][j].setMaximumLocalMoisture(0.35);
                HundredHourFM[i][j].setMaximumLocalMoisture(0.35);
                ThousandHourFM[i][j].setMaximumLocalMoisture(0.35);

                const size_t fmDataSize = data.fmData.size();
                // Remove fm
                const auto fm = fmDataSize ? data.fmData[0] : 0;
                OneHourFM[i][j].setMoisture(fm / 100.);
                TenHourFM[i][j].setMoisture(fm / 100.);
                HundredHourFM[i][j].setMoisture(fm / 100.);
                ThousandHourFM[i][j].setMoisture(fm / 100.);
            }
        }

        // sequential loop
        for (int t = 0; t < T; ++t)
        {
            Timer timer;
            printf("\nTimestep: %d/%d...", (t + 1), T);

            double year = data.yearData[t];
            double month = data.monthData[t];
            double day = data.dayData[t];
            double hour = data.hourData[t];
            
#pragma acc parallel loop collapse(2)
            for (int i = 0; i < N; ++i)
            {
                for (int j = 0; j < M; ++j)
                {
                    const size_t index = t * N * M + i * M + j;
                    double temp = data.tData[index];
                    double rh = data.rhData[index];
                    double sr = data.srData[index];
                    double ppt = data.pptData[index];
                    double fm = data.fmData.size() ? data.fmData[index] : 0;
                    double bpr = 0.02179999999;

                    // printf("%d, %d, %d, %d, %d, %d, %d, %d, %d\n", year, month, day, hour, temp, rh, sr, ppt, fm);
                    // getchar();

                    OneHourFM[i][j].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    oneHourMedians[t][i][j] = OneHourFM[i][j].medianRadialMoisture() * 100.0;

                    TenHourFM[i][j].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    tenHourMedians[t][i][j] = TenHourFM[i][j].medianRadialMoisture() * 100.0;

                    HundredHourFM[i][j].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    hundredHourMedians[t][i][j] = HundredHourFM[i][j].medianRadialMoisture() * 100.0;

                    ThousandHourFM[i][j].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    thousandHourMedians[t][i][j] = ThousandHourFM[i][j].medianRadialMoisture() * 100.0;
                }
            }
            printf("\tDone\n");
        }
    }
    
    for (int t = 0; t < T; ++t)
    {
        double fmc1 = oneHourMedians[t][0][0];
        double fmc10 = tenHourMedians[t][0][0];
        double fmc100 = hundredHourMedians[t][0][0];
        double fmc1000 = thousandHourMedians[t][0][0];

        double fm = data.fmData[t];

        printf("\t1-h FM:    Nelson = %4.4f \n", fmc1);
        printf("\t10-h FM:   Nelson = %4.4f Observation = %4.4f\n", fmc10, fm);
        printf("\t100-h FM:  Nelson = %4.4f \n", fmc100);
        printf("\t1000-h FM: Nelson = %4.4f \n", fmc1000);
        printf("\n\n");
    }
}

int main()
{
    Timer t;
    NelsonModel();
    return EXIT_SUCCESS;
}