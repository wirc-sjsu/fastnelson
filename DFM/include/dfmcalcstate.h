#pragma once

#include <ctime>
#include <vector>

class DFMCalcState
{
public:
    DFMCalcState() = default;
    DFMCalcState(const DFMCalcState& rhs) = default;
    ~DFMCalcState() = default;

    // Minimal restart metadata needed to recover elapsed-time calculations.
    short m_JDay = 0;
    short m_Year = 0;
    char m_Month = 0;
    char m_Day = 0;
    char m_Hour = 0;
    char m_Min = 0;
    char m_Sec = 0;
    long long m_obstime = 0;
    long m_updates = 0;

    // Current observation and rainfall event state needed by the next update().
    float m_bp1 = 0.0f;
    float m_ha1 = 0.0f;
    float m_rc1 = 0.0f;
    float m_sv1 = 0.0f;
    float m_ta1 = 0.0f;
    float m_rdur = 0.0f;
    float m_ra1 = 0.0f;

    // Internal radial stick state.  m_d is stored because the next moisture
    // update uses the previous diffusivity profile before recomputing it.
    short m_nodes = 0;
    std::vector<float> m_t;
    std::vector<float> m_s;
    std::vector<float> m_d;
    std::vector<float> m_w;
};
