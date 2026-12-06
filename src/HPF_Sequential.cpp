// HPF_Sequential.cpp  -  Parallel High Pass Filter, SEQUENTIAL version
// Built on the course template (System.Drawing for reading/writing images).
//
// Usage:   HPF_Sequential.exe [image | all] [-k kernelSize] [-r repeats]
// Examples:
//   HPF_Sequential.exe                 -> Data/Input/test.png
//   HPF_Sequential.exe camera -k 5     -> Data/Input/camera.png, 5x5 kernel
//   HPF_Sequential.exe all             -> every image in Data/Input, then a summary table
// Output: Data/Output/outputSequential_<image name>.png
#include <iostream>
#include <iomanip>
#include <ctime>
#include "hpf_filter.h"
#include "image_io.h"
using namespace std;

// Filter one image, save the result, return the average time in ms.
double runOne(const string& img, int k, int repeats, int& W, int& H)
{
	int ImageWidth = 4, ImageHeight = 4;
	int* imageData = loadImage(img, &ImageWidth, &ImageHeight);
	W = ImageWidth; H = ImageHeight;
	Kernel K = buildKernel(k);
	int* result = new int[W * H];

	int start_s = clock();
	for (int rep = 0; rep < repeats; rep++)
	{
		// add r replicated rows above and below the image (top/bottom border)
		vector<int> padded = makePadded(imageData, H, W, K.r, true, true);
		const int* first = padded.data() + K.r * W;
		filterRows(first, H, W, K, result);               // one row after the other
	}
	int stop_s = clock();
	double TotalTime = (stop_s - start_s) / double(CLOCKS_PER_SEC) * 1000 / repeats;

	cout << "Sequential | " << imageName(img) << " " << W << "x" << H << " | kernel " << K.k << "x" << K.k << endl;
	createImage(result, W, H, "outputSequential_" + imageName(img));
	cout << "time: " << TotalTime << " ms (average of " << repeats << " runs)" << endl << endl;

	delete[] imageData;
	delete[] result;
	return TotalTime;
}

int main(int argc, char** argv)
{
	string arg = pathArg(argc, argv, "test");
	int k = intArg(argc, argv, "-k", 3);        // kernel size (bonus: any odd size)
	int repeats = intArg(argc, argv, "-r", 10); // run several times, report the average
	if (repeats < 1) repeats = 1;

	vector<string> images;
	if (isAll(arg)) images = listImages(INPUT_DIR);
	else images.push_back(resolveImage(arg));

	vector<double> times(images.size());
	vector<int> ws(images.size()), hs(images.size());
	for (size_t i = 0; i < images.size(); i++)
		times[i] = runOne(images[i], k, repeats, ws[i], hs[i]);

	if (images.size() > 1)
	{
		cout << "Summary (Sequential, kernel " << buildKernel(k).k << ", " << images.size() << " images)" << endl;
		cout << left << setw(18) << "image" << setw(12) << "size" << "time (ms)" << endl;
		for (size_t i = 0; i < images.size(); i++)
			cout << left << setw(18) << imageName(images[i])
			     << setw(12) << (to_string(ws[i]) + "x" + to_string(hs[i])) << times[i] << endl;
	}
	return 0;
}
