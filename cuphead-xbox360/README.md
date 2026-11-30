# Cuphead Xbox 360 — prototipo de menús 0.1

Primera parte: frontend C++ para Xbox 360 con xsdk comunitario. **No es el port completo de Cuphead ni incluye combate o mapas jugables.** Las ilustraciones geométricas, la música sintetizada y el relato adaptado son provisionales; no se incluyen archivos del juego de PC.

## Implementado

- Título, menú principal, tres partidas independientes, elección de personaje, continuar y borrar con confirmación.
- Introducción de cinco páginas, progreso persistente, repetir y omitir con confirmación.
- Pantalla de preparación, equipamiento informativo, opciones de audio, guía de margen de TV, animaciones, controles, prueba de mando, pausa y créditos.
- Música continua sintetizada, mezcla separada de efectos, volumen persistente y carga opcional de WAV locales.
- Detección de desconexión; guardado con checksum en dos archivos alternos y recuperación del anterior si el último está dañado. No usa perfiles ni almacenamiento en la nube.

## Mando

| Entrada | Acción prevista para el juego | En esta fase |
|---|---|---|
| Stick izquierdo / cruceta | Mover, agacharse y apuntar | Navegar y probar entradas |
| A | Saltar; otro toque en el aire para parry | Aceptar / avanzar historia |
| B | Dash | Volver; en la prueba muestra dash |
| X o RT | Disparo sostenido | Indicador de disparo |
| Y | Cambiar arma | Indicador de cambio |
| RB | EX; súper con medidor completo | Indicador EX / súper |
| LT | Apuntar manteniendo la posición | Indicador de apuntado |
| Start | Pausa | Pausar prueba / confirmar omisión de historia |
| Back | Equipamiento | Volver de la prueba y de los menús |
| LB, stick derecho, L3/R3 | Sin asignación | Reservados |

El esquema alternativo deja X para disparar y RT/RB para EX. La prueba refleja la selección. Estas acciones de combate son el contrato de controles de la siguiente parte, no mecánicas ya implementadas.

## Compilación y prueba

GitHub Actions ejecuta primero las pruebas de lógica y produce vistas SVG. Después construye el compilador PowerPC y xsdk, genera el XEX y lo empaqueta como `Cuphead-Xbox360-Menus-Prototype`. Una compilación correcta no sustituye la prueba en consola.

Para probar en PC la lógica, con CMake 3.25+ y C++17:

```sh
cmake -S cuphead-xbox360 -B build-host
cmake --build build-host
ctest --test-dir build-host --output-on-failure
build-host/preview previews
```

Cuando el artefacto XEX esté disponible, extrae la carpeta completa en un directorio escribible del disco de la Xbox 360 y abre `default.xex` desde Aurora/FSD. Necesita una consola capaz de ejecutar homebrew. Los archivos `menu-state-0.sav` y `menu-state-1.sav` quedan junto al ejecutable. Conserva ambos al actualizar.

Para música propia local: `assets/menu.wav` y opcionalmente `assets/intro.wav`, PCM de 16 bits, 48 kHz, mono/estéreo y hasta 24 MB por archivo. Si faltan, suena la composición sintetizada. Convertir localmente con FFmpeg:

```sh
ffmpeg -i menu.ogg -ar 48000 -ac 2 -c:a pcm_s16le assets/menu.wav
```

No subas recursos originales a este repositorio público. El `.gitignore` excluye audio y binarios. Los dibujos del prototipo no reproducen las escenas originales. Falta integrar recursos autorizados de PC, implementar juego y validar vídeo/audio/guardado en Xbox real. No incluye cooperativo en esta fase.
