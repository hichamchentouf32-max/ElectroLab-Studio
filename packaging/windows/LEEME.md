# ElectroLab-Studio V0.3.1 — prueba Windows x64

Esta compilación experimental no es un lanzamiento oficial ni un instalador autónomo. No contiene Qt, ngspice, Qucs-S, Python ni el runtime de Microsoft. Incluye los ejecutables originales, ejemplos, el conversor de resultados, el código fuente correspondiente y sus licencias. No requiere compilar ElectroLab en tu equipo.

1. Descomprime el artefacto completo en una carpeta.
2. Instala por separado Qt 6.8.3 MSVC 2022 x64 desde https://www.qt.io/download-open-source (selecciona la versión y arquitectura correctas), y el Microsoft Visual C++ Redistributable x64 si falta. Qt está disponible según sus términos de licencia; no es necesario instalar Visual Studio para ejecutar ElectroLab.
3. Para simulación, instala ngspice Windows desde https://ngspice.sourceforge.io/download.html y Python 3 desde https://www.python.org/downloads/windows/. Para importación de esquemas, instala Qucs-S desde https://github.com/ra3xdh/qucs_s/releases. No mezcles DLL de arquitecturas o compiladores diferentes.
4. Si los ejecutables no están en PATH, configura las variables ELECTROLAB_NGSPICE (ruta completa a ngspice_con.exe), ELECTROLAB_PYTHON (python.exe) y ELECTROLAB_QUCS (qucs-s.exe) en Windows. El lanzador pide la carpeta bin de Qt si no encuentra su ubicación habitual.
5. Ejecuta Start-ElectroLab.cmd. Para probar la interfaz sin motor, abre examples/results_v1.json o results_ac_v1.json. Para probar simulación, sigue V03-WINDOWS-MANUAL.md.

Los ejecutables de prueba no están firmados. Verifica su procedencia, el commit en BUILD.txt y las sumas SHA256; no desactives las protecciones de Windows. Solo circuitos de confianza; no hay sandbox. Las pruebas manuales de V0.3.1 siguen siendo requisitos de aceptación. Conserva la instalación V0.2 en otra carpeta. No reemplaces las dependencias externas que ya funcionan. No distribuir este paquete como versión final. La revisión de redistribución de dependencias empaquetadas permanece pendiente.
