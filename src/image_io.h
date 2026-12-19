// image_io.h

#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <msclr\marshal_cppstd.h>

#using <mscorlib.dll>
#using <System.dll>
#using <System.Drawing.dll>
#using <System.Windows.Forms.dll>

using namespace std;
using namespace msclr::interop;

int* inputImage(int* w, int* h, System::String^ imagePath) // put the size of image in w & h
{
	int* input;

	System::Drawing::Bitmap BM(imagePath);

	*w = BM.Width;
	*h = BM.Height;
	input = new int[BM.Height * BM.Width];
	for (int i = 0; i < BM.Height; i++)
	{
		for (int j = 0; j < BM.Width; j++)
		{
			System::Drawing::Color c = BM.GetPixel(j, i);
			input[i * BM.Width + j] = ((c.R + c.B + c.G) / 3); // gray scale value equals the average of RGB values
		}
	}
	return input;
}

void createImage(int* image, int width, int height, const std::string& name)
{
	System::Drawing::Bitmap MyNewImage(width, height);

	for (int i = 0; i < MyNewImage.Height; i++)
	{
		for (int j = 0; j < MyNewImage.Width; j++)
		{
			if (image[i * width + j] < 0)
			{
				image[i * width + j] = 0;
			}
			if (image[i * width + j] > 255)
			{
				image[i * width + j] = 255;
			}
			System::Drawing::Color c = System::Drawing::Color::FromArgb(image[i * MyNewImage.Width + j], image[i * MyNewImage.Width + j], image[i * MyNewImage.Width + j]);
			MyNewImage.SetPixel(j, i, c);
		}
	}
	System::String^ path = marshal_as<System::String^>("..//Data//Output//" + name + ".png");
	MyNewImage.Save(path);
	cout << "result Image Saved: Data/Output/" << name << ".png" << endl;
}


int* loadImage(const std::string& path, int* w, int* h)
{
	System::String^ imagePath = marshal_as<System::String^>(path);
	return inputImage(w, h, imagePath);
}


std::vector<std::string> listImages(const std::string& folder)
{
	std::vector<std::string> files;
	const char* patterns[] = { "*.png", "*.jpg", "*.jpeg", "*.bmp" };
	System::String^ dir = marshal_as<System::String^>(folder);
	for (int p = 0; p < 4; p++)
	{
		System::String^ pattern = marshal_as<System::String^>(patterns[p]);
		for each (System::String^ f in System::IO::Directory::GetFiles(dir, pattern))
			files.push_back(marshal_as<std::string>(f));
	}
	std::sort(files.begin(), files.end());
	return files;
}
