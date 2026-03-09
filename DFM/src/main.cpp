#include <cstdint>
#include <iostream>
#include <vector>
#include <string>
#include <stdexcept>
#include <netcdf>

#include "deadfuelmoisture.h"
#include "timer.h"

using namespace std;

constexpr const char* INPUT_FILE  = "../../data/input_dfm.nc";
constexpr const char* OUTPUT_FILE = "../../data/output_dfm.nc";
constexpr const char* CHECKPOINT_FILE = "../../data/dfm_state.nc";
constexpr size_t CHECKPOINT_INTERVAL = 24;
constexpr int CHECKPOINT_VERSION = 1;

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

bool ReadOptionalField(
    netCDF::NcFile& ncFile,
    const string& varName,
    vector<float>& dest)
{
    netCDF::NcVar var = ncFile.getVar(varName);
    if (var.isNull())
    {
        return false;
    }
    var.getVar(dest.data());
    return true;
}

void ReadSpatialModelParameters(
    const string& parameterFile,
    size_t N,
    size_t M,
    vector<float>& adsOne,
    vector<float>& adsTen,
    vector<float>& adsHundred,
    vector<float>& adsThousand,
    vector<float>& desOne,
    vector<float>& desTen,
    vector<float>& desHundred,
    vector<float>& desThousand)
{
    if (parameterFile.empty())
    {
        return;
    }

    try
    {
        netCDF::NcFile params(parameterFile, netCDF::NcFile::read);
        auto southNorthDim = params.getDim("south_north");
        auto westEastDim   = params.getDim("west_east");
        if (southNorthDim.isNull() || westEastDim.isNull() ||
            southNorthDim.getSize() != N || westEastDim.getSize() != M)
        {
            throw runtime_error("parameter file dimensions do not match input grid");
        }

        bool hasAdsOne = ReadOptionalField(params, "adsorption_one", adsOne);
        bool hasAdsTen = ReadOptionalField(params, "adsorption_ten", adsTen);
        bool hasAdsHundred = ReadOptionalField(params, "adsorption_hundred", adsHundred);
        bool hasAdsThousand = ReadOptionalField(params, "adsorption_thousand", adsThousand);
        bool hasDesOne = ReadOptionalField(params, "desorption_one", desOne);
        bool hasDesTen = ReadOptionalField(params, "desorption_ten", desTen);
        bool hasDesHundred = ReadOptionalField(params, "desorption_hundred", desHundred);
        bool hasDesThousand = ReadOptionalField(params, "desorption_thousand", desThousand);

        // Optional convenience fields: apply one grid to all classes if class-specific
        // fields are not supplied.
        vector<float> generic(adsOne.size());
        if (ReadOptionalField(params, "adsorption", generic))
        {
            if (!hasAdsOne) adsOne = generic;
            if (!hasAdsTen) adsTen = generic;
            if (!hasAdsHundred) adsHundred = generic;
            if (!hasAdsThousand) adsThousand = generic;
        }
        if (ReadOptionalField(params, "desorption", generic))
        {
            if (!hasDesOne) desOne = generic;
            if (!hasDesTen) desTen = generic;
            if (!hasDesHundred) desHundred = generic;
            if (!hasDesThousand) desThousand = generic;
        }

        cout << "Loaded spatial model parameters from " << parameterFile << endl;
    }
    catch (const exception& e)
    {
        cerr << "Failed to read parameter file '" << parameterFile << "': " << e.what() << endl;
        exit(EXIT_FAILURE);
    }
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

bool SaveFuelClassCheckpoint(
    netCDF::NcFile& ckpt,
    netCDF::NcDim cellDim,
    const string& prefix,
    const vector<DeadFuelMoisture>& fuel)
{
    const size_t NM = fuel.size();
    vector<DFMCalcState> states(NM);
    for (size_t idx = 0; idx < NM; ++idx)
    {
        states[idx] = fuel[idx].GetState();
    }

    int nodes = states[0].m_nodes;
    if (nodes <= 0)
    {
        return false;
    }

    for (size_t idx = 1; idx < NM; ++idx)
    {
        if (states[idx].m_nodes != nodes)
        {
            return false;
        }
    }

    auto nodeDim = ckpt.addDim(prefix + "_node", nodes);
    auto addScalarVar = [&](const string& name, netCDF::NcType type)
    {
        return ckpt.addVar(prefix + "_" + name, type, {cellDim});
    };

    vector<short> jday(NM), year(NM), nodesPerCell(NM);
    vector<signed char> month(NM), day(NM), hour(NM), minute(NM), second(NM);
    vector<int64_t> obstime(NM);
    vector<float> bp1(NM), et(NM), ha1(NM), rc1(NM), sv1(NM), ta1(NM), hf(NM), wsa(NM), rdur(NM), ra1(NM);
    vector<float> t(NM * nodes), s(NM * nodes), d(NM * nodes), w(NM * nodes);

    for (size_t idx = 0; idx < NM; ++idx)
    {
        const auto& st = states[idx];
        jday[idx] = st.m_JDay;
        year[idx] = st.m_Year;
        month[idx] = st.m_Month;
        day[idx] = st.m_Day;
        hour[idx] = st.m_Hour;
        minute[idx] = st.m_Min;
        second[idx] = st.m_Sec;
        obstime[idx] = static_cast<int64_t>(st.m_obstime);
        bp1[idx] = st.m_bp1;
        et[idx] = st.m_et;
        ha1[idx] = st.m_ha1;
        rc1[idx] = st.m_rc1;
        sv1[idx] = st.m_sv1;
        ta1[idx] = st.m_ta1;
        hf[idx] = st.m_hf;
        wsa[idx] = st.m_wsa;
        rdur[idx] = st.m_rdur;
        ra1[idx] = st.m_ra1;
        nodesPerCell[idx] = st.m_nodes;
        for (int n = 0; n < nodes; ++n)
        {
            const size_t flat = idx * nodes + static_cast<size_t>(n);
            t[flat] = st.m_t[n];
            s[flat] = st.m_s[n];
            d[flat] = st.m_d[n];
            w[flat] = st.m_w[n];
        }
    }

    addScalarVar("jday", netCDF::ncShort).putVar(jday.data());
    addScalarVar("year", netCDF::ncShort).putVar(year.data());
    addScalarVar("month", netCDF::ncByte).putVar(month.data());
    addScalarVar("day", netCDF::ncByte).putVar(day.data());
    addScalarVar("hour", netCDF::ncByte).putVar(hour.data());
    addScalarVar("min", netCDF::ncByte).putVar(minute.data());
    addScalarVar("sec", netCDF::ncByte).putVar(second.data());
    addScalarVar("obstime", netCDF::ncInt64).putVar(obstime.data());
    addScalarVar("bp1", netCDF::ncFloat).putVar(bp1.data());
    addScalarVar("et", netCDF::ncFloat).putVar(et.data());
    addScalarVar("ha1", netCDF::ncFloat).putVar(ha1.data());
    addScalarVar("rc1", netCDF::ncFloat).putVar(rc1.data());
    addScalarVar("sv1", netCDF::ncFloat).putVar(sv1.data());
    addScalarVar("ta1", netCDF::ncFloat).putVar(ta1.data());
    addScalarVar("hf", netCDF::ncFloat).putVar(hf.data());
    addScalarVar("wsa", netCDF::ncFloat).putVar(wsa.data());
    addScalarVar("rdur", netCDF::ncFloat).putVar(rdur.data());
    addScalarVar("ra1", netCDF::ncFloat).putVar(ra1.data());
    addScalarVar("nodes", netCDF::ncShort).putVar(nodesPerCell.data());

    ckpt.addVar(prefix + "_t", netCDF::ncFloat, {cellDim, nodeDim}).putVar(t.data());
    ckpt.addVar(prefix + "_s", netCDF::ncFloat, {cellDim, nodeDim}).putVar(s.data());
    ckpt.addVar(prefix + "_d", netCDF::ncFloat, {cellDim, nodeDim}).putVar(d.data());
    ckpt.addVar(prefix + "_w", netCDF::ncFloat, {cellDim, nodeDim}).putVar(w.data());
    return true;
}

bool LoadFuelClassCheckpoint(
    netCDF::NcFile& ckpt,
    const string& prefix,
    vector<DeadFuelMoisture>& fuel)
{
    const size_t NM = fuel.size();
    auto nodesVar = ckpt.getVar(prefix + "_nodes");
    if (nodesVar.isNull())
    {
        return false;
    }

    vector<short> nodesPerCell(NM);
    nodesVar.getVar(nodesPerCell.data());
    int nodes = nodesPerCell[0];
    if (nodes <= 0)
    {
        return false;
    }
    for (size_t idx = 1; idx < NM; ++idx)
    {
        if (nodesPerCell[idx] != nodes)
        {
            return false;
        }
    }

    auto getScalarVar = [&](const string& name)
    {
        return ckpt.getVar(prefix + "_" + name);
    };

    vector<short> jday(NM), year(NM);
    vector<signed char> month(NM), day(NM), hour(NM), minute(NM), second(NM);
    vector<int64_t> obstime(NM);
    vector<float> bp1(NM), et(NM), ha1(NM), rc1(NM), sv1(NM), ta1(NM), hf(NM), wsa(NM), rdur(NM), ra1(NM);
    vector<float> t(NM * nodes), s(NM * nodes), d(NM * nodes), w(NM * nodes);

    getScalarVar("jday").getVar(jday.data());
    getScalarVar("year").getVar(year.data());
    getScalarVar("month").getVar(month.data());
    getScalarVar("day").getVar(day.data());
    getScalarVar("hour").getVar(hour.data());
    getScalarVar("min").getVar(minute.data());
    getScalarVar("sec").getVar(second.data());
    getScalarVar("obstime").getVar(obstime.data());
    getScalarVar("bp1").getVar(bp1.data());
    getScalarVar("et").getVar(et.data());
    getScalarVar("ha1").getVar(ha1.data());
    getScalarVar("rc1").getVar(rc1.data());
    getScalarVar("sv1").getVar(sv1.data());
    getScalarVar("ta1").getVar(ta1.data());
    getScalarVar("hf").getVar(hf.data());
    getScalarVar("wsa").getVar(wsa.data());
    getScalarVar("rdur").getVar(rdur.data());
    getScalarVar("ra1").getVar(ra1.data());

    ckpt.getVar(prefix + "_t").getVar(t.data());
    ckpt.getVar(prefix + "_s").getVar(s.data());
    ckpt.getVar(prefix + "_d").getVar(d.data());
    ckpt.getVar(prefix + "_w").getVar(w.data());

    for (size_t idx = 0; idx < NM; ++idx)
    {
        DFMCalcState state;
        state.m_JDay = jday[idx];
        state.m_Year = year[idx];
        state.m_Month = month[idx];
        state.m_Day = day[idx];
        state.m_Hour = hour[idx];
        state.m_Min = minute[idx];
        state.m_Sec = second[idx];
        state.m_obstime = static_cast<time_t>(obstime[idx]);
        state.m_bp1 = bp1[idx];
        state.m_et = et[idx];
        state.m_ha1 = ha1[idx];
        state.m_rc1 = rc1[idx];
        state.m_sv1 = sv1[idx];
        state.m_ta1 = ta1[idx];
        state.m_hf = hf[idx];
        state.m_wsa = wsa[idx];
        state.m_rdur = rdur[idx];
        state.m_ra1 = ra1[idx];
        state.m_nodes = nodes;
        state.m_t.resize(nodes);
        state.m_s.resize(nodes);
        state.m_d.resize(nodes);
        state.m_w.resize(nodes);
        for (int n = 0; n < nodes; ++n)
        {
            const size_t flat = idx * nodes + static_cast<size_t>(n);
            state.m_t[n] = t[flat];
            state.m_s[n] = s[flat];
            state.m_d[n] = d[flat];
            state.m_w[n] = w[flat];
        }

        if (!fuel[idx].SetState(state))
        {
            return false;
        }
    }

    return true;
}

bool SaveGridCheckpoint(
    const string& path,
    size_t nextTimestep,
    size_t N,
    size_t M,
    const vector<DeadFuelMoisture>& oneHour,
    const vector<DeadFuelMoisture>& tenHour,
    const vector<DeadFuelMoisture>& hundredHour,
    const vector<DeadFuelMoisture>& thousandHour)
{
    try
    {
        netCDF::NcFile ckpt(path, netCDF::NcFile::replace);
        ckpt.putAtt("checkpoint_version", netCDF::ncInt, CHECKPOINT_VERSION);
        ckpt.putAtt("next_timestep", netCDF::ncUint64, static_cast<uint64_t>(nextTimestep));
        ckpt.putAtt("grid_n", netCDF::ncUint64, static_cast<uint64_t>(N));
        ckpt.putAtt("grid_m", netCDF::ncUint64, static_cast<uint64_t>(M));

        auto cellDim = ckpt.addDim("cell", N * M);

        return SaveFuelClassCheckpoint(ckpt, cellDim, "one", oneHour) &&
               SaveFuelClassCheckpoint(ckpt, cellDim, "ten", tenHour) &&
               SaveFuelClassCheckpoint(ckpt, cellDim, "hundred", hundredHour) &&
               SaveFuelClassCheckpoint(ckpt, cellDim, "thousand", thousandHour);
    }
    catch (netCDF::exceptions::NcException&)
    {
        return false;
    }
}

bool TryLoadGridCheckpoint(
    const string& path,
    size_t totalTimesteps,
    size_t N,
    size_t M,
    vector<DeadFuelMoisture>& oneHour,
    vector<DeadFuelMoisture>& tenHour,
    vector<DeadFuelMoisture>& hundredHour,
    vector<DeadFuelMoisture>& thousandHour,
    size_t& startTimestep)
{
    try
    {
        netCDF::NcFile ckpt(path, netCDF::NcFile::read);
        int version = 0;
        uint64_t nextTimestep = 0;
        uint64_t gridN = 0;
        uint64_t gridM = 0;

        ckpt.getAtt("checkpoint_version").getValues(&version);
        ckpt.getAtt("next_timestep").getValues(&nextTimestep);
        ckpt.getAtt("grid_n").getValues(&gridN);
        ckpt.getAtt("grid_m").getValues(&gridM);

        if (version != CHECKPOINT_VERSION || gridN != N || gridM != M || nextTimestep >= totalTimesteps)
        {
            return false;
        }

        const bool loaded = LoadFuelClassCheckpoint(ckpt, "one", oneHour) &&
                            LoadFuelClassCheckpoint(ckpt, "ten", tenHour) &&
                            LoadFuelClassCheckpoint(ckpt, "hundred", hundredHour) &&
                            LoadFuelClassCheckpoint(ckpt, "thousand", thousandHour);
        if (!loaded)
        {
            return false;
        }

        startTimestep = static_cast<size_t>(nextTimestep);
        return true;
    }
    catch (netCDF::exceptions::NcException&)
    {
        return false;
    }
}

void NelsonModel(const string& parameterFile = "")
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

    // Optional spatially varying fuel parameters (defaults match original constants)
    vector<float> adsOne(NM, 0.462252733f), adsTen(NM, 0.079548303f), adsHundred(NM, 0.06f), adsThousand(NM, 0.06f);
    vector<float> desOne(NM, 0.06f), desTen(NM, 0.06f), desHundred(NM, 0.06f), desThousand(NM, 0.06f);
    ReadSpatialModelParameters(parameterFile, N, M, adsOne, adsTen, adsHundred, adsThousand, desOne, desTen, desHundred, desThousand);

    size_t startTimestep = 0;
    bool resumed = TryLoadGridCheckpoint(
        CHECKPOINT_FILE,
        T,
        N,
        M,
        OneHourFM,
        TenHourFM,
        HundredHourFM,
        ThousandHourFM,
        startTimestep);

    cout << "\tDone" << endl;

    cout << "\nRunning on " << T << " Timesteps with a grid size of " << N << "x" << M << endl;

    // Open input NetCDF ONCE (keep open; read slabs)
    netCDF::NcFile ncFile(INPUT_FILE, netCDF::NcFile::read);

    netCDF::NcVar tVar   = ncFile.getVar("Temp");
    netCDF::NcVar rhVar  = ncFile.getVar("RH");
    netCDF::NcVar srVar  = ncFile.getVar("SR");
    netCDF::NcVar pptVar = ncFile.getVar("PPT");

    // Create output NetCDF ONCE (keep open; write slabs)
    netCDF::NcFile outputFile(OUTPUT_FILE, resumed ? netCDF::NcFile::write : netCDF::NcFile::replace);

    netCDF::NcVar oneHourMediansData;
    netCDF::NcVar fuelTemperaturesData;
    netCDF::NcVar tenHourMediansData;
    netCDF::NcVar hundredHourMediansData;
    netCDF::NcVar thousandHourMediansData;

    if (resumed)
    {
        oneHourMediansData      = outputFile.getVar("MC1");
        fuelTemperaturesData    = outputFile.getVar("FuelTemp");
        tenHourMediansData      = outputFile.getVar("MC10");
        hundredHourMediansData  = outputFile.getVar("MC100");
        thousandHourMediansData = outputFile.getVar("MC1000");
    }
    else
    {
        auto timeDim       = outputFile.addDim("time", T);
        auto southNorthDim = outputFile.addDim("south_north", N);
        auto westEastDim   = outputFile.addDim("west_east", M);

        oneHourMediansData      = outputFile.addVar("MC1",      netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
        fuelTemperaturesData    = outputFile.addVar("FuelTemp", netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
        tenHourMediansData      = outputFile.addVar("MC10",     netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
        hundredHourMediansData  = outputFile.addVar("MC100",    netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});
        thousandHourMediansData = outputFile.addVar("MC1000",   netCDF::ncDouble, {timeDim, southNorthDim, westEastDim});

        // Optional but helpful for performance when writing timestep-at-a-time:
        // chunking to {1, N, M}
        std::vector<size_t> chunks{1, N, M};
        oneHourMediansData.setChunking(netCDF::NcVar::nc_CHUNKED, chunks);
        fuelTemperaturesData.setChunking(netCDF::NcVar::nc_CHUNKED, chunks);
        tenHourMediansData.setChunking(netCDF::NcVar::nc_CHUNKED, chunks);
        hundredHourMediansData.setChunking(netCDF::NcVar::nc_CHUNKED, chunks);
        thousandHourMediansData.setChunking(netCDF::NcVar::nc_CHUNKED, chunks);
    }

#pragma acc data copy(OneHourFM[0:NM], TenHourFM[0:NM], HundredHourFM[0:NM], ThousandHourFM[0:NM]) \
              copyin(adsOne[0:NM], adsTen[0:NM], adsHundred[0:NM], adsThousand[0:NM], \
                     desOne[0:NM], desTen[0:NM], desHundred[0:NM], desThousand[0:NM]) \
              create(tempSlice[0:NM], rhSlice[0:NM], srSlice[0:NM], pptSlice[0:NM]) \
              create(oneHourMediansSlice[0:NM], fuelTemperaturesSlice[0:NM], tenHourMediansSlice[0:NM], \
                     hundredHourMediansSlice[0:NM], thousandHourMediansSlice[0:NM])
    {
        if (!resumed)
        {
            // Initialize per-cell constants once
#pragma acc parallel loop
            for (size_t idx = 0; idx < NM; ++idx)
            {
                OneHourFM[idx].setAdsorptionRate(adsOne[idx]);
                TenHourFM[idx].setAdsorptionRate(adsTen[idx]);
                HundredHourFM[idx].setAdsorptionRate(adsHundred[idx]);
                ThousandHourFM[idx].setAdsorptionRate(adsThousand[idx]);

                OneHourFM[idx].setDesorptionRate(desOne[idx]);
                TenHourFM[idx].setDesorptionRate(desTen[idx]);
                HundredHourFM[idx].setDesorptionRate(desHundred[idx]);
                ThousandHourFM[idx].setDesorptionRate(desThousand[idx]);

                OneHourFM[idx].setMaximumLocalMoisture(0.35);
                TenHourFM[idx].setMaximumLocalMoisture(0.35);
                HundredHourFM[idx].setMaximumLocalMoisture(0.35);
                ThousandHourFM[idx].setMaximumLocalMoisture(0.35);

                OneHourFM[idx].setMoisture(0.2);
                TenHourFM[idx].setMoisture(0.2);
                HundredHourFM[idx].setMoisture(0.2);
                ThousandHourFM[idx].setMoisture(0.2);
            }
        }

        // slab spec for netCDF: [t, i, j]
        vector<size_t> start{0, 0, 0};
        vector<size_t> count{1, N, M};

        for (size_t t = startTimestep; t < T; ++t)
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

            if ((t + 1) % CHECKPOINT_INTERVAL == 0 || (t + 1) == T)
            {
#pragma acc update self(OneHourFM[0:NM], TenHourFM[0:NM], HundredHourFM[0:NM], ThousandHourFM[0:NM])
                if (!SaveGridCheckpoint(CHECKPOINT_FILE, t + 1, N, M, OneHourFM, TenHourFM, HundredHourFM, ThousandHourFM))
                {
                    cerr << "\nWarning: failed to write checkpoint file " << CHECKPOINT_FILE << endl;
                }
            }

            cout << "\tDone" << endl;
        }
    }

    ncFile.close();
    outputFile.close();
}

int main(int argc, char** argv)
{
    Timer t(true);

    string parameterFile;
    if (argc == 3 && string(argv[1]) == "--param-file")
    {
        parameterFile = argv[2];
    }
    else if (argc != 1)
    {
        cerr << "Usage: " << argv[0] << " [--param-file <spatial_params.nc>]" << endl;
        return EXIT_FAILURE;
    }

    NelsonModel(parameterFile);
    return EXIT_SUCCESS;
}
