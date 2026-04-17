#include <iostream>
#include <vector>
#include <string>
#include <netcdf>

#include "deadfuelmoisture.h"
#include "timer.h"

using namespace std;

constexpr const char* INPUT_FILE  = "../../data/input_dfm.nc";
constexpr const char* OUTPUT_FILE = "../../data/output_dfm.nc";

template <typename TVal>
struct GridDFMData
{
    size_t T, N, M; // T timesteps, NxM grid
    vector<TVal> yearData, monthData, dayData, hourData;

    explicit GridDFMData(size_t T, size_t N, size_t M)
        : T(T), N(N), M(M),
          yearData(T), monthData(T), dayData(T), hourData(T)
    {}
};

// Read only small time variables + dimensions (NOT the full 3D fields)
GridDFMData<float> ReadNetCDF_TimeOnly(const string& filename = INPUT_FILE)
{
    try
    {
        cout << "\n\tOpening file..." << flush;
        netCDF::NcFile ncFile(filename, netCDF::NcFile::read);

        cout << "\n\tGetting dimensions..." << flush;
        netCDF::NcDim timeDim       = ncFile.getDim("time");
        netCDF::NcDim southNorthDim = ncFile.getDim("south_north");
        netCDF::NcDim westEastDim   = ncFile.getDim("west_east");

        GridDFMData<float> data(timeDim.getSize(), southNorthDim.getSize(), westEastDim.getSize());

        cout << "\n\tGetting time variables..." << flush;
        netCDF::NcVar yearVar  = ncFile.getVar("Year");
        netCDF::NcVar monthVar = ncFile.getVar("Month");
        netCDF::NcVar dayVar   = ncFile.getVar("Day");
        netCDF::NcVar hourVar  = ncFile.getVar("Hour");

        cout << "\n\tReading time variables..." << flush;
        yearVar.getVar(data.yearData.data());
        monthVar.getVar(data.monthData.data());
        dayVar.getVar(data.dayData.data());
        hourVar.getVar(data.hourData.data());

        cout << "\n\tClosing file..." << flush;
        ncFile.close();

        return data;
    }
    catch (netCDF::exceptions::NcException &e)
    {
        cerr << "NetCDF Error: " << e.what() << endl;
        exit(EXIT_FAILURE);
    }
}

void NelsonModel()
{
    cout << "Reading time vars + dimensions from file..." << flush;
    auto data = ReadNetCDF_TimeOnly();
    cout << "\tDone\n" << endl;

    const size_t T = data.T, N = data.N, M = data.M;
    const size_t NM = N * M;
    double bpr = 0.02179999999;

    cout << "Memory Allocation Beginning..." << flush;

    // Per-cell fuel state (size N*M, not T*N*M)
    vector<DeadFuelMoisture> OneHourFM(NM, {0.2, "One Hour"});
    vector<DeadFuelMoisture> TenHourFM(NM, {0.64, "Ten Hour"});
    vector<DeadFuelMoisture> HundredHourFM(NM, {2.0, "Hundred Hour"});
    vector<DeadFuelMoisture> ThousandHourFM(NM, {3.81, "Thousand Hour"});

    // Per-timestep input slices (size N*M)
    vector<float> tempSlice(NM), rhSlice(NM), srSlice(NM), pptSlice(NM);

    // Per-timestep output slices (size N*M)
    vector<double> oneHourMediansSlice(NM);
    vector<double> fuelTemperaturesSlice(NM);
    vector<double> tenHourMediansSlice(NM);
    vector<double> hundredHourMediansSlice(NM);
    vector<double> thousandHourMediansSlice(NM);

    cout << "\tDone" << endl;

    cout << "\nRunning on " << T << " Timesteps with a grid size of " << N << "x" << M << endl;

    // Open input NetCDF ONCE (keep open; read slabs)
    netCDF::NcFile ncFile(INPUT_FILE, netCDF::NcFile::read);

    netCDF::NcVar tVar   = ncFile.getVar("Temp");
    netCDF::NcVar rhVar  = ncFile.getVar("RH");
    netCDF::NcVar srVar  = ncFile.getVar("SR");
    netCDF::NcVar pptVar = ncFile.getVar("PPT");

    // Create output NetCDF ONCE (keep open; write slabs)
    netCDF::NcFile outputFile(OUTPUT_FILE, netCDF::NcFile::replace);

    auto timeDim       = outputFile.addDim("time", T);
    auto southNorthDim = outputFile.addDim("south_north", N);
    auto westEastDim   = outputFile.addDim("west_east", M);

    auto oneHourMediansData     = outputFile.addVar("MC1",      netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
    auto fuelTemperaturesData   = outputFile.addVar("FuelTemp", netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
    auto tenHourMediansData     = outputFile.addVar("MC10",     netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
    auto hundredHourMediansData = outputFile.addVar("MC100",    netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
    auto thousandHourMediansData= outputFile.addVar("MC1000",   netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});

    // Optional but helpful for performance when writing timestep-at-a-time:
    // chunking to {1, N, M}
    std::vector<size_t> chunks{1, N, M};
    oneHourMediansData.setChunking(netCDF::NcVar::nc_CHUNKED, chunks);
    fuelTemperaturesData.setChunking(netCDF::NcVar::nc_CHUNKED, chunks);
    tenHourMediansData.setChunking(netCDF::NcVar::nc_CHUNKED, chunks);
    hundredHourMediansData.setChunking(netCDF::NcVar::nc_CHUNKED, chunks);
    thousandHourMediansData.setChunking(netCDF::NcVar::nc_CHUNKED, chunks);

    // Raw pointers for OpenACC
    DeadFuelMoisture* oneHourFM      = OneHourFM.data();
    DeadFuelMoisture* tenHourFM      = TenHourFM.data();
    DeadFuelMoisture* hundredHourFM  = HundredHourFM.data();
    DeadFuelMoisture* thousandHourFM = ThousandHourFM.data();

    float* temp = tempSlice.data();
    float* rh   = rhSlice.data();
    float* sr   = srSlice.data();
    float* ppt  = pptSlice.data();

    double* mc1    = oneHourMediansSlice.data();
    double* fuelT  = fuelTemperaturesSlice.data();
    double* mc10   = tenHourMediansSlice.data();
    double* mc100  = hundredHourMediansSlice.data();
    double* mc1000 = thousandHourMediansSlice.data();

#pragma acc data copy(oneHourFM[0:NM], tenHourFM[0:NM], hundredHourFM[0:NM], thousandHourFM[0:NM]) \
                 create(temp[0:NM], rh[0:NM], sr[0:NM], ppt[0:NM]) \
                 create(mc1[0:NM], fuelT[0:NM], mc10[0:NM], mc100[0:NM], mc1000[0:NM])
    {
#pragma acc parallel loop
        for (size_t idx = 0; idx < NM; ++idx)
        {
            oneHourFM[idx].setAdsorptionRate(0.462252733);
            tenHourFM[idx].setAdsorptionRate(0.079548303);
            hundredHourFM[idx].setAdsorptionRate(0.06);
            thousandHourFM[idx].setAdsorptionRate(0.06);

            oneHourFM[idx].setMaximumLocalMoisture(0.35);
            tenHourFM[idx].setMaximumLocalMoisture(0.35);
            hundredHourFM[idx].setMaximumLocalMoisture(0.35);
            thousandHourFM[idx].setMaximumLocalMoisture(0.35);

            oneHourFM[idx].setMoisture(0.2);
            tenHourFM[idx].setMoisture(0.2);
            hundredHourFM[idx].setMoisture(0.2);
            thousandHourFM[idx].setMoisture(0.2);
        }

        vector<size_t> start{0, 0, 0};
        vector<size_t> count{1, N, M};

        for (size_t t = 0; t < T; ++t)
        {
            Timer timer;
            cout << "\nTimestep: " << (t + 1) << "/" << T << "..." << flush;

            double year  = data.yearData[t];
            double month = data.monthData[t];
            double day   = data.dayData[t];
            double hour  = data.hourData[t];

            start[0] = t;

            tVar.getVar(start, count, temp);
            rhVar.getVar(start, count, rh);
            srVar.getVar(start, count, sr);
            pptVar.getVar(start, count, ppt);

#pragma acc update device(temp[0:NM], rh[0:NM], sr[0:NM], ppt[0:NM])

#pragma acc parallel loop collapse(2)
            for (size_t i = 0; i < N; ++i)
            {
                for (size_t j = 0; j < M; ++j)
                {
                    const size_t idx = i * M + j;

                    double tempv = temp[idx];
                    double rhv   = rh[idx];
                    double srv   = sr[idx];
                    double pptv  = ppt[idx];

                    oneHourFM[idx].update(year, month, day, hour, 0, 0, tempv, rhv, srv, pptv, bpr, true);
                    mc1[idx]   = oneHourFM[idx].medianRadialMoisture() * 100.0;
                    fuelT[idx] = oneHourFM[idx].surfaceTemperature();

                    tenHourFM[idx].update(year, month, day, hour, 0, 0, tempv, rhv, srv, pptv, bpr, true);
                    mc10[idx] = tenHourFM[idx].medianRadialMoisture() * 100.0;

                    hundredHourFM[idx].update(year, month, day, hour, 0, 0, tempv, rhv, srv, pptv, bpr, true);
                    mc100[idx] = hundredHourFM[idx].medianRadialMoisture() * 100.0;

                    thousandHourFM[idx].update(year, month, day, hour, 0, 0, tempv, rhv, srv, pptv, bpr, true);
                    mc1000[idx] = thousandHourFM[idx].medianRadialMoisture() * 100.0;
                }
            }

#pragma acc update self(mc1[0:NM], fuelT[0:NM], mc10[0:NM], mc100[0:NM], mc1000[0:NM])

            oneHourMediansData.putVar(start, count, mc1);
            fuelTemperaturesData.putVar(start, count, fuelT);
            tenHourMediansData.putVar(start, count, mc10);
            hundredHourMediansData.putVar(start, count, mc100);
            thousandHourMediansData.putVar(start, count, mc1000);

            cout << "\tDone" << endl;
        }
    }

    ncFile.close();
    outputFile.close();
}

int main()
{
    Timer t(true);
    NelsonModel();
    return EXIT_SUCCESS;
}