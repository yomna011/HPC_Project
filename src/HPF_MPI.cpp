
// Output: Data/Output/outputMPI_<image name>.png


#include <iostream>
#include <iomanip>
#include <mpi.h>
#include "hpf_filter.h"
#include "image_io.h"
using namespace std;


void runOne(const string& img, int k, int repeats, int rank, int size,
            int& outW, int& outH, double& outTotal, double& outCompute)
{
	int ImageWidth = 0, ImageHeight = 0;
	int* imageData = nullptr;
	if (rank == 0)   // only rank 0 touches the file
		imageData = loadImage(img, &ImageWidth, &ImageHeight);

	
	int dims[2] = { ImageWidth, ImageHeight };
	MPI_Bcast(dims, 2, MPI_INT, 0, MPI_COMM_WORLD);
	int W = dims[0], H = dims[1];
	Kernel K = buildKernel(k);
	int r = K.r;

	int active = size;
	if (H < active * r) active = H / r > 0 ? H / r : 1;

	vector<int> rowCount(size, 0), counts(size, 0), displs(size, 0);
	for (int p = 0; p < active; p++) rowCount[p] = H / active + (p < H % active ? 1 : 0);
	for (int p = 0, off = 0; p < size; p++)
	{
		counts[p] = rowCount[p] * W;
		displs[p] = off;
		off += counts[p];
	}
	int myRows = rowCount[rank];
	bool isActive = rank < active;
	int up   = (isActive && rank > 0)          ? rank - 1 : MPI_PROC_NULL;
	int down = (isActive && rank < active - 1) ? rank + 1 : MPI_PROC_NULL;

	vector<int> myStrip((size_t)myRows * W + 1);
	vector<int> myOut((size_t)myRows * W + 1);
	int* result = (rank == 0) ? new int[W * H] : nullptr;
	if (rank == 0 && size > active)
		cout << "note: image has only " << H << " rows, so " << active
		     << " of " << size << " processes get work" << endl;

	double computeTime = 0;
	MPI_Barrier(MPI_COMM_WORLD);
	double start_s = MPI_Wtime();
	for (int rep = 0; rep < repeats; rep++)
	{

		MPI_Scatterv(imageData, counts.data(), displs.data(), MPI_INT,
		             myStrip.data(), counts[rank], MPI_INT, 0, MPI_COMM_WORLD);

		
		vector<int> work = makePadded(myStrip.data(), myRows, W, r, up == MPI_PROC_NULL, down == MPI_PROC_NULL);
		int* first = work.data() + (size_t)r * W;

		
		if (isActive)
		{
			
			MPI_Sendrecv(first, r * W, MPI_INT, up, 0,
			             first + (size_t)myRows * W, r * W, MPI_INT, down, 0,
			             MPI_COMM_WORLD, MPI_STATUS_IGNORE);
			
			MPI_Sendrecv(first + (size_t)(myRows - r) * W, r * W, MPI_INT, down, 1,
			             work.data(), r * W, MPI_INT, up, 1,
			             MPI_COMM_WORLD, MPI_STATUS_IGNORE);
		}

		
		double c0 = MPI_Wtime();
		filterRows(first, myRows, W, K, myOut.data());
		computeTime += MPI_Wtime() - c0;

		
		MPI_Gatherv(myOut.data(), counts[rank], MPI_INT,
		            result, counts.data(), displs.data(), MPI_INT, 0, MPI_COMM_WORLD);
	}
	double stop_s = MPI_Wtime();

	// slowest process decides the compute time
	double maxCompute = 0;
	MPI_Reduce(&computeTime, &maxCompute, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

	if (rank == 0)
	{
		double TotalTime = (stop_s - start_s) * 1000 / repeats;
		cout << "MPI | " << size << " processes | " << imageName(img) << " " << W << "x" << H
		     << " | kernel " << K.k << "x" << K.k << endl;
		createImage(result, W, H, "outputMPI_" + imageName(img));
		cout << "time: " << TotalTime << " ms (average of " << repeats << " runs)" << endl;
		cout << "  of which computation: " << maxCompute * 1000 / repeats
		     << " ms, the rest is communication" << endl << endl;
		outW = W; outH = H;
		outTotal = TotalTime;
		outCompute = maxCompute * 1000 / repeats;
		delete[] imageData;
		delete[] result;
	}
}

int main(int argc, char** argv)
{
	MPI_Init(&argc, &argv);
	int rank, size;
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
	MPI_Comm_size(MPI_COMM_WORLD, &size);   

	int k = intArg(argc, argv, "-k", 3);
	int repeats = intArg(argc, argv, "-r", 10);
	if (repeats < 1) repeats = 1;

	
	string arg = pathArg(argc, argv, "test");
	vector<string> images;
	if (rank == 0)
	{
		if (isAll(arg)) images = listImages(INPUT_DIR);
		else images.push_back(resolveImage(arg));
	}
	int n = (int)images.size();
	MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);

	vector<int> ws(n), hs(n);
	vector<double> total(n), compute(n);
	for (int i = 0; i < n; i++)
		runOne(rank == 0 ? images[i] : string(), k, repeats, rank, size, ws[i], hs[i], total[i], compute[i]);

	if (rank == 0 && n > 1)
	{
		cout << "Summary (MPI, " << size << " processes, kernel " << buildKernel(k).k << ", "
		     << n << " images)" << endl;
		cout << left << setw(18) << "image" << setw(12) << "size" << setw(14) << "time (ms)"
		     << "computation (ms)" << endl;
		for (int i = 0; i < n; i++)
			cout << left << setw(18) << imageName(images[i])
			     << setw(12) << (to_string(ws[i]) + "x" + to_string(hs[i]))
			     << setw(14) << total[i] << compute[i] << endl;
	}
	MPI_Finalize();
	return 0;
}
