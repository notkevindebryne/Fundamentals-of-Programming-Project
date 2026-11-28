@echo off
rem -lwinmm: them thu vien am thanh cua Windows (PlaySound, mciSendString)
g++ *.cpp -o "Caro game.exe" -lwinmm
