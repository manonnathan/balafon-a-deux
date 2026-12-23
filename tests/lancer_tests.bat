@echo off
rem tests\lancer_tests.bat : construit puis lance les tests console de regles\.
rem Usage : tests\lancer_tests.bat [chemin\vers\jenga.cmd]
rem Par defaut, jenga.cmd est cherche dans le PATH.
rem AUTEUR : ASSAKO MANON KARIM NATHAN (A), avec l'aide de Claude (voir CREDITS.md)
setlocal
cd /d "%~dp0.."
set "JENGA=%~1"
if "%JENGA%"=="" set "JENGA=jenga.cmd"

call "%JENGA%" build --config Debug
if errorlevel 1 (
    echo [tests] La construction a echoue.
    exit /b 1
)

set ECHECS=0
for %%T in (test_etapes test_lecteur test_juge test_partie test_deux_copies test_son test_duel test_calibrage test_sauvegarde test_editeur test_fil) do (
    echo.
    echo [tests] %%T
    "Build\Bin\Debug-Windows\%%T\%%T.exe"
    if errorlevel 1 set /a ECHECS+=1
)

echo.
if %ECHECS%==0 (
    echo [tests] Tous les tests passent.
    exit /b 0
)
echo [tests] %ECHECS% test(s) en echec.
exit /b 1
