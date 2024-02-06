#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cstdio>
#include "deadfuelmoisture.h"
#include "timer.h"
#include "device_vector.h"

using namespace std;

using vDFM = vector<DeadFuelMoisture>;
using vvDFM = vector<vDFM>;

using vd = vector<double>;
using vvd = vector<vd>;

// Read CSV file
vector<vector<double>> ReadFile(const string& filename = "data.csv")
{
	double fmc1 = 0, fmc10 = 0, fmc100 = 0, fmc1000 = 0;
	ifstream file("data.csv");
	if (!file.is_open())
	{
		cout << "Error opening file" << endl;
		exit(EXIT_FAILURE);
	}
	vector<vector<double>> data;
	string line, word;
	while (getline(file, line))
	{
		vector<double> row;
		stringstream ss(line);
		while (getline(ss, word, ','))
		{
			row.push_back(stod(word));
		}
		data.push_back(row);
	}
	file.close();

	return data;
}

void NelsonModel()
{
	auto data = ReadFile();
	const int T = data.size(), N = 1, M = 1; // T timesteps, NxM Grid

	printf("Memory Allocation Beginning...\n");

	vvDFM OneHourFM(N, vDFM(M, { 0.2, "One Hour" }));
	vvDFM TenHourFM(N, vDFM(M, { 0.64, "Ten Hour" }));
	vvDFM HundredHourFM(N, vDFM(M, { 2.0, "Hundred Hour" }));
	vvDFM ThousandHourFM(N, vDFM(M, { 6.4, "Thousand Hour" }));

	//TODO: Fix this
	vector<vvd> oneHourMedians(T, vvd(N, vd(M))); // TxNxM
	vector<vvd> tenHourMedians(T, vvd(N, vd(M))); // TxNxM
	vector<vvd> hundredHourMedians(T, vvd(N, vd(M))); // TxNxM
	vector<vvd> thousandHourMedians(T, vvd(N, vd(M))); // TxNxM

	printf("Memory Allocation Done.\n\n");

#pragma acc data copy(OneHourFM, TenHourFM, HundredHourFM, ThousandHourFM) copyin(data)
	{
#pragma acc parallel loop collapse(2)
		for (int i = 0; i < N; ++i)
		{
			for (int j = 0; j < M; ++j)
			{
				OneHourFM[i][j].setAdsorptionRate(0.462252733);
				TenHourFM[i][j].setAdsorptionRate(0.079548303);
				HundredHourFM[i][j].setAdsorptionRate(0.06);
				ThousandHourFM[i][j].setAdsorptionRate(0.06);

				OneHourFM[i][j].setMaximumLocalMoisture(0.35);
				TenHourFM[i][j].setMaximumLocalMoisture(0.35);
				HundredHourFM[i][j].setMaximumLocalMoisture(0.35);
				ThousandHourFM[i][j].setMaximumLocalMoisture(0.35);

				OneHourFM[i][j].setMoisture(data[0][8] / 100.);
				TenHourFM[i][j].setMoisture(data[0][8] / 100.);
				HundredHourFM[i][j].setMoisture(data[0][8] / 100.);
				ThousandHourFM[i][j].setMoisture(data[0][8] / 100.);
			}
		}

		// sequential loop
		for (int t = 0; t < T; ++t)
		{
			Timer timer;
			printf("\nTimestep: %d/%d...", (t+1), T);

			double year = data[t][0];
			double month = data[t][1];
			double day = data[t][2];
			double hour = data[t][3];
			double temp = data[t][4];
			double rh = data[t][5];
			double sr = data[t][6];
			double ppt = data[t][7];
			double fm = data[t][8];
			double bpr = 0.02179999999;

#pragma acc parallel loop collapse(2)
			for (int i = 0; i < N; ++i)
			{
				for (int j = 0; j < M; ++j)
				{
					OneHourFM[i][j].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
					oneHourMedians[t][i][j] = OneHourFM[i][j].medianRadialMoisture() * 100.0;

					TenHourFM[i][j].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
					tenHourMedians[t][i][j] = TenHourFM[i][j].medianRadialMoisture() * 100.0;

					HundredHourFM[i][j].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
					hundredHourMedians[t][i][j] = HundredHourFM[i][j].medianRadialMoisture() * 100.0;

					ThousandHourFM[i][j].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
					thousandHourMedians[t][i][j] = ThousandHourFM[i][j].medianRadialMoisture() * 100.0;
				}
			}
			// double fmc1 = OneHourFM[0][0].medianRadialMoisture() * 100;
			// double fmc10 = TenHourFM[0][0].medianRadialMoisture() * 100;
			// double fmc100 = HundredHourFM[0][0].medianRadialMoisture() * 100;
			// double fmc1000 = ThousandHourFM[0][0].medianRadialMoisture() * 100;

			printf("\tDone\n");
			// printf("\t1-h FM:    Nelson = %4.4f \n", fmc1);
			// printf("\t10-h FM:   Nelson = %4.4f Observation = %4.4f\n", fmc10, fm);
			// printf("\t100-h FM:  Nelson = %4.4f \n", fmc100);
			// printf("\t1000-h FM: Nelson = %4.4f \n", fmc1000);
		}
	}

	for (int t = 0; t < T; ++t)
	{
		double fmc1 = oneHourMedians[t][0][0];
		double fmc10 = tenHourMedians[t][0][0];
		double fmc100 = hundredHourMedians[t][0][0];
		double fmc1000 = thousandHourMedians[t][0][0];

		double fm = data[t][8];

		printf("\t1-h FM:    Nelson = %4.4f \n", fmc1);
		printf("\t10-h FM:   Nelson = %4.4f Observation = %4.4f\n", fmc10, fm);
		printf("\t100-h FM:  Nelson = %4.4f \n", fmc100);
		printf("\t1000-h FM: Nelson = %4.4f \n", fmc1000);
		printf("\n\n");
	}

}

int main()
{
	Timer t;
	NelsonModel();
	return EXIT_SUCCESS;
}
