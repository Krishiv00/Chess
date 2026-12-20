@echo off

if not exist ../include/Chess/BookMoves.inc echo {0x0, 0, 0, 0},> ../include/Chess/BookMoves.inc
if not exist ../include/Chess/Openings.inc echo {0x0, ""},> ../include/Chess/Openings.inc

echo Compiling generator...
g++ -I../include -std=c++23 opening_book_generator.cpp ../src/Chess/*.cpp -o book

if errorlevel 1 (
    echo ERROR: Compilation failed
    exit /b 1
)

echo Generating opening book...
.\book Openings.tsv ../include/Chess/BookMoves.inc ../include/Chess/Openings.inc

if errorlevel 1 (
    echo ERROR: Book generation failed
    exit /b 1
)

echo Cleaning up...
del /q book.exe

echo Done! Opening book saved to BookMoves.inc and Openings.inc
