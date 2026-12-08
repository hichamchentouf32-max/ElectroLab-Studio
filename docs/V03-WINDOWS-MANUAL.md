# V0.3 — aceptación manual Windows 11

Paquete experimental, no lanzamiento final. Extraer en carpeta independiente de V0.2. Reutilizar Qt 6.8.3 MSVC x64, ngspice, Python y Qucs-S instalados. Verificar BUILD.txt, SHA256SUMS.txt y procedencia GitHub; no desactivar protecciones. Solo netlists de confianza; no sandbox.

Registrar fecha, commit, entorno y evidencia por caso; una prueba omitida no cuenta como superada.

| ID | Procedimiento | Resultado esperado |
|---|---|---|
| M01 | Abrir Start-ElectroLab.cmd; maximizar | Interfaz V0.3, sin fallo |
| M02 | Ejecutar examples/v02_dc.cir, AC y transitorio | Regresión DC 8 V, AC 61 puntos, transitorio 527 puntos |
| M03 | Crear esquema V=12, R1=1k, R2=2k; conectar en serie y tierra | Exportar DC, salida 8 V |
| M04 | Guardar .elsch, mover, rotar, deshacer/rehacer, reabrir | Conectividad y valor conservados; aviso de cambios no guardados |
| M05 | Conectar diodo, LED y Zener en circuitos con resistencia; comprobar polaridad | Modelos genéricos y resultado finito; no comparar con un dispositivo real |
| M06 | Colocar NPN/PNP/NMOS/PMOS; rotar y guardar | Tres terminales identificables, conexiones conservadas |
| M07 | Generador 1 kHz, 2 V pico, offset 0, 5 ciclos; probar tres formas | Señal de 4 Vpp, duración 5 ms; cuadrada con flancos finitos |
| M08 | Generador cuadrado 250 Hz, 1.5 V pico, offset 2 V, duty 30%, 3 ciclos | 0.5–3.5 V; duración 12 ms |
| M09 | Divisor de M03, Transient / generator, sine 1 kHz, 2 V pico, offset 1 V | Vout=2/3 Vin; esquema DC original sin cambios |
| M10 | Abrir results_dual_v1.json; elegir segundo voltaje, mover cursor | Dos trazas, CH1/CH2 y valores originales |
| M11 | Activar ejes independientes y seleccionar corriente/voltaje | Unidades distintas en ejes separados; al volver a común se elimina canal incompatible |
| M12 | Ejecutar seno de 2 V pico sin offset, 5 ciclos | AC RMS y total RMS aprox. 1.414 V; DC medio aprox. 0 |
| M13 | Repetir con offset 5 V | DC aprox. 5 V, AC RMS aprox. 1.414 V, RMS total aprox. 5.196 V |
| M14 | Rechazar archivo JSON inválido, cancelar simulación propia y ejecutar otra | Sin pérdida del resultado previo al rechazar; cancelación no es éxito; recuperación |
| M15 | Importar divisor Qucs-S de referencia propio | Resultado 8 V |
| M16 | Cerrar y reabrir; comprobar V0.2 por separado | Ambas versiones ejecutables, sin sobrescribir archivos |

No se considera aceptación comercial. La fase manual comprueba comportamiento visible; no sustituye CI ni caracteriza dispositivos físicos. Ejes verticales automáticos, sin V/div manual; generador en esquema de una sola fuente por ejecución; no resistencia/continuidad ni modelos específicos de fabricantes.
