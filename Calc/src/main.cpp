#include <iostream>
#include <vector>
#include <netcdf>
#include <string>
#include "nfdrs4.h"

using namespace std;

constexpr const char *INPUT_DIR = "../../data/";
constexpr const char *OUTPUT_DIR = "../../data/";



// Function to read variables from output_dfm.nc
void ReadDFMOutput(const string &filename,
                   vector<double> &oneHourMedians,
                   vector<double> &fuelTemperatures,
                   vector<double> &tenHourMedians,
                   vector<double> &hundredHourMedians,
                   vector<double> &thousandHourMedians,
                   size_t &T, size_t &N, size_t &M)
{
    cout << "Reading " << filename << endl;
    try
    {
        netCDF::NcFile dfmFile(filename, netCDF::NcFile::read);

        // Get the dimensions
        netCDF::NcDim timeDim = dfmFile.getDim("time");
        netCDF::NcDim southNorthDim = dfmFile.getDim("south_north");
        netCDF::NcDim westEastDim = dfmFile.getDim("west_east");

        T = timeDim.getSize();
        N = southNorthDim.getSize();
        M = westEastDim.getSize();

        size_t totalSize = T * N * M;

        oneHourMedians.resize(totalSize);
        fuelTemperatures.resize(totalSize);
        tenHourMedians.resize(totalSize);
        hundredHourMedians.resize(totalSize);
        thousandHourMedians.resize(totalSize);

        // Get the variables
        netCDF::NcVar oneHourMediansVar = dfmFile.getVar("oneHourMedians");
        netCDF::NcVar fuelTemperaturesVar = dfmFile.getVar("fuelTemperatures");
        netCDF::NcVar tenHourMediansVar = dfmFile.getVar("tenHourMedians");
        netCDF::NcVar hundredHourMediansVar = dfmFile.getVar("hundredHourMedians");
        netCDF::NcVar thousandHourMediansVar = dfmFile.getVar("thousandHourMedians");

        // Read the data
        oneHourMediansVar.getVar(&oneHourMedians[0]);
        fuelTemperaturesVar.getVar(&fuelTemperatures[0]);
        tenHourMediansVar.getVar(&tenHourMedians[0]);
        hundredHourMediansVar.getVar(&hundredHourMedians[0]);
        thousandHourMediansVar.getVar(&thousandHourMedians[0]);

        dfmFile.close();
        cout << "Done\n"
             << endl;
    }
    catch (netCDF::exceptions::NcException &e)
    {
        cerr << "NetCDF Error while reading " << filename << ": " << e.what() << endl;
        exit(EXIT_FAILURE);
    }
}

// Function to read variables from output_lfm.nc
void ReadLFMOutput(const string &filename,
                   vector<double> &woodyFM,
                   vector<double> &herbaceousFM,
                   size_t &T, size_t &N, size_t &M)
{
    try
    {
        netCDF::NcFile lfmFile(filename, netCDF::NcFile::read);

        // Get the dimensions
        netCDF::NcDim timeDim = lfmFile.getDim("time");
        netCDF::NcDim southNorthDim = lfmFile.getDim("south_north");
        netCDF::NcDim westEastDim = lfmFile.getDim("west_east");

        T = timeDim.getSize();
        N = southNorthDim.getSize();
        M = westEastDim.getSize();

        size_t totalSize = T * N * M;

        woodyFM.resize(totalSize);
        herbaceousFM.resize(totalSize);

        // Get the variables
        netCDF::NcVar woodyFMVar = lfmFile.getVar("woodyFM");
        netCDF::NcVar herbaceousFMVar = lfmFile.getVar("herbaceousFM");

        // Read the data
        woodyFMVar.getVar(&woodyFM[0]);
        herbaceousFMVar.getVar(&herbaceousFM[0]);

        lfmFile.close();
        cout << "Done\n"
             << endl;
    }
    catch (netCDF::exceptions::NcException &e)
    {
        cerr << "NetCDF Error while reading " << filename << ": " << e.what() << endl;
        exit(EXIT_FAILURE);
    }
}

// Function to read variables from input_calc.nc
void ReadCalcInput(const string &filename,
                   vector<double> &windSpeed,
                   vector<int> &slopeClass,
                   size_t &T, size_t &N, size_t &M)
{
    try
    {
        netCDF::NcFile calcFile(filename, netCDF::NcFile::read);

        // Get the dimensions
        netCDF::NcDim timeDim = calcFile.getDim("time");
        netCDF::NcDim southNorthDim = calcFile.getDim("south_north");
        netCDF::NcDim westEastDim = calcFile.getDim("west_east");

        T = timeDim.getSize();
        N = southNorthDim.getSize();
        M = westEastDim.getSize();

        size_t totalSize = T * N * M;

        windSpeed.resize(totalSize);
        slopeClass.resize(totalSize);

        // Get the variables
        netCDF::NcVar windSpeedVar = calcFile.getVar("windSpeed");
        netCDF::NcVar slopeClassVar = calcFile.getVar("slopeClass");

        // Read the data
        windSpeedVar.getVar(&windSpeed[0]);
        slopeClassVar.getVar(&slopeClass[0]);

        calcFile.close();
        cout << "Done\n"
             << endl;
    }
    catch (netCDF::exceptions::NcException &e)
    {
        cerr << "NetCDF Error while reading " << filename << ": " << e.what() << endl;
        exit(EXIT_FAILURE);
    }
}

int main()
{
    size_t T_dfm, N_dfm, M_dfm;
    size_t T_lfm, N_lfm, M_lfm;
    size_t T_calc, N_calc, M_calc;

    vector<double> oneHourMedians;
    vector<double> fuelTemperatures;
    vector<double> tenHourMedians;
    vector<double> hundredHourMedians;
    vector<double> thousandHourMedians;

    vector<double> woodyFM;
    vector<double> herbaceousFM;

    vector<double> windSpeed;
    vector<int> slopeClass;

    // Read data from output_dfm.nc
    ReadDFMOutput(INPUT_DIR + string("output_dfm.nc"), oneHourMedians, fuelTemperatures, tenHourMedians, hundredHourMedians, thousandHourMedians, T_dfm, N_dfm, M_dfm);

    // Read data from output_lfm.nc
    ReadLFMOutput(INPUT_DIR + string("output_lfm.nc"), woodyFM, herbaceousFM, T_lfm, N_lfm, M_lfm);

    // Read data from input_calc.nc
    ReadCalcInput(INPUT_DIR + string("input_calc.nc"), windSpeed, slopeClass, T_calc, N_calc, M_calc);

    // TODO: Check if dimensions of input data match??
    if (T_dfm != T_lfm || T_dfm != T_calc || N_dfm != N_lfm || N_dfm != N_calc || M_dfm != M_lfm || M_dfm != M_calc)
    {
        cerr << "Error: Dimensions of input data do not match." << endl;
        return EXIT_FAILURE;
    }

    size_t T = T_dfm;
    size_t N = N_dfm;
    size_t M = M_dfm;

    size_t totalSize = T * N * M;
    vector<NFDRS4> nfdrs(totalSize);

    vector<double> fSC(totalSize), fERC(totalSize), fBI(totalSize), fIC(totalSize);

    for (size_t t = 0; t < T; ++t)
    {
        for (size_t i = 0; i < N; ++i)
        {
            for (size_t j = 0; j < M; ++j)
            {
                size_t index = t * N * M + i * M + j;

                // Get the input variables
                double MC1 = oneHourMedians[index];
                double MC10 = tenHourMedians[index];
                double MC100 = hundredHourMedians[index];
                double MC1000 = thousandHourMedians[index];
                double FuelTemperature = fuelTemperatures[index];

                double MCWOOD = woodyFM[index];
                double MCHERB = herbaceousFM[index];

                nfdrs[index].iSetFuelMoistures(MC1, MC10, MC100, MC1000, MCWOOD, MCHERB, FuelTemperature);

                double WS = windSpeed[index];
                int SlopeClass = slopeClass[index];

	            nfdrs[index].iCalcIndexes((int)WS, SlopeClass, &fSC[index], &fERC[index], &fBI[index], &fIC[index]);
            }
        }
    }

    // Write outputs to a NetCDF file or process further

    return EXIT_SUCCESS;
}
