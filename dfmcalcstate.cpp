#include "dfmcalcstate.h"
#include "fstream"

using namespace std;

DFMCalcState::~DFMCalcState()
{
	if (m_t)
		delete[] m_t;
	if (m_s)
		delete[] m_s;
	if (m_d)
		delete[] m_d;
	if (m_w)
		delete[] m_w;
}

bool DFMCalcState::ReadState(FILE* in)
{
	size_t nRead = fread(&m_JDay, sizeof(m_JDay), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_Year, sizeof(m_Year), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_Month, sizeof(m_Month), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_Day, sizeof(m_Day), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_Hour, sizeof(m_Hour), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_Min, sizeof(m_Min), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_Sec, sizeof(m_Sec), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_obstime, sizeof(m_obstime), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_bp1, sizeof(m_bp1), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_et, sizeof(m_et), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_ha1, sizeof(m_ha1), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_rc1, sizeof(m_rc1), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_sv1, sizeof(m_sv1), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_ta1, sizeof(m_ta1), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_hf, sizeof(m_hf), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_wsa, sizeof(m_wsa), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_rdur, sizeof(m_rdur), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_ra1, sizeof(m_ra1), 1, in);
	if (nRead != 1)
		return false;
	nRead = fread(&m_nodes, sizeof(m_nodes), 1, in);
	if (nRead != 1)
		return false;
	if (m_nodes > 0)
	{
		float tVal;
		m_t = new float[m_nodes];
		m_s = new float[m_nodes];
		m_d = new float[m_nodes];
		m_w = new float[m_nodes];

		for (int i = 0; i < m_nodes; i++)
		{
			nRead = fread(&tVal, sizeof(tVal), 1, in);
			if (nRead != 1)
				return false;
			m_t[i] = tVal;
		}
		for (int i = 0; i < m_nodes; i++)
		{
			nRead = fread(&tVal, sizeof(tVal), 1, in);
			if (nRead != 1)
				return false;
			m_s[i] = tVal;
		}
		for (int i = 0; i < m_nodes; i++)
		{
			nRead = fread(&tVal, sizeof(tVal), 1, in);
			if (nRead != 1)
				return false;
			m_d[i] = tVal;
		}
		for (int i = 0; i < m_nodes; i++)
		{
			nRead = fread(&tVal, sizeof(tVal), 1, in);
			if (nRead != 1)
				return false;
			m_w[i] = tVal;
		}
	}
	return true;
}

bool DFMCalcState::SaveState(FILE* out)
{
	size_t nWrite = fwrite(&m_JDay, sizeof(m_JDay), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_Year, sizeof(m_Year), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_Month, sizeof(m_Month), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_Day, sizeof(m_Day), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_Hour, sizeof(m_Hour), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_Min, sizeof(m_Min), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_Sec, sizeof(m_Sec), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_obstime, sizeof(m_obstime), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_bp1, sizeof(m_bp1), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_et, sizeof(m_et), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_ha1, sizeof(m_ha1), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_rc1, sizeof(m_rc1), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_sv1, sizeof(m_sv1), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_ta1, sizeof(m_ta1), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_hf, sizeof(m_hf), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_wsa, sizeof(m_wsa), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_rdur, sizeof(m_rdur), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_ra1, sizeof(m_ra1), 1, out);
	if (nWrite != 1)
		return false;
	nWrite = fwrite(&m_nodes, sizeof(m_nodes), 1, out);
	if (nWrite != 1)
		return false;
	if (m_nodes > 0)
	{
		float tVal;
		for (int i = 0; i < m_nodes; i++)
		{
			tVal = m_t[i];
			nWrite = fwrite(&tVal, sizeof(tVal), 1, out);
			if (nWrite != 1)
				return false;
		}
		for (int i = 0; i < m_nodes; i++)
		{
			tVal = m_s[i];
			nWrite = fwrite(&tVal, sizeof(tVal), 1, out);
			if (nWrite != 1)
				return false;
		}
		for (int i = 0; i < m_nodes; i++)
		{
			tVal = m_d[i];
			nWrite = fwrite(&tVal, sizeof(tVal), 1, out);
			if (nWrite != 1)
				return false;
		}
		for (int i = 0; i < m_nodes; i++)
		{
			tVal = m_w[i];
			nWrite = fwrite(&tVal, sizeof(tVal), 1, out);
			if (nWrite != 1)
				return false;
		}
	}

	return true;
}
