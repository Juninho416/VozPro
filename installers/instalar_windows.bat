@echo off
net session >nul 2>&1
if %errorlevel% neq 0 (
  echo Clique com o botao direito neste arquivo e escolha "Executar como administrador".
  pause
  exit /b
)
xcopy /E /I /Y "%~dp0VozPro.vst3" "%CommonProgramFiles%\VST3\VozPro.vst3"
echo.
echo VozPro instalado. Abra sua DAW e faca um novo escaneamento de plugins.
pause
