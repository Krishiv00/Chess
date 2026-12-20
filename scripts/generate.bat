@echo off

if not exist ../include/Chess/BookData.inc echo {0x0, 0, 0, 0},> ../include/Chess/BookData.inc

echo Compiling generator...
g++ -I../include -std=c++23 opening_book_generator.cpp ../src/Chess/*.cpp -o book

if errorlevel 1 (
    echo ERROR: Compilation failed
    exit /b 1
)

echo Generating opening book...
.\book > ../include/Chess/BookData.inc

if errorlevel 1 (
    echo ERROR: Book generation failed
    exit /b 1
)

echo Cleaning up...
del /q book.exe

echo Done! Opening book saved to BookData.inc
