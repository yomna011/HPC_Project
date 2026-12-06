// HpfRunner.h  -  the "logic" part of the GUI (no windows, no buttons here).
//
// The GUI does NOT contain the filter. It starts the three existing programs
//   HPF_Sequential.exe, HPF_OpenMP.exe, mpiexec -n P HPF_MPI.exe
// exactly as on the command line, reads the time they print, and loads the
// output image they save. So the measured code is the same code as in src\.
#pragma once

namespace HPFGui {

using namespace System;
using namespace System::IO;
using namespace System::Diagnostics;
using namespace System::Drawing;
using namespace System::Drawing::Imaging;
using namespace System::Globalization;
using namespace System::Collections::Generic;

// Which button started the run.
public enum class RunMode { Single, Kernels, Versions, Scaling, AllImages };

// One program run: version + workers + image + kernel size.
public ref class RunStep
{
public:
	String^ Version;     // "Sequential", "OpenMP" or "MPI"
	String^ ExePath;     // full path of the program
	String^ WorkDir;     // the project folder, so ..\Data\... is found
	String^ ImagePath;   // full path of the input image
	int Threads;         // OpenMP only
	int Procs;           // MPI only
	int K;               // kernel size

	RunStep() { Threads = 1; Procs = 1; K = 3; }

	int Workers()
	{
		if (Version == "OpenMP") return Threads;
		if (Version == "MPI") return Procs;
		return 1;
	}
	String^ WorkersText()
	{
		if (Version == "OpenMP")
		{
			if (Threads == 1) return "1 thread";
			return String::Format("{0} threads", Threads);
		}
		if (Version == "MPI")
		{
			if (Procs == 1) return "1 process";
			return String::Format("{0} processes", Procs);
		}
		return "1 thread";
	}
	String^ ImageName() { return Path::GetFileNameWithoutExtension(ImagePath); }
};

// A list of runs started by one button (run, compare kernels, ...).
public ref class RunJob
{
public:
	RunMode Mode;
	String^ Root;        // solution folder (has Data\Input)
	int Repeats;
	List<RunStep^>^ Steps;

	RunJob() { Steps = gcnew List<RunStep^>(); Repeats = 10; Mode = RunMode::Single; }
};

// What one run gave back.
public ref class RunResult
{
public:
	RunStep^ Step;
	bool Ok;
	double TimeMs;       // average filter time printed by the program
	double ComputeMs;    // MPI only: computation part (-1 otherwise)
	Bitmap^ Output;      // the saved output image, loaded into memory
	String^ OutputPath;
	String^ Log;         // command line + everything the program printed
	String^ Error;
	// filled in by the window after the run
	double Speedup;      // Sequential time / this time (-1 = unknown)
	int CheckState;      // 0 = no reference, 1 = identical, 2 = differs
	String^ CheckText;

	RunResult() { Ok = false; TimeMs = -1; ComputeMs = -1; Speedup = -1; CheckState = 0; CheckText = ""; }
};

public ref class Runner abstract sealed
{
public:
	// Walk up from the GUI's exe folder until a folder with Data\Input is found.
	static String^ FindRoot(String^ start)
	{
		DirectoryInfo^ d = gcnew DirectoryInfo(start);
		for (int i = 0; i < 8 && d != nullptr; i++)
		{
			if (Directory::Exists(Path::Combine(d->FullName, "Data", "Input"))) return d->FullName;
			d = d->Parent;
		}
		return nullptr;
	}

	// <root>\HPF_X\bin\Release\HPF_X.exe (Release preferred, Debug as fallback)
	static String^ FindExe(String^ root, String^ project)
	{
		String^ exe = String::Concat(project, ".exe");
		String^ bin = Path::Combine(root, project, "bin");
		String^ rel = Path::Combine(bin, "Release", exe);
		if (File::Exists(rel)) return rel;
		String^ dbg = Path::Combine(bin, "Debug", exe);
		if (File::Exists(dbg)) return dbg;
		return nullptr;
	}

	static String^ MpiExec()
	{
		String^ bin = Environment::GetEnvironmentVariable("MSMPI_BIN");
		if (!String::IsNullOrEmpty(bin))
		{
			String^ p = Path::Combine(bin, "mpiexec.exe");
			if (File::Exists(p)) return p;
		}
		String^ def = "C:\\Program Files\\Microsoft MPI\\Bin\\mpiexec.exe";
		if (File::Exists(def)) return def;
		return "mpiexec.exe";   // hope it is on PATH
	}

	// Every image in a folder, sorted by name.
	static List<String^>^ ListImages(String^ folder)
	{
		List<String^>^ files = gcnew List<String^>();
		if (!Directory::Exists(folder)) return files;
		array<String^>^ patterns = { "*.png", "*.jpg", "*.jpeg", "*.bmp" };
		for each (String^ pat in patterns)
			for each (String^ f in Directory::GetFiles(folder, pat))
				files->Add(f);
		files->Sort(StringComparer::OrdinalIgnoreCase);
		return files;
	}

	// Load an image into memory (32 bit, exact pixels) without locking the file,
	// so the program can overwrite it on the next run.
	static Bitmap^ LoadBitmap(String^ path)
	{
		array<Byte>^ bytes = File::ReadAllBytes(path);
		MemoryStream^ ms = gcnew MemoryStream(bytes);
		Bitmap^ src = gcnew Bitmap(ms);
		Bitmap^ copy = gcnew Bitmap(src->Width, src->Height, PixelFormat::Format32bppArgb);
		Graphics^ g = Graphics::FromImage(copy);
		g->CompositingMode = Drawing2D::CompositingMode::SourceCopy;
		g->InterpolationMode = Drawing2D::InterpolationMode::NearestNeighbor;
		g->PixelOffsetMode = Drawing2D::PixelOffsetMode::Half;
		g->DrawImage(src, 0, 0, src->Width, src->Height);
		delete g;
		delete src;
		delete ms;
		return copy;
	}

	// Number of pixels that differ (gray value) between two images of the same size.
	// Returns -1 if the sizes differ.
	static long long CountDiff(Bitmap^ a, Bitmap^ b)
	{
		if (a == nullptr || b == nullptr || a->Width != b->Width || a->Height != b->Height) return -1;
		System::Drawing::Rectangle rect(0, 0, a->Width, a->Height);
		BitmapData^ da = a->LockBits(rect, ImageLockMode::ReadOnly, PixelFormat::Format32bppArgb);
		BitmapData^ db = b->LockBits(rect, ImageLockMode::ReadOnly, PixelFormat::Format32bppArgb);
		long long diff = 0;
		unsigned char* pa = (unsigned char*)da->Scan0.ToPointer();
		unsigned char* pb = (unsigned char*)db->Scan0.ToPointer();
		for (int y = 0; y < a->Height; y++)
		{
			unsigned char* ra = pa + (long long)y * da->Stride;
			unsigned char* rb = pb + (long long)y * db->Stride;
			for (int x = 0; x < a->Width; x++)
			{
				int i = x * 4;
				if (ra[i] != rb[i] || ra[i + 1] != rb[i + 1] || ra[i + 2] != rb[i + 2]) diff++;
			}
		}
		a->UnlockBits(da);
		b->UnlockBits(db);
		return diff;
	}

	// "time: 12.5 ms (average ..." -> 12.5   (-1 if not found)
	static double ParseMs(String^ text, String^ key)
	{
		int i = text->IndexOf(key);
		if (i < 0) return -1;
		i += key->Length;
		int j = text->IndexOf("ms", i);
		if (j < 0) return -1;
		String^ num = text->Substring(i, j - i)->Trim();
		double v = 0;
		if (Double::TryParse(num, NumberStyles::Float, CultureInfo::InvariantCulture, v)) return v;
		return -1;
	}

	// Path of the file the program saves: Data\Output\output<Version>_<image>.png
	static String^ OutputPathFor(String^ root, RunStep^ s)
	{
		return Path::Combine(root, "Data", "Output",
			String::Format("output{0}_{1}.png", s->Version, s->ImageName()));
	}

	// Run the program once with kernel size k (called on a background thread).
	static RunResult^ RunOne(RunJob^ job, RunStep^ s)
	{
		RunResult^ res = gcnew RunResult();
		res->Step = s;
		res->OutputPath = OutputPathFor(job->Root, s);

		String^ args = String::Format("\"{0}\" -k {1} -r {2}", s->ImagePath, s->K, job->Repeats);
		ProcessStartInfo^ psi = gcnew ProcessStartInfo();
		if (s->Version == "MPI")
		{
			psi->FileName = MpiExec();
			psi->Arguments = String::Format("-n {0} \"{1}\" {2}", s->Procs, s->ExePath, args);
		}
		else if (s->Version == "OpenMP")
		{
			psi->FileName = s->ExePath;
			psi->Arguments = String::Format("{0} -t {1}", args, s->Threads);
		}
		else
		{
			psi->FileName = s->ExePath;
			psi->Arguments = args;
		}
		psi->WorkingDirectory = s->WorkDir;
		psi->UseShellExecute = false;
		psi->RedirectStandardOutput = true;
		psi->RedirectStandardError = true;
		psi->CreateNoWindow = true;

		String^ cmd = String::Format("> {0} {1}", Path::GetFileName(psi->FileName), psi->Arguments);

		// remove the old result so an old picture is never shown by mistake
		try { if (File::Exists(res->OutputPath)) File::Delete(res->OutputPath); }
		catch (Exception^) {}

		String^ outText = "";
		String^ errText = "";
		int exitCode = 0;
		try
		{
			Process^ p = Process::Start(psi);
			System::Threading::Tasks::Task<String^>^ errTask = p->StandardError->ReadToEndAsync();
			outText = p->StandardOutput->ReadToEnd();
			p->WaitForExit();
			errText = errTask->Result;
			exitCode = p->ExitCode;
			delete p;
		}
		catch (Exception^ ex)
		{
			res->Error = (s->Version == "MPI")
				? String::Format("Could not start mpiexec ({0}). Is MS-MPI installed?", ex->Message)
				: String::Format("Could not start the program: {0}", ex->Message);
			res->Log = String::Format("{0}\r\n{1}\r\n\r\n", cmd, res->Error);
			return res;
		}

		res->Log = String::Format("{0}\r\n{1}{2}\r\n", cmd,
			outText->Replace("\r\n", "\n")->Replace("\n", "\r\n"),
			String::IsNullOrEmpty(errText) ? String::Empty : String::Concat("[stderr]\r\n", errText->Replace("\r\n", "\n")->Replace("\n", "\r\n")));

		res->TimeMs = ParseMs(outText, "time:");
		res->ComputeMs = ParseMs(outText, "computation:");
		if (res->TimeMs < 0 || !File::Exists(res->OutputPath))
		{
			res->Error = String::Format("The program did not finish correctly (exit code {0}). See the Program output tab.", exitCode);
			return res;
		}
		try { res->Output = LoadBitmap(res->OutputPath); }
		catch (Exception^ ex)
		{
			res->Error = String::Format("Could not read the output image: {0}", ex->Message);
			return res;
		}
		res->Ok = true;
		return res;
	}
};

}
