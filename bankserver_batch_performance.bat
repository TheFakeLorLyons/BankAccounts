@echo off
setlocal enabledelayedexpansion

echo ================================================================
echo          Bank Server Performance Comparison Tool
echo ================================================================
echo.

set BANKING_DIR=%USERPROFILE%\Documents\BankingApp
if not exist "%BANKING_DIR%" mkdir "%BANKING_DIR%"

echo Current directory: %BANKING_DIR%
echo.

:MAIN_MENU
echo Choose an option:
echo 1. Enable performance logging (create flag file)
echo 2. Run polling vs event-driven comparison
echo 3. Monitor idle CPU usage
echo 4. View performance results
echo 5. Clean up test data
echo 6. Exit
echo.
set /p choice="Enter your choice (1-6): "

if "%choice%"=="1" goto ENABLE_LOGGING
if "%choice%"=="2" goto RUN_COMPARISON  
if "%choice%"=="3" goto MONITOR_IDLE
if "%choice%"=="4" goto VIEW_RESULTS
if "%choice%"=="5" goto CLEANUP
if "%choice%"=="6" goto EXIT
echo Invalid choice. Please try again.
goto MAIN_MENU

:ENABLE_LOGGING
echo.
echo Creating performance logging flag file...
echo. > "%BANKING_DIR%\enable_performance_log.flag"
echo Performance logging enabled!
echo Make sure to recompile your BankServer with the PerformanceMonitor code.
echo.
pause
goto MAIN_MENU

:RUN_COMPARISON
echo.
echo ================================================================
echo                PERFORMANCE COMPARISON TEST
echo ================================================================
echo.
echo This will test both polling and event-driven approaches.
echo.
echo Step 1: Testing POLLING approach
echo ----------------------------------------
echo 1. Make sure your BankServer is compiled with the OLD polling code
echo    - In BankServer.cpp, change line in processRequestFile():
echo      g_perfMonitor.endRequest(request, "polling");
echo    - Use simpleStart() method instead of start()
echo 2. Start your BankServer 
echo 3. Press any key when ready...
pause

echo Running benchmark for polling approach...
rem Look for benchmark executable in current directory or project output
if exist "Debug\BankServerBenchmark.exe" (
    Debug\BankServerBenchmark.exe
) else if exist "Release\BankServerBenchmark.exe" (
    Release\BankServerBenchmark.exe
) else if exist "x64\Debug\BankServerBenchmark.exe" (
    x64\Debug\BankServerBenchmark.exe
) else if exist "x64\Release\BankServerBenchmark.exe" (
    x64\Release\BankServerBenchmark.exe
) else if exist "BankServerBenchmark.exe" (
    BankServerBenchmark.exe
) else (
    echo Error: BankServerBenchmark.exe not found!
    echo Please compile the benchmark tool first.
    echo Looking in these locations:
    echo   - Debug\BankServerBenchmark.exe
    echo   - Release\BankServerBenchmark.exe
    echo   - x64\Debug\BankServerBenchmark.exe
    echo   - x64\Release\BankServerBenchmark.exe
    echo   - BankServerBenchmark.exe
    pause
    goto MAIN_MENU
)

echo.
echo Step 2: Testing EVENT-DRIVEN approach  
echo ----------------------------------------
echo 1. Stop your current BankServer (Ctrl+C)
echo 2. Recompile with the NEW event-driven code:
echo    - In BankServer.cpp, change line in processRequestFile():
echo      g_perfMonitor.endRequest(request, "event-driven");
echo    - Use start() method instead of simpleStart()
echo 3. Start your BankServer again
echo 4. Press any key when ready...
pause

echo Running benchmark for event-driven approach...
if exist "Debug\BankServerBenchmark.exe" (
    Debug\BankServerBenchmark.exe
) else if exist "Release\BankServerBenchmark.exe" (
    Release\BankServerBenchmark.exe
) else if exist "x64\Debug\BankServerBenchmark.exe" (
    x64\Debug\BankServerBenchmark.exe
) else if exist "x64\Release\BankServerBenchmark.exe" (
    x64\Release\BankServerBenchmark.exe
) else if exist "BankServerBenchmark.exe" (
    BankServerBenchmark.exe
) else (
    echo Error: BankServerBenchmark.exe not found!
)

echo.
echo Comparison complete! Check the results below.
goto VIEW_RESULTS

:MONITOR_IDLE
echo.
echo ================================================================
echo                   IDLE CPU MONITORING
echo ================================================================
echo.
echo This will monitor your BankServer's CPU usage when idle.
echo Make sure your BankServer is running but not processing requests.
echo.
echo Press any key to start 30-second monitoring...
pause

if exist "Debug\BankServerBenchmark.exe" (
    echo Running idle CPU monitoring...
    Debug\BankServerBenchmark.exe
) else if exist "Release\BankServerBenchmark.exe" (
    echo Running idle CPU monitoring...
    Release\BankServerBenchmark.exe
) else if exist "x64\Debug\BankServerBenchmark.exe" (
    echo Running idle CPU monitoring...
    x64\Debug\BankServerBenchmark.exe
) else if exist "x64\Release\BankServerBenchmark.exe" (
    echo Running idle CPU monitoring...
    x64\Release\BankServerBenchmark.exe
) else if exist "BankServerBenchmark.exe" (
    echo Running idle CPU monitoring...
    BankServerBenchmark.exe
) else (
    echo Error: BankServerBenchmark.exe not found!
    echo Please compile the benchmark tool first.
)
echo.
pause
goto MAIN_MENU

:VIEW_RESULTS
echo.
echo ================================================================
echo                   PERFORMANCE RESULTS
echo ================================================================
echo.

if exist "%BANKING_DIR%\performance_log.csv" (
    echo Performance log found: %BANKING_DIR%\performance_log.csv
    echo Record count: 
    for /f %%i in ('type "%BANKING_DIR%\performance_log.csv" ^| find /c /v ""') do echo   %%i lines
    echo.
    
    echo Would you like to:
    echo 1. View raw CSV data
    echo 2. Run Python analysis (requires Python + pandas/matplotlib)
    echo 3. View last 10 entries
    echo 4. Back to main menu
    echo.
    set /p view_choice="Enter choice (1-4): "
    
    if "!view_choice!"=="1" (
        echo.
        echo Raw CSV data:
        type "%BANKING_DIR%\performance_log.csv"
        echo.
        pause
    ) else if "!view_choice!"=="2" (
        echo.
        echo Running Python analysis...
        rem Look for the Python script in Resource Files or current directory
        if exist "bankserver_performance_analysis.py" (
            python bankserver_performance_analysis.py
        ) else if exist "..\bankserver_performance_analysis.py" (
            python ..\bankserver_performance_analysis.py
        ) else (
            echo Error: bankserver_performance_analysis.py not found!
            echo Please make sure the Python analysis script is in the same directory.
        )
        pause
    ) else if "!view_choice!"=="3" (
        echo.
        echo Last 10 performance entries:
        powershell "Get-Content '%BANKING_DIR%\performance_log.csv' | Select-Object -Last 11"
        echo.
        pause
    )
) else (
    echo No performance log found.
    echo Make sure to:
    echo 1. Enable performance logging (option 1)
    echo 2. Run your BankServer with some requests
    echo 3. Check again
    echo.
    pause
)
goto MAIN_MENU

:CLEANUP
echo.
echo ================================================================
echo                      CLEANUP
echo ================================================================
echo.
echo This will delete test files and logs.
echo.
echo Files to be deleted:
if exist "%BANKING_DIR%\performance_log.csv" echo   - performance_log.csv
if exist "%BANKING_DIR%\enable_performance_log.flag" echo   - enable_performance_log.flag  
if exist "%BANKING_DIR%\performance_summary.txt" echo   - performance_summary.txt
if exist "%BANKING_DIR%\bank_request.txt" echo   - bank_request.txt
if exist "%BANKING_DIR%\bank_response.txt" echo   - bank_response.txt
echo.

set /p confirm="Are you sure? (y/n): "
if /i "%confirm%"=="y" (
    echo.
    echo Cleaning up...
    if exist "%BANKING_DIR%\performance_log.csv" del "%BANKING_DIR%\performance_log.csv"
    if exist "%BANKING_DIR%\enable_performance_log.flag" del "%BANKING_DIR%\enable_performance_log.flag"
    if exist "%BANKING_DIR%\performance_summary.txt" del "%BANKING_DIR%\performance_summary.txt" 
    if exist "%BANKING_DIR%\bank_request.txt" del "%BANKING_DIR%\bank_request.txt"
    if exist "%BANKING_DIR%\bank_response.txt" del "%BANKING_DIR%\bank_response.txt"
    echo Cleanup complete!
) else (
    echo Cleanup cancelled.
)
echo.
pause
goto MAIN_MENU

:EXIT
echo.
echo Thank you for using the Bank Server Performance Comparison Tool!
echo.
pause
exit /b 0