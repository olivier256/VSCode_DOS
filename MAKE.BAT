@echo off
rem Compile CODE.EXE (Microsoft C 6.0 et MASM 6.0) : voir MAKEFILE.
rem Les OBJ sont gardes dans OBJ ; seuls les fichiers modifies sont recompiles.
rem Pour tout recompiler : MAKE /a (Rebuild All dans CODE).
nmk %1 CODE.EXE
