@echo off
rem Compile CODE.EXE (Turbo C 2.0, modele medium) : voir MAKEFILE.
rem Les OBJ sont gardes dans OBJ ; seuls les fichiers modifies sont recompiles.
rem Pour tout recompiler : del OBJ\*.OBJ puis MAKE.
if not exist OBJ\nul md OBJ
make.exe CODE.EXE
