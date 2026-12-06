// HPF_OpenMP.cpp  -  Parallel High Pass Filter, OPENMP version (shared memory)
// Built on the course template (System.Drawing for reading/writing images).
// Visual Studio: Project > Properties > C/C++ > Language > Open MP Support = Yes

// Output: Data/Output/outputOpenMP_<image name>.png
#include <iostream>
#include <iomanip>
#include <omp.h>
#include "hpf_filter.h"
#include "image_io.h"
using namespace std;


#pragma managed(push, off)

void filterRowsParallel(const int* first, int H, int W, const Kernel& K, int* result)
{
	#pragma omp parallel for schedule(static)
	for (int y = 0; y < H; y++)
		filterRow(first + (size_t)y * W, W, K, result + (size_t)y * W);
}
#pragma managed(pop)

// Filter one image, save the result, return the average time in ms.
double runOne(const string& img, int k, int threads, int repeats, int& W, int& H)
{
	int ImageWidth = 4, ImageHeight = 4;
	int* imageData = loadImage(img, &ImageWidth, &ImageHeight);
	W = ImageWidth; H = ImageHeight;
	Kernel K = buildKernel(k);
	int* result = new int[W * H];

	double start_s = omp_get_wtime();
	for (int rep = 0; rep < repeats; rep++)
	{
		vector<int> padded = makePadded(imageData, H, W, K.r, true, true);
		const int* first = padded.data() + K.r * W;
		filterRowsParallel(first, H, W, K, result);
	}
	double stop_s = omp_get_wtime();
	double TotalTime = (stop_s - start_s) * 1000 / repeats;

	cout << "OpenMP | " << threads << " threads | " << imageName(img) << " " << W << "x" << H
	     << " | kernel " << K.k << "x" << K.k << endl;
	createImage(result, W, H, "outputOpenMP_" + imageName(img));
	cout << "time: " << TotalTime << " ms (average of " << repeats << " runs)" << endl << endl;

	delete[] imageData;
	delete[] result;
	return TotalTime;
}

int main(int argc, char** argv)
{
	string arg = pathArg(argc, argv, "test");
	int k = intArg(argc, argv, "-k", 3);
	int threads = intArg(argc, argv, "-t", omp_get_max_threads()); // number of threads is dynamic
	int repeats = intArg(argc, argv, "-r", 10);
	if (threads < 1) threads = 1;
	if (repeats < 1) repeats = 1;
	omp_set_num_threads(threads);

	vector<string> images;
	if (isAll(arg)) images = listImages(INPUT_DIR);
	else images.push_back(resolveImage(arg));

	vector<double> times(images.size());
	vector<int> ws(images.size()), hs(images.size());
	for (size_t i = 0; i < images.size(); i++)
		times[i] = runOne(images[i], k, threads, repeats, ws[i], hs[i]);

	if (images.size() > 1)
	{
		cout << "Summary (OpenMP, " << threads << " threads, kernel " << buildKernel(k).k << ", "
		     << images.size() << " images)" << endl;
		cout << left << setw(18) << "image" << setw(12) << "size" << "time (ms)" << endl;
		for (size_t i = 0; i < images.size(); i++)
			cout << left << setw(18) << imageName(images[i])
			     << setw(12) << (to_string(ws[i]) + "x" + to_string(hs[i])) << times[i] << endl;
	}
	return 0;
}
