#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include "deadfuelmoisture.h"
#include "timer.h"

using namespace std;

using vDFM = vector<DeadFuelMoisture>;
using vvDFM = vector<vDFM>;

vector<vector<double>> ReadFile(const string &filename = "data.csv")
{
	double fmc1 = 0, fmc10 = 0, fmc100 = 0, fmc1000 = 0;
	// Read CSV file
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
	const int T = data.size(), N = 500, M = 500; // T timesteps, NxM Grid

	printf("Memory Allocation Beginning...\n");

	vvDFM OneHourFM(N, vDFM(M, {0.2, "One Hour"}));
	vvDFM TenHourFM(N, vDFM(M, {0.64, "Ten Hour"}));
	vvDFM HundredHourFM(N, vDFM(M, {2.0, "Hundred Hour"}));
	vvDFM ThousandHourFM(N, vDFM(M, {6.4, "Thousand Hour"}));

	printf("Memory Allocation Done.\n");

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
			printf("Timestep: %d/%d...", t, T);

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
					// double fmc1 = OneHourFM[i][j].medianRadialMoisture() * 100;

					TenHourFM[i][j].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
					// double fmc10 = TenHourFM[i][j].medianRadialMoisture() * 100;

					HundredHourFM[i][j].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
					// double fmc100 = HundredHourFM[i][j].medianRadialMoisture() * 100;

					ThousandHourFM[i][j].update(year, month, day, hour, 0, 0, temp, rh, sr, ppt, bpr, true);
					// double fmc1000 = ThousandHourFM[i][j].medianRadialMoisture() * 100;
				}
			}

			printf("Done\t", t);
		}
	}
}

int main()
{
	Timer t;
	NelsonModel();
	return EXIT_SUCCESS;
}
