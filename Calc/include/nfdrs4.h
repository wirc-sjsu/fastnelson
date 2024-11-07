#ifndef _NFDRS4_H
#define _NFDRS4_H

#include <cmath>
#include <algorithm>
#include <map>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <string>
#include <numeric>
#include <deque>

class CFuelModelParams
{
public:
    CFuelModelParams();
    ~CFuelModelParams();
    char getFuelModel();
    const char *getDescription();
    int getSG1();
    int getSG10();
    int getSG100();
    int getSG1000();
    int getSGHerb();
    int getSGWood();
    double getL1();
    double getL10();
    double getL100();
    double getL1000();
    double getLHerb();
    double getLWood();
    double getDepth();
    int getMXD();
    int getHD();
    int getSCM();
    double getLDrought();
    double getWNDFC();
    void setFuelModel(char fm);
    void setDescription(const char *description);
    void setSG1(int sg1);
    void setSG10(int sg10);
    void setSG100(int sg100);
    void setSG1000(int sg1000);
    void setSGHerb(int sgHerb);
    void setSGWood(int sgWood);
    void setL1(double l1);
    void setL10(double l10);
    void setL100(double l100);
    void setL1000(double l1000);
    void setLHerb(double lHerb);
    void setLWood(double lWood);
    void setDepth(double depth);
    void setMXD(int mxd);
    void setHD(int hd);
    void setSCM(int scm);
    void setLDrought(double ldrought);
    void setWNDFC(double wndfc);

private:
    char m_fuelModel;
    std::string m_description;
    int m_SG1;
    int m_SG10;
    int m_SG100;
    int m_SG1000;
    int m_SGHERB;
    int m_SGWOOD;
    double m_L1;
    double m_L10;
    double m_L100;
    double m_L1000;
    double m_LHERB;
    double m_LWOOD;
    double m_DEPTH;
    int m_MXD;
    int m_HD;
    int m_SCM;
    double m_LDROUGHT;
    double m_WNDFC;
};

class NFDRS4
{
public:
    NFDRS4();
    ~NFDRS4();
    int iSetFuelMoistures (double fMC1, double fMC10,double fMC100, double fMC1000, double fMCWood, double fMCHerb, double fuelTempC);
    bool iSetFuelModel(char cFM);
    int iCalcKBDI(double fPrecipAmt, int iMaxTemp, double fCummPrecip, int iYKBDI, double fAvgPrecip);
    int iCalcIndexes (int iWS, int iSlopeCls,double* fSC,double* fERC, double* fBI, double* fIC,double fGSI = -999,double fKBDI = -999);
    double Cure(double fGSI = -999, double fGreenupThreshold = 0.5, double fGSIMax = 1.0);
    void loadFromCSV(const std::string &filename);
    double GetXDaysPrecipitation(int nDays);
    int GetYKBDI() const;
    double GetCummPrecip() const;

private:
    void CreateFuelModels();

    double CTA;
    double Lat;
    int NFDRSVersion;
    int YesterdayJDay;
    int SlopeClass;
    int FuelModel;
    std::string FuelDescription;
    int SG1, SG10, SG100, SG1000, SGWOOD, SGHERB;
    double W1, W10, W100, W1000, WWOOD, WHERB, WDROUGHT, W1P, WHERBP, WTOT;
    double L1, L10, L100, L1000, LWOOD, LHERB, LDROUGHT;
    double DroughtUnit, fctCur;
    double DEPTH, WNDFC;
    int MXD, HD, SCM;
    double MC1, MC10, MC100, MC1000, MCWOOD, MCHERB;
    double BI, ERC, SC, IC;
    int PrevYear;
    int KBDI, YKBDI, StartKBDI, KBDIThreshold;
    double CummPrecip, AvgPrecip;
    bool UseLoadTransfer, UseCuring;
    bool SnowCovered;
    double WTMCD, WTMCL, WTMCDE, WTMCLE;
    double FuelTemperature;
    double m_GSI;
    int nConsectiveSnowDays;
    int m_regObsHour;
    std::unordered_map<char, CFuelModelParams> mapFuels;
    std::deque<double> qPrecip;
	const int nPrecipQueueDays = 90;
};

#endif
