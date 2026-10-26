@del frogger.o
@del frogger.nes
@del frogger.map.txt
@del frogger.labels.txt
@del frogger.nes.ram.nl
@del frogger.nes.0.nl
@del frogger.nes.1.nl
@del frogger.nes.dbg
@echo.
@echo Compiling...
\cc65\bin\ca65 frogger.s -g -o frogger.o
@IF ERRORLEVEL 1 GOTO failure
@echo.
@echo Linking...
\cc65\bin\ld65 -o frogger.nes -C frogger.cfg frogger.o -m frogger.map.txt -Ln frogger.labels.txt --dbgfile frogger.nes.dbg
@IF ERRORLEVEL 1 GOTO failure
@echo.
@echo Success!
@GOTO endbuild
:failure
@echo.
@echo Build error!
:endbuild