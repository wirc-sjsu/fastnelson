#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <netcdf>

#include "deadfuelmoisture.h"
#include "timer.h"

using namespace std;

constexpr const char* INPUT_FILE  = "../../data/input_dfm.nc";
constexpr const char* OUTPUT_FILE = "../../data/output_dfm.nc";
constexpr const char* DEFAULT_STATE_FILE = "../../data/dfm_state.nc";

constexpr size_t FUEL_CLASSES = 4;
constexpr size_t STATE_ROW_CHUNK = 32;

struct NelsonStateFile
{
    size_t restartTimestep = 0;
    size_t N = 0;
    size_t M = 0;
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    int second = 0;
};

enum class RestartMode
{
    SavedIndex,
    FirstInput,
    AfterStateTime
};

enum class ModelParameter
{
    AdsorptionRate,
    DesorptionRate,
    DiffusivitySteps,
    MaximumLocalMoisture,
    MoistureSteps,
    PlanarHeatTransferRate,
    RainfallRunoffFactor,
    StickDensity,
    StickLength,
    StickNodes,
    WaterFilmContribution,
    AllowRainfall2,
    AllowRainstorm,
    PertubateColumn,
    RampRai0,
    RandomSeed
};

void RequireVar(const netCDF::NcVar& var, const string& name)
{
    if (var.isNull())
    {
        throw runtime_error("Missing NetCDF variable: " + name);
    }
}

void ConfigureFuel(vector<DeadFuelMoisture>& oneHour,
                   vector<DeadFuelMoisture>& tenHour,
                   vector<DeadFuelMoisture>& hundredHour,
                   vector<DeadFuelMoisture>& thousandHour)
{
    // Keep constructor-derived model defaults unless the user overrides them
    // with a constant config file or spatial NetCDF parameter file.
}

void InitializeMoisture(vector<DeadFuelMoisture>& oneHour,
                        vector<DeadFuelMoisture>& tenHour,
                        vector<DeadFuelMoisture>& hundredHour,
                        vector<DeadFuelMoisture>& thousandHour)
{
    const size_t NM = oneHour.size();
    for (size_t idx = 0; idx < NM; ++idx)
    {
        oneHour[idx].setMoisture(0.2);
        tenHour[idx].setMoisture(0.2);
        hundredHour[idx].setMoisture(0.2);
        thousandHour[idx].setMoisture(0.2);
    }
}

array<vector<DeadFuelMoisture>*, FUEL_CLASSES> FuelClasses(vector<DeadFuelMoisture>& oneHour,
                                                            vector<DeadFuelMoisture>& tenHour,
                                                            vector<DeadFuelMoisture>& hundredHour,
                                                            vector<DeadFuelMoisture>& thousandHour)
{
    return {&oneHour, &tenHour, &hundredHour, &thousandHour};
}

string Trim(const string& value)
{
    const size_t begin = value.find_first_not_of(" \t\r\n");
    if (begin == string::npos)
    {
        return "";
    }
    const size_t end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

string NormalizeName(string value)
{
    value = Trim(value);
    for (char& c : value)
    {
        c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        if (c == '-' || c == ' ')
        {
            c = '_';
        }
    }
    return value;
}

int FuelClassIndex(const string& rawName)
{
    const string name = NormalizeName(rawName);
    if (name == "one_hour" || name == "onehour" || name == "mc1" || name == "1h")
    {
        return 0;
    }
    if (name == "ten_hour" || name == "tenhour" || name == "mc10" || name == "10h")
    {
        return 1;
    }
    if (name == "hundred_hour" || name == "hundredhour" || name == "mc100" || name == "100h")
    {
        return 2;
    }
    if (name == "thousand_hour" || name == "thousandhour" || name == "mc1000" || name == "1000h")
    {
        return 3;
    }
    if (name == "all" || name == "*")
    {
        return -1;
    }
    return -2;
}

ModelParameter ParseModelParameter(const string& rawParameter)
{
    const string parameter = NormalizeName(rawParameter);
    if (parameter == "adsorption_rate") return ModelParameter::AdsorptionRate;
    if (parameter == "desorption_rate") return ModelParameter::DesorptionRate;
    if (parameter == "diffusivity_steps") return ModelParameter::DiffusivitySteps;
    if (parameter == "maximum_local_moisture" || parameter == "maximum_local_fuel_moisture" || parameter == "local_max_moisture") return ModelParameter::MaximumLocalMoisture;
    if (parameter == "moisture_steps") return ModelParameter::MoistureSteps;
    if (parameter == "planar_heat_transfer_rate" || parameter == "heat_planar_transfer_rate") return ModelParameter::PlanarHeatTransferRate;
    if (parameter == "rainfall_runoff_factor") return ModelParameter::RainfallRunoffFactor;
    if (parameter == "stick_density") return ModelParameter::StickDensity;
    if (parameter == "stick_length") return ModelParameter::StickLength;
    if (parameter == "stick_nodes") return ModelParameter::StickNodes;
    if (parameter == "water_film_contribution") return ModelParameter::WaterFilmContribution;
    if (parameter == "allow_rainfall2") return ModelParameter::AllowRainfall2;
    if (parameter == "allow_rainstorm") return ModelParameter::AllowRainstorm;
    if (parameter == "pertubate_column" || parameter == "perturbate_column" || parameter == "perturb_column") return ModelParameter::PertubateColumn;
    if (parameter == "ramp_rai0") return ModelParameter::RampRai0;
    if (parameter == "random_seed") return ModelParameter::RandomSeed;
    throw invalid_argument("Unknown model parameter '" + rawParameter + "'.");
}

void ApplyParameter(DeadFuelMoisture& fuel, ModelParameter parameter, double value)
{
    switch (parameter)
    {
    case ModelParameter::AdsorptionRate:
        fuel.setAdsorptionRate(value);
        break;
    case ModelParameter::DesorptionRate:
        fuel.setDesorptionRate(value);
        break;
    case ModelParameter::DiffusivitySteps:
        fuel.setDiffusivitySteps(static_cast<int>(value));
        break;
    case ModelParameter::MaximumLocalMoisture:
        fuel.setMaximumLocalMoisture(value);
        break;
    case ModelParameter::MoistureSteps:
        fuel.setMoistureSteps(static_cast<int>(value));
        break;
    case ModelParameter::PlanarHeatTransferRate:
        fuel.setPlanarHeatTransferRate(value);
        break;
    case ModelParameter::RainfallRunoffFactor:
        fuel.setRainfallRunoffFactor(value);
        break;
    case ModelParameter::StickDensity:
        fuel.setStickDensity(value);
        break;
    case ModelParameter::StickLength:
        fuel.setStickLength(value);
        break;
    case ModelParameter::StickNodes:
        fuel.setStickNodes(static_cast<int>(value));
        break;
    case ModelParameter::WaterFilmContribution:
        fuel.setWaterFilmContribution(value);
        break;
    case ModelParameter::AllowRainfall2:
        fuel.setAllowRainfall2(value != 0.0);
        break;
    case ModelParameter::AllowRainstorm:
        fuel.setAllowRainstorm(value != 0.0);
        break;
    case ModelParameter::PertubateColumn:
        fuel.setPertubateColumn(value != 0.0);
        break;
    case ModelParameter::RampRai0:
        fuel.setRampRai0(value != 0.0);
        break;
    case ModelParameter::RandomSeed:
        fuel.setRandomSeed(static_cast<int>(value));
        break;
    }
}

void ApplyParameter(DeadFuelMoisture& fuel, const string& rawParameter, double value)
{
    ApplyParameter(fuel, ParseModelParameter(rawParameter), value);
}

bool RequiresStickReinitialization(ModelParameter parameter)
{
    return parameter == ModelParameter::PlanarHeatTransferRate
        || parameter == ModelParameter::StickDensity
        || parameter == ModelParameter::StickLength
        || parameter == ModelParameter::StickNodes
        || parameter == ModelParameter::WaterFilmContribution;
}

void ReinitializeFuelSticks(vector<DeadFuelMoisture>& oneHour,
                            vector<DeadFuelMoisture>& tenHour,
                            vector<DeadFuelMoisture>& hundredHour,
                            vector<DeadFuelMoisture>& thousandHour)
{
    auto fuels = FuelClasses(oneHour, tenHour, hundredHour, thousandHour);
    for (auto* fuelClass : fuels)
    {
        for (DeadFuelMoisture& fuel : *fuelClass)
        {
            fuel.initializeStick();
        }
    }
}

void ApplyParameterToFuelClass(vector<DeadFuelMoisture>& fuelClass, ModelParameter parameter, double value)
{
    for (DeadFuelMoisture& fuel : fuelClass)
    {
        ApplyParameter(fuel, parameter, value);
    }
}

bool ApplyConstantModelParameters(const string& filename,
                                  vector<DeadFuelMoisture>& oneHour,
                                  vector<DeadFuelMoisture>& tenHour,
                                  vector<DeadFuelMoisture>& hundredHour,
                                  vector<DeadFuelMoisture>& thousandHour)
{
    if (filename.empty())
    {
        return false;
    }

    auto fuels = FuelClasses(oneHour, tenHour, hundredHour, thousandHour);
    ifstream input(filename);
    if (!input)
    {
        throw runtime_error("Unable to open model parameter config file: " + filename);
    }

    bool needsReinitialize = false;
    string line;
    while (getline(input, line))
    {
        const size_t comment = line.find_first_of("#;");
        if (comment != string::npos)
        {
            line = line.substr(0, comment);
        }
        line = Trim(line);
        if (line.empty())
        {
            continue;
        }

        const size_t equals = line.find('=');
        if (equals == string::npos)
        {
            throw invalid_argument("Invalid model parameter config line: " + line);
        }

        string key = NormalizeName(line.substr(0, equals));
        const double value = stod(Trim(line.substr(equals + 1)));
        int fuelIdx = -1;
        string parameter = key;

        const size_t dot = key.find('.');
        if (dot != string::npos)
        {
            const string first = key.substr(0, dot);
            const string second = key.substr(dot + 1);
            const int maybeFuel = FuelClassIndex(first);
            if (maybeFuel != -2)
            {
                fuelIdx = maybeFuel;
                parameter = second;
            }
            else
            {
                const int maybeFuelSecond = FuelClassIndex(second);
                if (maybeFuelSecond == -2)
                {
                    throw invalid_argument("Invalid fuel class in model parameter config key: " + key);
                }
                fuelIdx = maybeFuelSecond;
                parameter = first;
            }
        }

        const ModelParameter modelParameter = ParseModelParameter(parameter);
        needsReinitialize = needsReinitialize || RequiresStickReinitialization(modelParameter);
        if (fuelIdx == -1)
        {
            for (auto* fuelClass : fuels)
            {
                ApplyParameterToFuelClass(*fuelClass, modelParameter, value);
            }
        }
        else
        {
            ApplyParameterToFuelClass(*fuels[fuelIdx], modelParameter, value);
        }
    }
    return needsReinitialize;
}

void ApplySpatialVariable(
    netCDF::NcFile& parameterFile,
    const string& variableName,
    ModelParameter parameter,
    size_t expectedN,
    size_t expectedM,
    array<vector<DeadFuelMoisture>*, FUEL_CLASSES>& fuels)
{
    netCDF::NcVar var = parameterFile.getVar(variableName);
    if (var.isNull())
    {
        return;
    }

    const vector<netCDF::NcDim> dims = var.getDims();
    vector<float> values;

    if (dims.size() == 2)
    {
        if (dims[0].getSize() != expectedN || dims[1].getSize() != expectedM)
        {
            throw runtime_error("Model parameter variable '" + variableName + "' has incompatible dimensions.");
        }
        values.resize(expectedN * expectedM);
        var.getVar(values.data());
        for (auto* fuelClass : fuels)
        {
            for (size_t idx = 0; idx < values.size(); ++idx)
            {
                ApplyParameter((*fuelClass)[idx], parameter, values[idx]);
            }
        }
    }
    else if (dims.size() == 3)
    {
        if (dims[0].getSize() != FUEL_CLASSES || dims[1].getSize() != expectedN || dims[2].getSize() != expectedM)
        {
            throw runtime_error("Model parameter variable '" + variableName + "' has incompatible dimensions.");
        }
        values.resize(FUEL_CLASSES * expectedN * expectedM);
        var.getVar(values.data());
        const size_t NM = expectedN * expectedM;
        for (size_t fuelIdx = 0; fuelIdx < FUEL_CLASSES; ++fuelIdx)
        {
            for (size_t idx = 0; idx < NM; ++idx)
            {
                ApplyParameter((*fuels[fuelIdx])[idx], parameter, values[fuelIdx * NM + idx]);
            }
        }
    }
    else
    {
        throw runtime_error("Model parameter variable '" + variableName + "' must have dimensions (south_north, west_east) or (fuel_class, south_north, west_east).");
    }
}

bool ApplySpatialModelParameters(
    const string& filename,
    size_t expectedN,
    size_t expectedM,
    vector<DeadFuelMoisture>& oneHour,
    vector<DeadFuelMoisture>& tenHour,
    vector<DeadFuelMoisture>& hundredHour,
    vector<DeadFuelMoisture>& thousandHour)
{
    if (filename.empty())
    {
        return false;
    }

    auto fuels = FuelClasses(oneHour, tenHour, hundredHour, thousandHour);
    netCDF::NcFile parameterFile(filename, netCDF::NcFile::read);
    const vector<pair<string, ModelParameter>> variables = {
        {"adsorption_rate", ModelParameter::AdsorptionRate},
        {"desorption_rate", ModelParameter::DesorptionRate},
        {"diffusivity_steps", ModelParameter::DiffusivitySteps},
        {"maximum_local_moisture", ModelParameter::MaximumLocalMoisture},
        {"maximum_local_fuel_moisture", ModelParameter::MaximumLocalMoisture},
        {"moisture_steps", ModelParameter::MoistureSteps},
        {"planar_heat_transfer_rate", ModelParameter::PlanarHeatTransferRate},
        {"heat_planar_transfer_rate", ModelParameter::PlanarHeatTransferRate},
        {"rainfall_runoff_factor", ModelParameter::RainfallRunoffFactor},
        {"stick_density", ModelParameter::StickDensity},
        {"stick_length", ModelParameter::StickLength},
        {"stick_nodes", ModelParameter::StickNodes},
        {"water_film_contribution", ModelParameter::WaterFilmContribution},
        {"allow_rainfall2", ModelParameter::AllowRainfall2},
        {"allow_rainstorm", ModelParameter::AllowRainstorm},
        {"pertubate_column", ModelParameter::PertubateColumn},
        {"perturbate_column", ModelParameter::PertubateColumn},
        {"ramp_rai0", ModelParameter::RampRai0},
        {"random_seed", ModelParameter::RandomSeed}
    };

    bool needsReinitialize = false;
    for (const auto& variable : variables)
    {
        netCDF::NcVar var = parameterFile.getVar(variable.first);
        if (var.isNull())
        {
            continue;
        }
        needsReinitialize = needsReinitialize || RequiresStickReinitialization(variable.second);
        ApplySpatialVariable(parameterFile, variable.first, variable.second, expectedN, expectedM, fuels);
    }
    return needsReinitialize;
}


string StateFilenameForTimestep(const string& stateFileTemplate, size_t completedTimestep)
{
    const size_t timestepNumber = completedTimestep + 1;
    const size_t placeholder = stateFileTemplate.find("{step}");

    ostringstream step;
    step << setw(6) << setfill('0') << timestepNumber;

    if (placeholder != string::npos)
    {
        string filename = stateFileTemplate;
        filename.replace(placeholder, 6, step.str());
        return filename;
    }

    const size_t slash = stateFileTemplate.find_last_of("/\\");
    const size_t dot = stateFileTemplate.find_last_of('.');
    const bool hasExtension = dot != string::npos && (slash == string::npos || dot > slash);

    if (!hasExtension)
    {
        return stateFileTemplate + "_step" + step.str() + ".nc";
    }

    return stateFileTemplate.substr(0, dot) + "_step" + step.str() + stateFileTemplate.substr(dot);
}

bool ShouldSaveState(size_t completedTimestep, size_t totalTimesteps, size_t saveStateInterval)
{
    if (saveStateInterval == 0)
    {
        return false;
    }

    const size_t timestepNumber = completedTimestep + 1;
    return timestepNumber % saveStateInterval == 0 || timestepNumber == totalTimesteps;
}

template <typename TVal>
struct GridDFMData
{
    size_t T, N, M; // T timesteps, NxM grid
    vector<TVal> yearData, monthData, dayData, hourData;

    explicit GridDFMData(size_t T, size_t N, size_t M): 
        T(T), N(N), M(M), yearData(T), monthData(T), 
        dayData(T), hourData(T)
    {}
};

RestartMode ParseRestartMode(const string& restartMode)
{
    if (restartMode == "saved_index")
    {
        return RestartMode::SavedIndex;
    }
    if (restartMode == "first")
    {
        return RestartMode::FirstInput;
    }
    if (restartMode == "after_state_time")
    {
        return RestartMode::AfterStateTime;
    }

    throw invalid_argument("Unknown restart mode '" + restartMode + "'. Expected saved_index, first, or after_state_time.");
}

long long TimestampKey(int year, int month, int day, int hour, int minute = 0, int second = 0)
{
    return static_cast<long long>(year) * 10000000000LL
        + static_cast<long long>(month) * 100000000LL
        + static_cast<long long>(day) * 1000000LL
        + static_cast<long long>(hour) * 10000LL
        + static_cast<long long>(minute) * 100LL
        + static_cast<long long>(second);
}

template <typename TVal>
size_t FindFirstTimestepAfterStateTime(const GridDFMData<TVal>& data, const NelsonStateFile& stateMetadata)
{
    const long long stateTime = TimestampKey(
        stateMetadata.year,
        stateMetadata.month,
        stateMetadata.day,
        stateMetadata.hour,
        stateMetadata.minute,
        stateMetadata.second
    );

    for (size_t t = 0; t < data.T; ++t)
    {
        const long long inputTime = TimestampKey(
            static_cast<int>(data.yearData[t]),
            static_cast<int>(data.monthData[t]),
            static_cast<int>(data.dayData[t]),
            static_cast<int>(data.hourData[t])
        );
        if (inputTime > stateTime)
        {
            return t;
        }
    }

    throw runtime_error("No input timestep occurs after the timestamp stored in the restart state file.");
}

template <typename TVal>
size_t ResolveRestartTimestep(const GridDFMData<TVal>& data, const NelsonStateFile& stateMetadata, RestartMode restartMode)
{
    size_t restartTimestep = stateMetadata.restartTimestep;

    switch (restartMode)
    {
    case RestartMode::SavedIndex:
        restartTimestep = stateMetadata.restartTimestep;
        break;
    case RestartMode::FirstInput:
        restartTimestep = 0;
        break;
    case RestartMode::AfterStateTime:
        restartTimestep = FindFirstTimestepAfterStateTime(data, stateMetadata);
        break;
    }

    if (restartTimestep > data.T)
    {
        throw runtime_error("Restart timestep is beyond the end of the input file.");
    }
    return restartTimestep;
}




void SaveNelsonState(
    const string& filename,
    size_t completedTimestep,
    size_t N,
    size_t M,
    vector<DeadFuelMoisture>& oneHour,
    vector<DeadFuelMoisture>& tenHour,
    vector<DeadFuelMoisture>& hundredHour,
    vector<DeadFuelMoisture>& thousandHour)
{
    auto fuels = FuelClasses(oneHour, tenHour, hundredHour, thousandHour);
    const size_t rowChunk = min(STATE_ROW_CHUNK, N);
    vector<int> nodeCounts(FUEL_CLASSES, 0);

    for (size_t fuelIdx = 0; fuelIdx < FUEL_CLASSES; ++fuelIdx)
    {
        nodeCounts[fuelIdx] = (*fuels[fuelIdx])[0].stickNodes();
    }
    const size_t maxNodes = *max_element(nodeCounts.begin(), nodeCounts.end());

    DFMCalcState firstState;
    oneHour[0].GetStateMetadata(firstState);

    netCDF::NcFile stateFile(filename, netCDF::NcFile::replace);
    stateFile.putAtt("description", "Nelson dead-fuel moisture restart state");
    stateFile.putAtt("completed_timestep", netCDF::ncInt64, static_cast<long long>(completedTimestep));

    auto fuelDim = stateFile.addDim("fuel_class", FUEL_CLASSES);
    auto nodeDim = stateFile.addDim("node", maxNodes);
    auto southNorthDim = stateFile.addDim("south_north", N);
    auto westEastDim = stateFile.addDim("west_east", M);

    vector<netCDF::NcDim> fuelDims{fuelDim};
    vector<netCDF::NcDim> gridDims{southNorthDim, westEastDim};
    vector<netCDF::NcDim> radialDims{fuelDim, nodeDim, southNorthDim, westEastDim};

    auto nodeCountVar = stateFile.addVar("node_count", netCDF::ncInt, fuelDims);
    auto jdayVar = stateFile.addVar("jday", netCDF::ncInt);
    auto yearVar = stateFile.addVar("year", netCDF::ncInt);
    auto monthVar = stateFile.addVar("month", netCDF::ncInt);
    auto dayVar = stateFile.addVar("day", netCDF::ncInt);
    auto hourVar = stateFile.addVar("hour", netCDF::ncInt);
    auto minuteVar = stateFile.addVar("minute", netCDF::ncInt);
    auto secondVar = stateFile.addVar("second", netCDF::ncInt);
    auto obstimeVar = stateFile.addVar("obstime", netCDF::ncInt64);
    auto updatesVar = stateFile.addVar("updates", netCDF::ncInt64);
    auto bp1Var = stateFile.addVar("bp1", netCDF::ncFloat, gridDims);
    auto ha1Var = stateFile.addVar("ha1", netCDF::ncFloat, gridDims);
    auto rc1Var = stateFile.addVar("rc1", netCDF::ncFloat, gridDims);
    auto sv1Var = stateFile.addVar("sv1", netCDF::ncFloat, gridDims);
    auto ta1Var = stateFile.addVar("ta1", netCDF::ncFloat, gridDims);
    auto rdurVar = stateFile.addVar("rdur", netCDF::ncFloat, gridDims);
    auto ra1Var = stateFile.addVar("ra1", netCDF::ncFloat, gridDims);
    auto tVar = stateFile.addVar("nodal_temperature", netCDF::ncFloat, radialDims);
    auto sVar = stateFile.addVar("nodal_saturation", netCDF::ncFloat, radialDims);
    auto dVar = stateFile.addVar("nodal_diffusivity", netCDF::ncFloat, radialDims);
    auto wVar = stateFile.addVar("nodal_moisture", netCDF::ncFloat, radialDims);

    vector<size_t> gridChunks{rowChunk, M};
    vector<size_t> radialChunks{1, maxNodes, rowChunk, M};
    bp1Var.setChunking(netCDF::NcVar::nc_CHUNKED, gridChunks);
    ha1Var.setChunking(netCDF::NcVar::nc_CHUNKED, gridChunks);
    rc1Var.setChunking(netCDF::NcVar::nc_CHUNKED, gridChunks);
    sv1Var.setChunking(netCDF::NcVar::nc_CHUNKED, gridChunks);
    ta1Var.setChunking(netCDF::NcVar::nc_CHUNKED, gridChunks);
    rdurVar.setChunking(netCDF::NcVar::nc_CHUNKED, gridChunks);
    ra1Var.setChunking(netCDF::NcVar::nc_CHUNKED, gridChunks);
    tVar.setChunking(netCDF::NcVar::nc_CHUNKED, radialChunks);
    sVar.setChunking(netCDF::NcVar::nc_CHUNKED, radialChunks);
    dVar.setChunking(netCDF::NcVar::nc_CHUNKED, radialChunks);
    wVar.setChunking(netCDF::NcVar::nc_CHUNKED, radialChunks);

    int scalarInt = firstState.m_JDay;
    jdayVar.putVar(&scalarInt);
    scalarInt = firstState.m_Year;
    yearVar.putVar(&scalarInt);
    scalarInt = firstState.m_Month;
    monthVar.putVar(&scalarInt);
    scalarInt = firstState.m_Day;
    dayVar.putVar(&scalarInt);
    scalarInt = firstState.m_Hour;
    hourVar.putVar(&scalarInt);
    scalarInt = firstState.m_Min;
    minuteVar.putVar(&scalarInt);
    scalarInt = firstState.m_Sec;
    secondVar.putVar(&scalarInt);
    long long scalarInt64 = firstState.m_obstime;
    obstimeVar.putVar(&scalarInt64);
    scalarInt64 = firstState.m_updates;
    updatesVar.putVar(&scalarInt64);
    nodeCountVar.putVar(nodeCounts.data());

    vector<float> bp1;
    vector<float> ha1;
    vector<float> rc1;
    vector<float> sv1;
    vector<float> ta1;
    vector<float> rdur;
    vector<float> ra1;
    vector<float> nodalTemperature;
    vector<float> nodalSaturation;
    vector<float> nodalDiffusivity;
    vector<float> nodalMoisture;

    auto gridOffset = [M](size_t localRow, size_t col) { return localRow * M + col; };
    for (size_t row = 0; row < N; row += rowChunk)
    {
        const size_t rows = min(rowChunk, N - row);
        auto radialOffset = [rows, M](size_t node, size_t localRow, size_t col) {
            return ((node * rows + localRow) * M) + col;
        };
        const size_t chunkCells = rows * M;
        bp1.assign(chunkCells, 0.0f);
        ha1.assign(chunkCells, 0.0f);
        rc1.assign(chunkCells, 0.0f);
        sv1.assign(chunkCells, 0.0f);
        ta1.assign(chunkCells, 0.0f);
        rdur.assign(chunkCells, 0.0f);
        ra1.assign(chunkCells, 0.0f);

        for (size_t localRow = 0; localRow < rows; ++localRow)
        {
            for (size_t col = 0; col < M; ++col)
            {
                const size_t cell = (row + localRow) * M + col;
                const size_t offset = gridOffset(localRow, col);
                DFMCalcState state;
                oneHour[cell].GetStateMetadata(state);
                bp1[offset] = state.m_bp1;
                ha1[offset] = state.m_ha1;
                rc1[offset] = state.m_rc1;
                sv1[offset] = state.m_sv1;
                ta1[offset] = state.m_ta1;
                rdur[offset] = state.m_rdur;
                ra1[offset] = state.m_ra1;
            }
        }

        vector<size_t> gridStart{row, 0};
        vector<size_t> gridCount{rows, M};
        bp1Var.putVar(gridStart, gridCount, bp1.data());
        ha1Var.putVar(gridStart, gridCount, ha1.data());
        rc1Var.putVar(gridStart, gridCount, rc1.data());
        sv1Var.putVar(gridStart, gridCount, sv1.data());
        ta1Var.putVar(gridStart, gridCount, ta1.data());
        rdurVar.putVar(gridStart, gridCount, rdur.data());
        ra1Var.putVar(gridStart, gridCount, ra1.data());

        const size_t radialChunkSize = maxNodes * rows * M;
        for (size_t fuelIdx = 0; fuelIdx < FUEL_CLASSES; ++fuelIdx)
        {
            nodalTemperature.assign(radialChunkSize, 0.0f);
            nodalSaturation.assign(radialChunkSize, 0.0f);
            nodalDiffusivity.assign(radialChunkSize, 0.0f);
            nodalMoisture.assign(radialChunkSize, 0.0f);

            for (size_t localRow = 0; localRow < rows; ++localRow)
            {
                for (size_t col = 0; col < M; ++col)
                {
                    const size_t cell = (row + localRow) * M + col;
                    const size_t offset = radialOffset(0, localRow, col);
                    const size_t stride = rows * M;
                    (*fuels[fuelIdx])[cell].CopyNodalState(
                        nodalTemperature.data() + offset,
                        nodalSaturation.data() + offset,
                        nodalDiffusivity.data() + offset,
                        nodalMoisture.data() + offset,
                        stride
                    );
                }
            }

            vector<size_t> radialStart{fuelIdx, 0, row, 0};
            vector<size_t> radialCount{1, maxNodes, rows, M};
            tVar.putVar(radialStart, radialCount, nodalTemperature.data());
            sVar.putVar(radialStart, radialCount, nodalSaturation.data());
            dVar.putVar(radialStart, radialCount, nodalDiffusivity.data());
            wVar.putVar(radialStart, radialCount, nodalMoisture.data());
        }
    }
}

NelsonStateFile LoadNelsonState(
    const string& filename,
    size_t expectedN,
    size_t expectedM,
    vector<DeadFuelMoisture>& oneHour,
    vector<DeadFuelMoisture>& tenHour,
    vector<DeadFuelMoisture>& hundredHour,
    vector<DeadFuelMoisture>& thousandHour)
{
    auto fuels = FuelClasses(oneHour, tenHour, hundredHour, thousandHour);
    netCDF::NcFile stateFile(filename, netCDF::NcFile::read);

    NelsonStateFile metadata;
    metadata.restartTimestep = 0;
    auto completedTimestepAtt = stateFile.getAtt("completed_timestep");
    if (!completedTimestepAtt.isNull())
    {
        long long completedTimestep = 0;
        completedTimestepAtt.getValues(&completedTimestep);
        metadata.restartTimestep = static_cast<size_t>(completedTimestep + 1);
    }

    const size_t fuelCount = stateFile.getDim("fuel_class").getSize();
    const size_t maxNodes = stateFile.getDim("node").getSize();
    metadata.N = stateFile.getDim("south_north").getSize();
    metadata.M = stateFile.getDim("west_east").getSize();

    if (fuelCount != FUEL_CLASSES || metadata.N != expectedN || metadata.M != expectedM)
    {
        throw runtime_error("State file dimensions do not match the current input grid.");
    }

    auto readVar = [](netCDF::NcFile& file, const string& name, auto* data) {
        netCDF::NcVar var = file.getVar(name);
        RequireVar(var, name);
        var.getVar(data);
    };

    auto readVarSlice = [](netCDF::NcFile& file, const string& name, const vector<size_t>& start, const vector<size_t>& count, auto* data) {
        netCDF::NcVar var = file.getVar(name);
        RequireVar(var, name);
        var.getVar(start, count, data);
    };

    vector<int> nodeCounts(FUEL_CLASSES, 0);
    readVar(stateFile, "node_count", nodeCounts.data());

    int jday = 0;
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    int second = 0;
    long long obstime = 0;
    long long updates = 0;
    readVar(stateFile, "jday", &jday);
    readVar(stateFile, "year", &year);
    readVar(stateFile, "month", &month);
    readVar(stateFile, "day", &day);
    readVar(stateFile, "hour", &hour);
    readVar(stateFile, "minute", &minute);
    readVar(stateFile, "second", &second);
    readVar(stateFile, "obstime", &obstime);
    readVar(stateFile, "updates", &updates);

    metadata.year = year;
    metadata.month = month;
    metadata.day = day;
    metadata.hour = hour;
    metadata.minute = minute;
    metadata.second = second;

    const size_t rowChunk = min(STATE_ROW_CHUNK, expectedN);
    vector<float> bp1;
    vector<float> ha1;
    vector<float> rc1;
    vector<float> sv1;
    vector<float> ta1;
    vector<float> rdur;
    vector<float> ra1;
    vector<float> nodalTemperature;
    vector<float> nodalSaturation;
    vector<float> nodalDiffusivity;
    vector<float> nodalMoisture;

    auto gridOffset = [expectedM](size_t localRow, size_t col) { return localRow * expectedM + col; };
    for (size_t row = 0; row < expectedN; row += rowChunk)
    {
        const size_t rows = min(rowChunk, expectedN - row);
        auto radialOffset = [rows, expectedM](size_t node, size_t localRow, size_t col) {
            return ((node * rows + localRow) * expectedM) + col;
        };
        const size_t chunkCells = rows * expectedM;
        bp1.assign(chunkCells, 0.0f);
        ha1.assign(chunkCells, 0.0f);
        rc1.assign(chunkCells, 0.0f);
        sv1.assign(chunkCells, 0.0f);
        ta1.assign(chunkCells, 0.0f);
        rdur.assign(chunkCells, 0.0f);
        ra1.assign(chunkCells, 0.0f);

        vector<size_t> gridStart{row, 0};
        vector<size_t> gridCount{rows, expectedM};
        readVarSlice(stateFile, "bp1", gridStart, gridCount, bp1.data());
        readVarSlice(stateFile, "ha1", gridStart, gridCount, ha1.data());
        readVarSlice(stateFile, "rc1", gridStart, gridCount, rc1.data());
        readVarSlice(stateFile, "sv1", gridStart, gridCount, sv1.data());
        readVarSlice(stateFile, "ta1", gridStart, gridCount, ta1.data());
        readVarSlice(stateFile, "rdur", gridStart, gridCount, rdur.data());
        readVarSlice(stateFile, "ra1", gridStart, gridCount, ra1.data());

        const size_t radialChunkSize = maxNodes * rows * expectedM;
        for (size_t fuelIdx = 0; fuelIdx < FUEL_CLASSES; ++fuelIdx)
        {
            nodalTemperature.assign(radialChunkSize, 0.0f);
            nodalSaturation.assign(radialChunkSize, 0.0f);
            nodalDiffusivity.assign(radialChunkSize, 0.0f);
            nodalMoisture.assign(radialChunkSize, 0.0f);

            vector<size_t> radialStart{fuelIdx, 0, row, 0};
            vector<size_t> radialCount{1, maxNodes, rows, expectedM};
            readVarSlice(stateFile, "nodal_temperature", radialStart, radialCount, nodalTemperature.data());
            readVarSlice(stateFile, "nodal_saturation", radialStart, radialCount, nodalSaturation.data());
            readVarSlice(stateFile, "nodal_diffusivity", radialStart, radialCount, nodalDiffusivity.data());
            readVarSlice(stateFile, "nodal_moisture", radialStart, radialCount, nodalMoisture.data());

            for (size_t localRow = 0; localRow < rows; ++localRow)
            {
                for (size_t col = 0; col < expectedM; ++col)
                {
                    const size_t cell = (row + localRow) * expectedM + col;
                    const size_t gridIdx = gridOffset(localRow, col);
                    DFMCalcState state;
                    state.m_nodes = static_cast<short>(nodeCounts[fuelIdx]);
                    state.m_JDay = static_cast<short>(jday);
                    state.m_Year = static_cast<short>(year);
                    state.m_Month = static_cast<char>(month);
                    state.m_Day = static_cast<char>(day);
                    state.m_Hour = static_cast<char>(hour);
                    state.m_Min = static_cast<char>(minute);
                    state.m_Sec = static_cast<char>(second);
                    state.m_obstime = obstime;
                    state.m_updates = static_cast<long>(updates);
                    state.m_bp1 = bp1[gridIdx];
                    state.m_ha1 = ha1[gridIdx];
                    state.m_rc1 = rc1[gridIdx];
                    state.m_sv1 = sv1[gridIdx];
                    state.m_ta1 = ta1[gridIdx];
                    state.m_rdur = rdur[gridIdx];
                    state.m_ra1 = ra1[gridIdx];
                    state.m_t.resize(state.m_nodes);
                    state.m_s.resize(state.m_nodes);
                    state.m_d.resize(state.m_nodes);
                    state.m_w.resize(state.m_nodes);
                    for (size_t node = 0; node < static_cast<size_t>(state.m_nodes); ++node)
                    {
                        const size_t offset = radialOffset(node, localRow, col);
                        state.m_t[node] = nodalTemperature[offset];
                        state.m_s[node] = nodalSaturation[offset];
                        state.m_d[node] = nodalDiffusivity[offset];
                        state.m_w[node] = nodalMoisture[offset];
                    }
                    (*fuels[fuelIdx])[cell].SetState(state);
                }
            }
        }
    }

    return metadata;
}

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

void NelsonModel(
    const string& inputFile = INPUT_FILE,
    const string& outputFilename = OUTPUT_FILE,
    const string& loadStateFile = "",
    const string& saveStateFileTemplate = DEFAULT_STATE_FILE,
    size_t saveStateInterval = 0,
    RestartMode restartMode = RestartMode::AfterStateTime,
    const string& parameterConfigFile = "",
    const string& parameterNetcdfFile = "")
{
    cout << "Reading time vars + dimensions from file..." << flush;
    auto data = ReadNetCDF_TimeOnly(inputFile);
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
    netCDF::NcFile ncFile(inputFile, netCDF::NcFile::read);

    netCDF::NcVar tVar   = ncFile.getVar("Temp");
    netCDF::NcVar rhVar  = ncFile.getVar("RH");
    netCDF::NcVar srVar  = ncFile.getVar("SR");
    netCDF::NcVar pptVar = ncFile.getVar("PPT");

    // Create output NetCDF ONCE (keep open; write slabs)
    netCDF::NcFile outputFile(outputFilename, netCDF::NcFile::replace);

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

    ConfigureFuel(OneHourFM, TenHourFM, HundredHourFM, ThousandHourFM);
    const bool reinitAfterConstantParameters = ApplyConstantModelParameters(parameterConfigFile, OneHourFM, TenHourFM, HundredHourFM, ThousandHourFM);
    const bool reinitAfterSpatialParameters = ApplySpatialModelParameters(parameterNetcdfFile, N, M, OneHourFM, TenHourFM, HundredHourFM, ThousandHourFM);
    if (reinitAfterConstantParameters || reinitAfterSpatialParameters)
    {
        ReinitializeFuelSticks(OneHourFM, TenHourFM, HundredHourFM, ThousandHourFM);
    }

    size_t firstTimestep = 0;
    if (!loadStateFile.empty())
    {
        cout << "Loading restart state from " << loadStateFile << "..." << flush;
        NelsonStateFile stateMetadata = LoadNelsonState(loadStateFile, N, M, OneHourFM, TenHourFM, HundredHourFM, ThousandHourFM);
        firstTimestep = ResolveRestartTimestep(data, stateMetadata, restartMode);
        cout << "\tDone; restarting at timestep " << (firstTimestep + 1) << endl;
    }
    else
    {
        InitializeMoisture(OneHourFM, TenHourFM, HundredHourFM, ThousandHourFM);
    }

#pragma acc data copy(oneHourFM[0:NM], tenHourFM[0:NM], hundredHourFM[0:NM], thousandHourFM[0:NM]) \
                    create(temp[0:NM], rh[0:NM], sr[0:NM], ppt[0:NM]) \
                    create(mc1[0:NM], fuelT[0:NM], mc10[0:NM], mc100[0:NM], mc1000[0:NM])
    {
        vector<size_t> start{0, 0, 0};
        vector<size_t> count{1, N, M};

        for (size_t t = firstTimestep; t < T; ++t)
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

            if (!saveStateFileTemplate.empty() && ShouldSaveState(t, T, saveStateInterval))
            {
#pragma acc update self(oneHourFM[0:NM], tenHourFM[0:NM], hundredHourFM[0:NM], thousandHourFM[0:NM])
                const string stateFilename = StateFilenameForTimestep(saveStateFileTemplate, t);
                cout << "\nSaving restart state to " << stateFilename << " after timestep " << (t + 1) << "..." << flush;
                SaveNelsonState(stateFilename, t, N, M, OneHourFM, TenHourFM, HundredHourFM, ThousandHourFM);
                cout << "\tDone" << endl;
            }
        }

#pragma acc update self(oneHourFM[0:NM], tenHourFM[0:NM], hundredHourFM[0:NM], thousandHourFM[0:NM])
    }

    ncFile.close();
    outputFile.close();
}

int main(int argc, char** argv)
{
    Timer t(true);

    const string inputFile = (argc > 1) ? argv[1] : INPUT_FILE;
    const string outputFile = (argc > 2) ? argv[2] : OUTPUT_FILE;
    const string loadStateFile = (argc > 3) ? argv[3] : "";
    const string saveStateFileTemplate = (argc > 4) ? argv[4] : DEFAULT_STATE_FILE;
    const size_t saveStateInterval = (argc > 5) ? static_cast<size_t>(stoull(argv[5])) : 0;
    const RestartMode restartMode = (argc > 6) ? ParseRestartMode(argv[6]) : RestartMode::AfterStateTime;
    const string parameterConfigFile = (argc > 7) ? argv[7] : "";
    const string parameterNetcdfFile = (argc > 8) ? argv[8] : "";

    NelsonModel(inputFile, outputFile, loadStateFile, saveStateFileTemplate, saveStateInterval, restartMode, parameterConfigFile, parameterNetcdfFile);
    return EXIT_SUCCESS;
}