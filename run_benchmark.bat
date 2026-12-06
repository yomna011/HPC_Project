@echo off
REM ---------------------------------------------------------------------------
REM  run_benchmark.bat - times Sequential, OpenMP and MPI with different numbers
REM  of threads / processes and kernel sizes, for the report's comparison.
REM  First: Visual Studio > Release, x64 > Build > Rebuild Solution.
REM  Then double-click this file. Results go to benchmark_results.txt.
REM  Close other programs while it runs (it takes about 5 to 10 minutes).
REM ---------------------------------------------------------------------------
setlocal
cd /d "%~dp0"
set IMAGES=synthetic_2048 retina hubble test
set KERNELS=3 7
set THREADS=1 2 4 8 12
set PROCS=1 2 4 8
set R=50
set OUT=%~dp0benchmark_results.txt
set MPIEXEC=mpiexec
if defined MSMPI_BIN set MPIEXEC="%MSMPI_BIN%mpiexec.exe"

echo HPF benchmark, %date% %time%, %R% runs per measurement > "%OUT%"
for %%K in (%KERNELS%) do (
  for %%I in (%IMAGES%) do (
    echo Running %%I, kernel %%K ...
    pushd HPF_Sequential
    bin\Release\HPF_Sequential.exe %%I -k %%K -r %R% >> "%OUT%"
    popd
    for %%T in (%THREADS%) do (
      pushd HPF_OpenMP
      bin\Release\HPF_OpenMP.exe %%I -k %%K -t %%T -r %R% >> "%OUT%"
      popd
    )
    for %%P in (%PROCS%) do (
      pushd HPF_MPI
      %MPIEXEC% -n %%P bin\Release\HPF_MPI.exe %%I -k %%K -r %R% >> "%OUT%"
      popd
    )
  )
)
echo.
echo Done. Results are in benchmark_results.txt
pause
