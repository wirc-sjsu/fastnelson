#include "nfdrs4.h"

#define degreesToRadians(angleDegrees) ((angleDegrees) * 3.14159 / 180.0)

#pragma region CFuelModelParams
CFuelModelParams::CFuelModelParams()
{
    m_fuelModel = 'C';
    m_description = "";
    m_SG1 = m_SG10 = m_SG100 = m_SG1000 = m_SGHERB = m_SGWOOD = 0;
    m_L1 = m_L10 = m_L100 = m_L1000 = m_LHERB = m_LWOOD = 0.0;
    m_DEPTH = 0.0;
    m_MXD = m_HD = m_SCM = 0;
    m_LDROUGHT = m_WNDFC = 0.0;
}

CFuelModelParams::~CFuelModelParams()
{
}

char CFuelModelParams::getFuelModel()
{
    return m_fuelModel;
}

const char *CFuelModelParams::getDescription()
{
    return m_description.c_str();
}

int CFuelModelParams::getSG1()
{
    return m_SG1;
}

int CFuelModelParams::getSG10()
{
    return m_SG10;
}

int CFuelModelParams::getSG100()
{
    return m_SG100;
}

int CFuelModelParams::getSG1000()
{
    return m_SG1000;
}

int CFuelModelParams::getSGHerb()
{
    return m_SGHERB;
}

int CFuelModelParams::getSGWood()
{
    return m_SGWOOD;
}

double CFuelModelParams::getL1()
{
    return m_L1;
}

double CFuelModelParams::getL10()
{
    return m_L10;
}

double CFuelModelParams::getL100()
{
    return m_L100;
}

double CFuelModelParams::getL1000()
{
    return m_L1000;
}

double CFuelModelParams::getLHerb()
{
    return m_LHERB;
}

double CFuelModelParams::getLWood()
{
    return m_LWOOD;
}

double CFuelModelParams::getDepth()
{
    return m_DEPTH;
}

int CFuelModelParams::getMXD()
{
    return m_MXD;
}

int CFuelModelParams::getHD()
{
    return m_HD;
}

int CFuelModelParams::getSCM()
{
    return m_SCM;
}

double CFuelModelParams::getLDrought()
{
    return m_LDROUGHT;
}

double CFuelModelParams::getWNDFC()
{
    return m_WNDFC;
}

void CFuelModelParams::setFuelModel(char fm)
{
    m_fuelModel = fm;
}

void CFuelModelParams::setDescription(const char *description)
{
    m_description = description;
}

void CFuelModelParams::setSG1(int sg1)
{
    m_SG1 = sg1;
}

void CFuelModelParams::setSG10(int sg10)
{
    m_SG10 = sg10;
}

void CFuelModelParams::setSG100(int sg100)
{
    m_SG100 = sg100;
}

void CFuelModelParams::setSG1000(int sg1000)
{
    m_SG1000 = sg1000;
}

void CFuelModelParams::setSGHerb(int sgHerb)
{
    m_SGHERB = sgHerb;
}

void CFuelModelParams::setSGWood(int sgWood)
{
    m_SGWOOD = sgWood;
}

void CFuelModelParams::setL1(double l1)
{
    m_L1 = l1;
}

void CFuelModelParams::setL10(double l10)
{
    m_L10 = l10;
}

void CFuelModelParams::setL100(double l100)
{
    m_L100 = l100;
}

void CFuelModelParams::setL1000(double l1000)
{
    m_L1000 = l1000;
}

void CFuelModelParams::setLHerb(double lHerb)
{
    m_LHERB = lHerb;
}

void CFuelModelParams::setLWood(double lWood)
{
    m_LWOOD = lWood;
}

void CFuelModelParams::setDepth(double depth)
{
    m_DEPTH = depth;
}

void CFuelModelParams::setMXD(int mxd)
{
    m_MXD = mxd;
}

void CFuelModelParams::setHD(int hd)
{
    m_HD = hd;
}

void CFuelModelParams::setSCM(int scm)
{
    m_SCM = scm;
}

void CFuelModelParams::setLDrought(double ldrought)
{
    m_LDROUGHT = ldrought;
}

void CFuelModelParams::setWNDFC(double wndfc)
{
    m_WNDFC = wndfc;
}
#pragma endregion CFuelModelParams

NFDRS4::NFDRS4()
{
    CTA = 0.0459137;
    CreateFuelModels();
}

void NFDRS4::CreateFuelModels()
{
    CFuelModelParams fmV;
    fmV.setFuelModel('V');
    fmV.setDescription("Grass");
    fmV.setSG1(2000);
    fmV.setSG10(109);
    fmV.setSG100(30);
    fmV.setSG1000(8);
    fmV.setSGWood(1500);
    fmV.setSGHerb(2000);
    fmV.setHD(8000);
    fmV.setL1(0.1);
    fmV.setL10(0.0);
    fmV.setL100(0.0);
    fmV.setL1000(0.0);
    fmV.setLWood(0.0);
    fmV.setLHerb(1.0);
    fmV.setDepth(1);
    fmV.setMXD(15);
    fmV.setSCM(108);
    fmV.setLDrought(0.0);
    fmV.setWNDFC(0.6);

    // Add other fuel models (fmW, fmX, fmY, fmZ) as needed

    mapFuels.emplace(fmV.getFuelModel(), fmV);
    // Add other fuel models to mapFuels
}

void NFDRS4::loadFromCSV(const std::string &filename)
{
    std::ifstream file(filename);
    std::string line;

    // Skip the header line
    std::getline(file, line);

    while (std::getline(file, line))
    {
        std::stringstream ss(line);
        std::string item;

        CFuelModelParams fuelModel;

        // FuelModel
        std::getline(ss, item, ',');
        fuelModel.setFuelModel(item[0]);

        // Description
        std::getline(ss, item, ',');
        fuelModel.setDescription(item.c_str());

        // SG1, SG10, SG100, SG1000, SGHerb, SGWood
        std::getline(ss, item, ',');
        fuelModel.setSG1(std::stoi(item));
        std::getline(ss, item, ',');
        fuelModel.setSG10(std::stoi(item));
        std::getline(ss, item, ',');
        fuelModel.setSG100(std::stoi(item));
        std::getline(ss, item, ',');
        fuelModel.setSG1000(std::stoi(item));
        std::getline(ss, item, ',');
        fuelModel.setSGHerb(std::stoi(item));
        std::getline(ss, item, ',');
        fuelModel.setSGWood(std::stoi(item));

        // L1, L10, L100, L1000, LHerb, LWood, Depth
        std::getline(ss, item, ',');
        fuelModel.setL1(std::stod(item));
        std::getline(ss, item, ',');
        fuelModel.setL10(std::stod(item));
        std::getline(ss, item, ',');
        fuelModel.setL100(std::stod(item));
        std::getline(ss, item, ',');
        fuelModel.setL1000(std::stod(item));
        std::getline(ss, item, ',');
        fuelModel.setLHerb(std::stod(item));
        std::getline(ss, item, ',');
        fuelModel.setLWood(std::stod(item));
        std::getline(ss, item, ',');
        fuelModel.setDepth(std::stod(item));

        // MXD, HD, SCM, LDrought, WNDFC
        std::getline(ss, item, ',');
        fuelModel.setMXD(std::stoi(item));
        std::getline(ss, item, ',');
        fuelModel.setHD(std::stoi(item));
        std::getline(ss, item, ',');
        fuelModel.setSCM(std::stoi(item));
        std::getline(ss, item, ',');
        fuelModel.setLDrought(std::stod(item));
        std::getline(ss, item, ',');
        fuelModel.setWNDFC(std::stod(item));

        // Add to map
        mapFuels[fuelModel.getFuelModel()] = fuelModel;
    }
}

bool NFDRS4::iSetFuelModel(char cFM)
{
    auto it = mapFuels.find(cFM);
    if (it != mapFuels.end())
    {
        CFuelModelParams fm = it->second;
        FuelModel = fm.getFuelModel();
        FuelDescription = fm.getDescription();
        SG1 = fm.getSG1();
        SG10 = fm.getSG10();
        SG100 = fm.getSG100();
        SG1000 = fm.getSG1000();
        SGWOOD = fm.getSGWood();
        SGHERB = fm.getSGHerb();
        HD = fm.getHD();
        L1 = fm.getL1();
        L10 = fm.getL10();
        L100 = fm.getL100();
        L1000 = fm.getL1000();
        LWOOD = fm.getLWood();
        LHERB = fm.getLHerb();
        DEPTH = fm.getDepth();
        MXD = fm.getMXD();
        SCM = fm.getSCM();
        LDROUGHT = fm.getLDrought();
        WNDFC = fm.getWNDFC();
        return true;
    }
    return false;
}

int NFDRS4::iSetFuelMoistures (double fMC1, double fMC10,double fMC100, double fMC1000, double fMCWood, double fMCHerb, double fuelTempC)
{
   MC1 = fMC1;
   MC10 = fMC10;
   MC100 = fMC100;
   MC1000 = fMC1000;
   MCWOOD = fMCWood;
   MCHERB = fMCHerb;
   FuelTemperature = fuelTempC;
   return EXIT_SUCCESS;
}

double NFDRS4::Cure(double fGSI, double fGreenupThreshold, double fGSIMax)
{
    double GSI = fGSI;
    fctCur = (GSI < fGreenupThreshold) ? 1.0 : -1.0 / (1.0 - fGreenupThreshold) * (GSI / fGSIMax) + 1.0 / (1.0 - fGreenupThreshold);
    if (fctCur < 0)
        fctCur = 0.0;
    if (fctCur > 1)
        fctCur = 1.0;

    W1P = W1 + WHERB * fctCur;
    WHERBP = WHERB * (1 - fctCur);
    return fctCur;
}

int NFDRS4::iCalcKBDI(double fPrecipAmt, int iMaxTemp, double fCummPrecip, int iYKBDI, double fAvgPrecip)
{
    int net = 0, idq = 0;
    double pptnet = 0.00, xkbdi = 0.00, xtemp = 0.00;

    CummPrecip = fCummPrecip;
    KBDI = iYKBDI;

    if (fPrecipAmt == 0.0)
    {
        CummPrecip = 0;
    }
    else
    {
        if (CummPrecip > 0.20)
        {
            pptnet = fPrecipAmt;
            CummPrecip += fPrecipAmt;
        }
        else
        {
            CummPrecip += fPrecipAmt;
            if (CummPrecip > 0.20)
                pptnet = CummPrecip - 0.20;
        }
        net = static_cast<int>((100.0 * pptnet) + 0.0005);
        net = KBDI - net;
        KBDI = (net > 0) ? net : 0;
    }

    if (iMaxTemp > 50)
    {
        xkbdi = static_cast<double>(KBDI);
        xtemp = static_cast<double>(iMaxTemp);
        idq = static_cast<int>((800.0 - xkbdi) * (0.9679 * exp(0.0486 * xtemp) - 8.299) * 0.001 / (1.0 + 10.88 * exp(-0.04409 * fAvgPrecip)) + 0.5);
        KBDI += idq;
    }
    return KBDI;
}

int NFDRS4::iCalcIndexes(int iWS, int iSlopeCls, double *fSC, double *fERC, double *fBI, double *fIC, double fGreenupThreshold, double fGSIMax, double fGSI, double fKBDI)
{
    double STD = .0555, STL = .0555;
    double RHOD = 32, RHOL = 32;
    double ETASD = 0.4173969, ETASL = 0.4173969;
    double WTOTD, WTOTL, W1N, W10N, W100N, WHERBN, WWOODN, WTOTLN;
    double RHOBED, RHOBAR, BETBAR;
    double HN1, HN10, HN100, HNHERB, HNWOOD, WRAT, MCLFE, MXL;
    double SA1, SA10, SA100, SAWOOD, SAHERB, SADEAD, SALIVE;
    double F1, F10, F100, FHERB, FWOOD, FDEAD, FLIVE, WDEADN, WLIVEN;
    double SGBRD, SGBRL, SGBRT, BETOP, GMAMX, AD, GMAOP, ZETA;
    double DEDRT, LIVRT, ETAMD, ETAML, B, C, E, UFACT;
    double IR, PHIWND, PHISLP;
    double XF1, XF10, XF100, XFHERB, XFWOOD, HTSINK;
    double F1E, F10E, F100E, F1000E, FHERBE, FWOODE, FDEADE, FLIVEE, WDEDNE, WLIVNE;
    double SGBRDE, SGBRLE, SGBRTE, BETOPE, GMAMXE, ADE, GMAOPE;
    double DEDRTE, LIVRTE, ETAMDE, ETAMLE;
    double IRE, TAU;
    double fWNDFC, PackingRatio, fDEPTH;

    double fTemp = 0;
    int itempWoody = 0;

    if ((iSlopeCls < 1) || (iWS < 0) || (iSlopeCls > 5) || (DEPTH <= 0))
        return (0);

    /* Reset */
    W1 = L1 * CTA;
    W10 = L10 * CTA;
    W100 = L100 * CTA;
    W1000 = L1000 * CTA;
    WWOOD = LWOOD * CTA;
    WHERB = LHERB * CTA;
    WWOOD = LWOOD * CTA;
    WDROUGHT = LDROUGHT * CTA;
    // cout << W1 << " " << W10 << " " << W100 << " " << W1000 << " " << WHERB << " " << WWOOD << endl;
    fDEPTH = DEPTH;

    double tmpKBDI = KBDI;
    if (fKBDI >= 0 && fKBDI <= 800)
    {
        tmpKBDI = fKBDI;
    }

    if (tmpKBDI > KBDIThreshold)
    {

        WTOTD = W1 + W10 + W100;
        WTOTL = WHERB + WWOOD;
        WTOT = WTOTD + WTOTL;
        PackingRatio = WTOT / fDEPTH;
        if (PackingRatio == 0)
            PackingRatio = 1.0;
        WTOTD = WTOTD + W1000;
        DroughtUnit = WDROUGHT / (800.0 - KBDIThreshold);

        W1 = W1 + (W1 / WTOTD) * (tmpKBDI - KBDIThreshold) * DroughtUnit;
        W10 = W10 + (W10 / WTOTD) * (tmpKBDI - KBDIThreshold) * DroughtUnit;
        W100 = W100 + (W100 / WTOTD) * (tmpKBDI - KBDIThreshold) * DroughtUnit;
        W1000 = W1000 + (W1000 / WTOTD) * (tmpKBDI - KBDIThreshold) * DroughtUnit;
        WTOT = W1 + W10 + W100 + W1000 + WTOTL;
        fDEPTH = (WTOT - W1000) / PackingRatio;
    }

    // Herbaceous Load Transfers
    // fTemp = Cure(MCHERB, fGSI, HerbFM.GetGreenupThreshold(), HerbFM.GetMaxGSI());
    fTemp = Cure(fGSI, fGreenupThreshold, fGSIMax);

    WTOTD = W1P + W10 + W100 + W1000;                  // Total Dead Fuel Loading
    WTOTL = WHERBP + WWOOD;                            // Total Live Fuel Loading
    WTOT = WTOTD + WTOTL;                              // Total Fuel Loading
    W1N = W1P * (1.0 - STD);                           // Net 1hr Fuel Loading
    W10N = W10 * (1.0 - STD);                          // Net 10hr Fuel Loading
    W100N = W100 * (1.0 - STD);                        // Net 100hr Fuel Loading
    WHERBN = WHERBP * (1.0 - STL);                     // Net Herbaceous Fuel Loading
    WWOODN = WWOOD * (1.0 - STL);                      // Net Woody Fuel Loading
    WTOTLN = WTOTL * (1.0 - STL);                      // Net Total Live Fuel Lodaing
    RHOBED = (WTOT - W1000) / fDEPTH;                  // Bulk density of the fuel bed
    RHOBAR = ((WTOTL * RHOL) + (WTOTD * RHOD)) / WTOT; // Weighted particle density of the fuel bed
    BETBAR = RHOBED / RHOBAR;                          // Ratio of bulk density to particle density

    // If live net fuel loading is greater than 0, calculate the
    // Live Fuel Moisture of Extinction
    if (WTOTLN > 0)
    {
        HN1 = W1N * exp(-138.0 / SG1);
        HN10 = W10N * exp(-138.0 / SG10);
        HN100 = W100N * exp(-138.0 / SG100);
        if ((-500 / SGHERB) < -180.218)
        {
            HNHERB = 0;
        }
        else
        {
            HNHERB = WHERBN * exp(-500.0 / SGHERB);
        }

        if ((-500 / SGWOOD) < -180.218)
        {
            HNWOOD = 0;
        }
        else
        {
            HNWOOD = WWOODN * exp(-500.0 / SGWOOD);
        }

        if ((HNHERB + HNWOOD) == 0)
        {
            WRAT = 0;
        }
        else
        {
            WRAT = (HN1 + HN10 + HN100) / (HNHERB + HNWOOD);
        }
        MCLFE = ((MC1 * HN1) + (MC10 * HN10) + (MC100 * HN100)) / (HN1 + HN10 + HN100);
        MXL = (2.9 * WRAT * (1.0 - MCLFE / MXD) - 0.226) * 100;
    }
    else
    {
        MXL = 0;
    }

    if (MXL < MXD)
        MXL = MXD;
    SA1 = (W1P / RHOD) * SG1;          // Surface area of dead 1hr fuel
    SA10 = (W10 / RHOD) * SG10;        // Surface area of dead 10hr fuel
    SA100 = (W100 / RHOD) * SG100;     // Surface area of dead 100hr fuel
    SAHERB = (WHERBP / RHOL) * SGHERB; // Surface area of live herbaceous fuel
    SAWOOD = (WWOOD / RHOL) * SGWOOD;  // Surface area of live woody fuel
    SADEAD = SA1 + SA10 + SA100;       // Surface area of dead fuel
    SALIVE = SAHERB + SAWOOD;          // Surface area of live fuel

    if (SADEAD <= 0)
        return (0);

    F1 = SA1 / SADEAD;     // Proportion of dead-fuel surface area in 1-hour class,used as a weighting factor for ROS calculation
    F10 = SA10 / SADEAD;   // Proportion of dead-fuel surface area in 10-hour class,used as a weighting factor for ROS calculation
    F100 = SA100 / SADEAD; // Proportion of dead-fuel surface area in 100-hour class,used as a weighting factor for ROS calculation
    if (WTOTL <= 0)
    {
        FHERB = 0;
        FWOOD = 0;
    }
    else
    {
        FHERB = SAHERB / SALIVE;
        FWOOD = SAWOOD / SALIVE;
    }
    FDEAD = SADEAD / (SADEAD + SALIVE);                  // Fraction of Dead Fuel Surface area to total loading
    FLIVE = SALIVE / (SADEAD + SALIVE);                  // Fraction of Live Fuel Surface area to total loading
    WDEADN = (F1 * W1N) + (F10 * W10N) + (F100 * W100N); // Weighted deaf-fuel loading

    if (SGWOOD > 1200 && SGHERB > 1200)
    {
        WLIVEN = WTOTLN;
    }
    else
    {
        WLIVEN = (FWOOD * WWOODN) + (FHERB * WHERBN);
    }

    // Characteristic surface area-to-volume ratio of dead fuel, surface area weighted
    SGBRD = (F1 * SG1) + (F10 * SG10) + (F100 * SG100);

    // Characteristic surface area-to-volume ratio of live fuel, surface area weighted.
    SGBRL = (FHERB * SGHERB) + (FWOOD * SGWOOD);

    // Characteristic surface area-to-volume ratio of fuel bed, surface area weighted.
    SGBRT = (FDEAD * SGBRD) + (FLIVE * SGBRL);

    // Optimum packing ratio, surface area weighted
    BETOP = 3.348 * pow(SGBRT, -0.8189);

    // Weighted maximum reaction velocity of surface area
    GMAMX = pow(SGBRT, 1.5) / (495.0 + 0.0594 * pow(SGBRT, 1.5));
    AD = 133 * pow(SGBRT, -0.7913);
    // Weighted optimum reaction velocity of surface area
    GMAOP = GMAMX * pow((BETBAR / BETOP), AD) * exp(AD * (1.0 - (BETBAR / BETOP)));

    ZETA = exp((0.792 + 0.681 * pow(SGBRT, 0.5)) * (BETBAR + 0.1));
    ZETA = ZETA / (192.0 + 0.2595 * SGBRT);

    WTMCD = (F1 * MC1) + (F10 * MC10) + (F100 * MC100);
    WTMCL = (FHERB * MCHERB) + (FWOOD * MCWOOD);
    DEDRT = WTMCD / MXD;
    LIVRT = WTMCL / MXL;
    ETAMD = 1.0 - 2.59 * DEDRT + 5.11 * pow(DEDRT, 2.0) - 3.52 * pow(DEDRT, 3.0);
    ETAML = 1.0 - 2.59 * LIVRT + 5.11 * pow(LIVRT, 2.0) - 3.52 * pow(LIVRT, 3.0);
    if (ETAMD < 0)
        ETAMD = 0;
    if (ETAMD > 1)
        ETAMD = 1;
    if (ETAML < 0)
        ETAML = 0;
    if (ETAML > 1)
        ETAML = 1;

    B = 0.02526 * pow(SGBRT, 0.54);
    C = 7.47 * exp(-0.133 * pow(SGBRT, 0.55));
    E = 0.715 * exp(-3.59 * pow(10.0, -4.0) * SGBRT);
    UFACT = C * pow(BETBAR / BETOP, -1 * E);

    /* HL = HD */
    IR = GMAOP * ((WDEADN * HD * ETASD * ETAMD) + (WLIVEN * HD * ETASL * ETAML));
    // cout << GMAOP << " " << WDEADN << " " << HD << " " << ETASD << " " << ETAMD << " " << WLIVEN << " " << ETASL <<" " << ETAML << endl;
    fWNDFC = WNDFC;

    if (88.0 * (double)(iWS)*fWNDFC > 0.9 * IR)
    {
        PHIWND = UFACT * pow(0.9 * IR, B);
    }
    else
    {
        PHIWND = UFACT * pow((double)(iWS) * 88.0 * fWNDFC, B);
    }

    // Actual slopes in degrees (>5) can now be input
    // Matches forumla used in WIMS developed by Larry Bradshaw (31 Aug 2016)
    double slpfct = 0.267;
    switch (iSlopeCls)
    {
    case 1:
        slpfct = 0.267;
        break;
    case 2:
        slpfct = 0.533;
        break;
    case 3:
        slpfct = 1.068;
        break;
    case 4:
        slpfct = 2.134;
        break;
    case 5:
        slpfct = 4.273;
        break;
    default:
        slpfct = 5.275 * (tan(degreesToRadians((double)iSlopeCls)));
        break;
    }
    // cout << slpfct << endl;
    PHISLP = slpfct * pow(BETBAR, -0.3);

    XF1 = F1 * exp(-138.0 / (double)(SG1)) * (250.0 + 11.16 * MC1);
    XF10 = F10 * exp(-138.0 / (double)(SG10)) * (250.0 + 11.16 * MC10);
    XF100 = F100 * exp(-138.0 / (double)(SG100)) * (250.0 + 11.16 * MC100);
    XFHERB = FHERB * exp(-138.0 / (double)(SGHERB)) * (250.0 + 11.16 * MCHERB);
    XFWOOD = FWOOD * exp(-138.0 / (double)(SGWOOD)) * (250.0 + 11.16 * MCWOOD);
    HTSINK = RHOBED * (FDEAD * (XF1 + XF10 + XF100) + FLIVE * (XFHERB + XFWOOD));
    // cout << HTSINK << " " << RHOBED << " " << FDEAD << " " << XF1 << " " << XF10 << " " << XF100 << " " << FLIVE << " " << XFHERB << " " << XFWOOD << endl;
    *fSC = IR * ZETA * (1.0 + PHISLP + PHIWND) / HTSINK;

    F1E = W1P / WTOTD;
    F10E = W10 / WTOTD;
    F100E = W100 / WTOTD;
    F1000E = W1000 / WTOTD;
    /* NOTE 4 */
    if (WTOTL <= 0)
    {
        FHERBE = 0;
        FWOODE = 0;
    }
    else
    {
        FHERBE = WHERBP / WTOTL;
        FWOODE = WWOOD / WTOTL;
    }
    FDEADE = WTOTD / WTOT;
    FLIVEE = WTOTL / WTOT;
    WDEDNE = WTOTD * (1.0 - STD);
    WLIVNE = WTOTL * (1.0 - STL);
    SGBRDE = (F1E * SG1) + (F10E * SG10) + (F100E * SG100) + (F1000E * SG1000);
    SGBRLE = (FHERBE * SGHERB) + (FWOODE * SGWOOD);
    SGBRTE = (FDEADE * SGBRDE) + (FLIVEE * SGBRLE);
    BETOPE = 3.348 * pow(SGBRTE, -0.8189);
    GMAMXE = pow(SGBRTE, 1.5) / (495.0 + 0.0594 * pow(SGBRTE, 1.5));
    ADE = 133 * pow(SGBRTE, -0.7913);
    GMAOPE = GMAMXE * pow((BETBAR / BETOPE), ADE) * exp(ADE * (1.0 - (BETBAR / BETOPE)));

    WTMCDE = (F1E * MC1) + (F10E * MC10) + (F100E * MC100) + (F1000E * MC1000);
    WTMCLE = (FHERBE * MCHERB) + (FWOODE * MCWOOD);
    DEDRTE = WTMCDE / MXD;
    LIVRTE = WTMCLE / MXL;
    ETAMDE = 1.0 - 2.0 * DEDRTE + 1.5 * pow(DEDRTE, 2.0) - 0.5 * pow(DEDRTE, 3.0);
    ETAMLE = 1.0 - 2.0 * LIVRTE + 1.5 * pow(LIVRTE, 2.0) - 0.5 * pow(LIVRTE, 3.0);
    if (ETAMDE < 0)
        ETAMDE = 0;
    if (ETAMDE > 1)
        ETAMDE = 1;
    if (ETAMLE < 0)
        ETAMLE = 0;
    if (ETAMLE > 1)
        ETAMLE = 1;

    IRE = (FDEADE * WDEDNE * HD * ETASD * ETAMDE);
    /* HL = HD */
    IRE = GMAOPE * (IRE + (FLIVEE * WLIVNE * (double)(HD)*ETASL * ETAMLE));
    TAU = 384.0 / SGBRT;
    *fERC = 0.04 * IRE * TAU;
    // cout << F1E  << " " << SG1 << " " << F10E << " " <<  SG10 << " " << F100E << " " <<SG100 << " " << F1000E << " " << SG1000 << endl;
    // cout << FDEADE << " " << SGBRDE << " " << FLIVEE << " " <<  SGBRLE << endl;
    // cout << IRE << " " << TAU << " " << GMAOPE << " " << pow(SGBRTE, 1.5) << " " << SGBRTE <<  endl;
    // cout << BETBAR << " " << BETOPE << endl;
    *fBI = (.301 * pow((*fSC * *fERC), 0.46)) * 10.0;
    ERC = *fERC;
    BI = *fBI;
    SC = *fSC;
    // Finally, calculate the Igntion Component
    double TMPPRM = 0.0, PNORM1 = 0.00232, PNORM2 = 0.99767;
    double QIGN = 0.0, CHI = 0.0, PI = 0.0, SCN = 0.0, PFI = 0.0;
    IC = 0.0;
    if (SCM <= 0)
        IC = 0;

    // Replace iTemp with the Nelson-derived fuel surface temperature
    TMPPRM = FuelTemperature;
    // TMPPRM = OneHourFM.meanWtdTemperature();
    QIGN = 144.5 - (0.266 * TMPPRM) - (0.00058 * TMPPRM * TMPPRM) - (0.01 * TMPPRM * MC1) + 18.54 * (1.0 - exp(-0.151 * MC1)) + 6.4 * MC1;

    if (QIGN >= 344.0)
        IC = 0;
    else
    {
        CHI = (344.0 - QIGN) / 10.0;
        if ((pow(CHI, 3.66) * 0.000923 / 50) <= PNORM1)
            IC = 0;
        else
        {
            PI = ((pow(CHI, 3.66) * 0.000923 / 50) - PNORM1) * 100.0 / PNORM2;
            if (PI < 0)
                PI = 0;
            if (PI > 100)
                PI = 100;
            SCN = 100.0 * SC / SCM;
            if (SCN > 100.0)
                SCN = 100.0;
            PFI = pow(SCN, 0.5);
            IC = 0.10 * PI * PFI;
        }
    }

    if (SC < 0.00001)
        IC = 0;
    *fIC = IC;

    /* Reset Just To Be Safe */
    W1 = L1 * CTA;
    W10 = L10 * CTA;
    W100 = L100 * CTA;
    W1000 = L1000 * CTA;
    WWOOD = LWOOD * CTA;
    WDROUGHT = LDROUGHT * CTA;
    return (1);
}

double NFDRS4::GetXDaysPrecipitation(int nDays)
{
	double startVal = 0.0, val = 0.0;
	if (nDays >= qPrecip.size())
		val = std::accumulate(qPrecip.begin(), qPrecip.end(), startVal);
	else
	{
		//return std::accumulate(qPrecip._Get_container()., qPrecip._Get_container().end(), startVal);
		int startDay = qPrecip.size() - nDays;
		for (int d = startDay; d < qPrecip.size(); d++)
		{
			val += qPrecip.at(d);
		}
	}
	return val;
}