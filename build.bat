@echo off
cl /nologo /LD /O2 /MT /EHa allscenes.cpp /Fe:allscenes.asi user32.lib
pause
