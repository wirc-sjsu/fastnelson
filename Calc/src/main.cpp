#include <iostream>
#include <vector>
#include <netcdf>
#include <string>
#include "nfdrs4.h"

using namespace std;

constexpr const char *INPUT_DIR = "../../data/";
constexpr const char *OUTPUT_DIR = "../../data/";
constexpr const int m_regObsHour = 13;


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
        netCDF::NcVar oneHourMediansVar = dfmFile.getVar("MC1");
        netCDF::NcVar fuelTemperaturesVar = dfmFile.getVar("FuelTemp");
        netCDF::NcVar tenHourMediansVar = dfmFile.getVar("MC10");
        netCDF::NcVar hundredHourMediansVar = dfmFile.getVar("MC100");
        netCDF::NcVar thousandHourMediansVar = dfmFile.getVar("MC1000");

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
                   vector<double> &gsi,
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
        gsi.resize(totalSize);

        // Get the variables
        netCDF::NcVar woodyFMVar = lfmFile.getVar("MCWOOD");
        netCDF::NcVar herbaceousFMVar = lfmFile.getVar("MCHERB");
        netCDF::NcVar gsiVar = lfmFile.getVar("GSI");

        // Read the data
        woodyFMVar.getVar(&woodyFM[0]);
        herbaceousFMVar.getVar(&herbaceousFM[0]);
        gsiVar.getVar(&gsi[0]);

        lfmFile.close();
        cout << "Done\n" << endl;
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
                   vector<int> &hour,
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
        hour.resize(totalSize);

        // Get the variables
        netCDF::NcVar windSpeedVar = calcFile.getVar("windSpeed");
        netCDF::NcVar slopeClassVar = calcFile.getVar("slopeClass");
        netCDF::NcVar hourVar = calcFile.getVar("Hour");

        // Read the data
        windSpeedVar.getVar(&windSpeed[0]);
        slopeClassVar.getVar(&slopeClass[0]);
        hourVar.getVar(&hour[0]);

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

void ReadLFMInput(const string &filename,
                    vector<double> &prec24,
                    vector<double> &maxTemp,
                    vector<double> &annAvgPrec,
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

        prec24.resize(totalSize);
        maxTemp.resize(totalSize);
        annAvgPrec.resize(totalSize);

        // Get the variables
        netCDF::NcVar prec24Var = lfmFile.getVar("PPT24");
        netCDF::NcVar maxTempVar = lfmFile.getVar("MaxTemp");
        netCDF::NcVar annAvgPrecVar = lfmFile.getVar("AnnAvgPrec");

        // Read the data
        prec24Var.getVar(&prec24[0]);
        maxTempVar.getVar(&maxTemp[0]);
        annAvgPrecVar.getVar(&annAvgPrec[0]);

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

int main()
{
    size_t T_dfm, N_dfm, M_dfm;
    size_t T_lfm, N_lfm, M_lfm;
    size_t T_calc, N_calc, M_calc;
    size_t T_lfm_input, N_lfm_input, M_lfm_input;

    // output_dfm.nc variables
    vector<double> oneHourMedians;
    vector<double> fuelTemperatures;
    vector<double> tenHourMedians;
    vector<double> hundredHourMedians;
    vector<double> thousandHourMedians;

    // output_lfm.nc variables
    vector<double> woodyFM;
    vector<double> herbaceousFM;
    vector<double> gsi;

    // input_calc.nc variables
    vector<double> windSpeed;
    vector<int> slopeClass;
    vector<int> hour;

    // input_lfm.nc variables
    vector<double> prec24;
    vector<double> maxTemp;
    vector<double> annAvgPrec;

    // Read data from output_dfm.nc
    ReadDFMOutput(INPUT_DIR + string("output_dfm.nc"), oneHourMedians, fuelTemperatures, tenHourMedians, hundredHourMedians, thousandHourMedians, T_dfm, N_dfm, M_dfm);

    // Read data from output_lfm.nc
    ReadLFMOutput(INPUT_DIR + string("output_lfm.nc"), woodyFM, herbaceousFM, gsi, T_lfm, N_lfm, M_lfm);

    // Read data from input_calc.nc
    ReadCalcInput(INPUT_DIR + string("input_calc.nc"), windSpeed, slopeClass, hour, T_calc, N_calc, M_calc);

    // Read data from input_lfm.nc
    ReadLFMInput(INPUT_DIR + string("input_lfm.nc"), prec24, maxTemp, annAvgPrec, T_lfm_input, N_lfm_input, M_lfm_input);

    if ((T_dfm / 24) != T_lfm || N_dfm != N_lfm || M_dfm != M_lfm)
    {
        cerr << "Error: output_dfm.nc and output_lfm.nc dimensions don't match." << endl;
        return EXIT_FAILURE;
    }

    if (T_dfm != T_calc || N_dfm != N_calc || M_dfm != M_calc)
    {
        cerr << "Error: output_dfm.nc and input_calc.nc dimensions don't match." << endl;
        return EXIT_FAILURE;
    }

    if ((T_dfm / 24) != T_lfm_input || N_dfm != N_lfm_input || M_dfm != M_lfm_input)
    {
        cerr << "Error: output_dfm.nc and input_lfm.nc dimensions don't match." << endl;
        return EXIT_FAILURE;
    }

    const size_t& T = T_dfm;
    const size_t& N = N_dfm;
    const size_t& M = M_dfm;

    size_t totalSize = T * N * M;
    vector<NFDRS4> nfdrs(totalSize);

    vector<double> fSC(totalSize), fERC(totalSize), fBI(totalSize), fIC(totalSize), KBDI(totalSize);

    for (size_t t = 0; t < T; ++t)
    {
        for (size_t i = 0; i < N; ++i)
        {
            for (size_t j = 0; j < M; ++j)
            {
                int day = t / 4;
                size_t index = t * N * M + i * M + j;
                size_t day_index = day * N * M + i * M + j;

                // output_dfm.nc variables
                double MC1 = oneHourMedians[index];
                double MC10 = tenHourMedians[index];
                double MC100 = hundredHourMedians[index];
                double MC1000 = thousandHourMedians[index];
                double FuelTemperature = fuelTemperatures[index];
                
                // output_lfm.nc variables
                double MCWOOD = woodyFM[day_index];
                double MCHERB = herbaceousFM[day_index];

                // input_calc.nc variables
                double WS = windSpeed[index];
                int SlopeClass = slopeClass[index];
                int Hour = hour[index];

                // input_lfm.nc variables
                double PrecipAmt = prec24[day_index];
                double MaxTemp = maxTemp[day_index];
                double AnnAvgPrec = annAvgPrec[day_index];

                if (Hour == m_regObsHour)
                {
                    nfdrs[index].YKBDI = nfdrs[index].iCalcKBDI(PrecipAmt, MaxTemp, nfdrs[index].CummPrecip, nfdrs[index].YKBDI, AnnAvgPrec);
                }
                KBDI[index] = nfdrs[index].YKBDI;
                nfdrs[index].iSetFuelMoistures(MC1, MC10, MC100, MC1000, MCWOOD, MCHERB, FuelTemperature);
	            nfdrs[index].iCalcIndexes((int)WS, SlopeClass, &fSC[index], &fERC[index], &fBI[index], &fIC[index]);   
            }
        }
    }

    // Write outputs to a NetCDF file or process further

    return EXIT_SUCCESS;
}
