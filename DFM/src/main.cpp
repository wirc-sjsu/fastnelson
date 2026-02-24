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

#pragma acc data copy(OneHourFM[0:NM], TenHourFM[0:NM], HundredHourFM[0:NM], ThousandHourFM[0:NM]) \
              create(tempSlice[0:NM], rhSlice[0:NM], srSlice[0:NM], pptSlice[0:NM]) \
              create(oneHourMediansSlice[0:NM], fuelTemperaturesSlice[0:NM], tenHourMediansSlice[0:NM], \
                     hundredHourMediansSlice[0:NM], thousandHourMediansSlice[0:NM])
    {
        // Initialize per-cell constants once
#pragma acc parallel loop
        for (size_t idx = 0; idx < NM; ++idx)
        {
            OneHourFM[idx].setAdsorptionRate(0.462252733);
            TenHourFM[idx].setAdsorptionRate(0.079548303);
            HundredHourFM[idx].setAdsorptionRate(0.06);
            ThousandHourFM[idx].setAdsorptionRate(0.06);

            OneHourFM[idx].setMaximumLocalMoisture(0.35);
            TenHourFM[idx].setMaximumLocalMoisture(0.35);
            HundredHourFM[idx].setMaximumLocalMoisture(0.35);
            ThousandHourFM[idx].setMaximumLocalMoisture(0.35);

            OneHourFM[idx].setMoisture(0.2);
            TenHourFM[idx].setMoisture(0.2);
            HundredHourFM[idx].setMoisture(0.2);
            ThousandHourFM[idx].setMoisture(0.2);
        }

        // slab spec for netCDF: [t, i, j]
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

            // Read one timestep into host slices
            tVar.getVar(start, count, tempSlice.data());
            rhVar.getVar(start, count, rhSlice.data());
            srVar.getVar(start, count, srSlice.data());
            pptVar.getVar(start, count, pptSlice.data());

            // Push slices to device
#pragma acc update device(tempSlice[0:NM], rhSlice[0:NM], srSlice[0:NM], pptSlice[0:NM])

            // Compute one timestep (write outputs into device output slices)
#pragma acc parallel loop collapse(2)
            for (size_t i = 0; i < N; ++i)
            {
                for (size_t j = 0; j < M; ++j)
                {
                    const size_t idx = i * M + j;

                    double temp = tempSlice[idx];
                    double rh   = rhSlice[idx];
                    double sr   = srSlice[idx];
                    double ppt  = pptSlice[idx];

                    OneHourFM[idx].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    oneHourMediansSlice[idx] = OneHourFM[idx].medianRadialMoisture() * 100.0;
                    fuelTemperaturesSlice[idx] = OneHourFM[idx].surfaceTemperature();

                    TenHourFM[idx].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    tenHourMediansSlice[idx] = TenHourFM[idx].medianRadialMoisture() * 100.0;

                    HundredHourFM[idx].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    hundredHourMediansSlice[idx] = HundredHourFM[idx].medianRadialMoisture() * 100.0;

                    ThousandHourFM[idx].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
                    thousandHourMediansSlice[idx] = ThousandHourFM[idx].medianRadialMoisture() * 100.0;
                }
            }

            // Bring outputs back for netCDF write
#pragma acc update self(oneHourMediansSlice[0:NM], fuelTemperaturesSlice[0:NM], tenHourMediansSlice[0:NM], \
                       hundredHourMediansSlice[0:NM], thousandHourMediansSlice[0:NM])

            // Write one timestep to output
            oneHourMediansData.putVar(start, count, oneHourMediansSlice.data());
            fuelTemperaturesData.putVar(start, count, fuelTemperaturesSlice.data());
            tenHourMediansData.putVar(start, count, tenHourMediansSlice.data());
            hundredHourMediansData.putVar(start, count, hundredHourMediansSlice.data());
            thousandHourMediansData.putVar(start, count, thousandHourMediansSlice.data());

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