# Parallel High Pass Filter (Project 2), on the course template

Three versions of the same filter, all using the template's `inputImage` / `createImage`
(System.Drawing) to read and save images:

| File | Version | How the rows are split |
|---|---|---|
| `src/HPF_Sequential.cpp` | Sequential | one row after the other |
| `src/HPF_OpenMP.cpp` | OpenMP | `#pragma omp parallel for schedule(static)` over the rows |
| `src/HPF_MPI.cpp` | MPI | `MPI_Scatterv` row strips, halo rows swapped with `MPI_Sendrecv`, `MPI_Gatherv` |
| `src/hpf_filter.h` | shared | kernel, `filterRow`, border handling (same code for all 3) |
| `src/image_io.h` | shared | the template's image read/write code |

Kernel (project statement): `0 -1 0 / -1 4 -1 / 0 -1 0`. Output pixel = `128 + response`
(flat areas mid-gray, edges light/dark), clamped to 0..255 by `createImage`.
Borders: border replication. **Bonus:** `-k 5`, `-k 7`, ... builds a k x k high pass kernel
(all -1, centre k*k-1, scaled by 4/(k*k-1)).

## GUI (HPF_GUI project)

`HPF_GUI` is a Windows window for testing everything without typing commands. It is only the
user interface: it starts the same `HPF_Sequential.exe`, `HPF_OpenMP.exe` and
`mpiexec -n P HPF_MPI.exe` programs as the command line, reads the time they print and shows the
image they save. The filter code in `src\` is not part of the GUI and is unchanged.

| file | what it does |
|---|---|
| `HPF_GUI/MainForm.h` | main window (image, kernel, version, buttons, results) |
| `HPF_GUI/AnalysisForm.h` | result window with images, bar chart and table |
| `HPF_GUI/HpfRunner.h` | starts the programs, reads the time, loads the output, compares images |
| `HPF_GUI/Theme.h` | colours and fonts |

What you can do in it:

* pick an image from `Data/Input` or **Browse...** for any png/jpg/bmp,
* choose the kernel size (3, 5, 7, 9 buttons or any odd k up to 31, the bonus),
* choose Sequential, OpenMP (number of threads) or MPI (number of processes) and press **Run filter**:
  input and output side by side, filter time, speedup against Sequential, and a check that the
  output is identical to `Data/Output/expected/<name>_k3.png` (k = 3) or to the Sequential output (other k),
* **Compare kernel sizes**: runs k = 3, 5, 7, 9 and shows the 4 outputs, times and a chart,
* **Compare the 3 versions**: Sequential, OpenMP and MPI on the same image and k, with outputs, times,
  speedup, efficiency and the identical-output check,
* **Scaling**: Sequential, OpenMP with 1, 2, 4, 8 threads and MPI with 1, 2, 4, 8 processes,
  chart + speedup/efficiency table (use a big image such as `synthetic_2048`),
* **Run all images**: every image in `Data/Input` with the selected version and k, chart + table,
* every run is added to the **Run history** tab (can be saved as CSV), and the **Program output** tab
  shows exactly what each program printed. Double-click an image to open it full size.

## Folder layout (same as the template expects)

```
<Solution folder>\
   Data\Input\              <- 21 test images (test.png = Lena + 20 more, see Data/IMAGES.md)
   Data\Output\             <- results: outputSequential_<name>.png, outputOpenMP_<name>.png, outputMPI_<name>.png
   Data\Output\expected\    <- correct 3x3 result for every input image (<name>_k3.png)
   src\                     <- the .cpp/.h files (shared by the three projects)
   HPF_Sequential\, HPF_OpenMP\, HPF_MPI\  <- one project each; the program runs from here, hence ..//Data
```

## Opening in Visual Studio

Unzip, then **double-click `hpf-template.sln`** (do not use File > Open Folder: that shows
"No Configurations"). The solution has four ready projects, all x64, Debug and Release:

| project | already set |
|---|---|
| HPF_GUI (startup project) | the window described above; building it also builds the other three |
| HPF_Sequential | /clr (.NET Framework 4.8), arguments `all` |
| HPF_OpenMP | /clr, Open MP Support = Yes, arguments `all -t 4` |
| HPF_MPI | /clr, MS-MPI include + lib + msmpi.lib, runs `mpiexec -n 4 ... all` |

To start the GUI: choose **Release** and **x64**, Build > Build Solution, then Ctrl+F5
(if another project starts, right-click HPF_GUI > Set as Startup Project).
Every project runs from its own folder, so `..\Data\Input` is found. To run another project,
right-click it > Set as Startup Project, then Ctrl+F5. To change the image, threads or
processes: right-click the project > Properties > Debugging > Command Arguments.

Needed once in the Visual Studio Installer: "Desktop development with C++" plus the
"C++/CLI support" component and the .NET Framework 4.8 targeting pack. HPF_MPI also needs the
MS-MPI SDK and runtime (see "MPI Installation.pdf"); without them only that project fails to build.
If Visual Studio asks to retarget the projects, press OK.

## Running

Run from the project folder (so `..//Data//Input//` is found). All arguments are optional.
In Visual Studio put them in Project > Properties > Debugging > Command Arguments.

```
HPF_Sequential.exe [image | all] [-k 3] [-r 10]
HPF_OpenMP.exe     [image | all] [-k 3] [-t 8] [-r 10]
mpiexec -n 4 HPF_MPI.exe [image | all] [-k 3] [-r 10]
```

* `image`: a name from Data/Input (`camera`, `retina.png`, ...) or a full path.
  Nothing given = `test` (Lena).
* `all`: runs every image in Data/Input one after the other, saves one output per image and
  prints a summary table (image, size, time) at the end, handy for the report.
* `-k` kernel size (odd), `-t` number of threads, `-n` number of processes, `-r` how many
  times the filter runs; the printed time is the average (one run of a 512x512 image takes
  only about 1 ms, which is below `clock()` resolution).
* The time covers the filtering only (not reading/saving the file). For MPI it also covers
  the scatter, halo exchange and gather, and the computation part is printed separately.
* For speedup measurements use the big images: `synthetic_2048` (2048x2048),
  `retina` (1411x1411) and `hubble` (1000x872). Small images finish in well under 1 ms.

## Timing for the report (different threads / processes)

After a Release x64 build, double-click `run_benchmark.bat`. It runs the big images
(synthetic_2048, retina, hubble, test) with kernels 3 and 7, Sequential once, OpenMP with
1, 2, 4, 8, 12 threads and MPI with 1, 2, 4, 8 processes, 50 runs each, and writes everything
to `benchmark_results.txt`. Edit the `set ...` lines at the top to change the lists.

`report_figures/` has input/output pictures (`io_<name>.png`) and the bonus comparison
(`bonus_kernel_sizes.png`, k = 3, 5, 7, 9) for the report.

## Test images (Data/Input)

| image | size | content |
|---|---|---|
| test (Lena) | 512x512 | portrait, the course image |
| astronaut, camera | 512x512 | portrait / classic cameraman |
| brick, grass, gravel | 512x512 | textures (lots of edges) |
| moon | 512x512 | low contrast |
| ihc | 512x512 | microscope image |
| cell | 550x660 | microscope, not square |
| coins | 384x303 | objects on a background |
| chelsea | 451x300 | cat photo |
| coffee | 600x400 | colour photo |
| horse | 400x328 | black silhouette (sharp edges) |
| hubble | 1000x872 | Hubble deep field (many small dots) |
| page, text | 384x191, 448x172 | scanned text, very wide images |
| rocket | 640x427 | photo |
| retina | 1411x1411 | large medical image |
| chessboard | 200x200 | synthetic squares, small |
| phantom | 400x400 | Shepp-Logan phantom (synthetic) |
| synthetic_2048 | 2048x2048 | generated shapes + noise, for timing |

Colour images are read as gray the template's way, (R+G+B)/3.
To compare a result with the correct one, open `Data/Output/outputSequential_<name>.png` next to
`Data/Output/expected/<name>_k3.png`: they must be identical (for `-k 3`).

## Checked

On Linux (g++ / OpenMPI, with a stand-in for System.Drawing) the Sequential, OpenMP and MPI
outputs are pixel-identical to an independent NumPy implementation for kernels 3, 5, 7,
1 to 16 processes, and images 1x1, 2x5, 7x333, 1000x777 and all 21 images in Data/Input
(`all` mode, kernels 3 and 5, OpenMP 4 threads, MPI 5 processes).
`Data/Output/expected/<name>_k3.png` is the expected 3x3 result for each input image.
