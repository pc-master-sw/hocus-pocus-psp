# Hocus Pocus para PSP

Port nativo del juego de 1994. Usa Graphics Engine para presentar el cuadro y
SDL2_mixer para reproducir los efectos de sonido. La revisión **R2** prepara
los efectos antes de entrar en el nivel y fue probada en una PSP física en el
tramo de los enemigos verdes. La música MIDI queda pendiente.

## Instalación

1. Descargá el [paquete R2](https://github.com/pc-master-sw/hocus-pocus-psp/releases/tag/r2).
2. Extraé la carpeta `PSP/GAME/HOCUS` a tu Memory Stick.
3. Copiá `HOCUS.EXE` y `HOCUS.DAT` de la edición DOS **registrada 1.1** junto a `EBOOT.PBP`. El DAT debe pesar **6 101 525 bytes**. El EXE debe pesar **182 656 bytes** y tener SHA-256 `c02d422b7ada36b2948c084074a5b96b0c712a5e8202036ad5a53f9df6c1ed5d`.
4. Abrí **Hocus Pocus** desde el menú Juegos de una PSP con soporte para homebrew.

En caso de error de arranque, Cruz vuelve al menú y `HOCUS.LOG` conserva el motivo.

## Controles

| PSP | Acción |
| --- | --- |
| Cruceta o analógico | Moverse y navegar. Arriba activa elementos del nivel |
| Cruz | Saltar o aceptar |
| Cuadrado | Disparar |
| Círculo | Pausar o volver |
| Start | Aceptar |
| Triángulo | Abrir Guardar durante un nivel |
| L y R | Desplazar la vista o cambiar de página |
| Start + Select | Salir y escribir `HOC_PERF.TXT` si hubo juego |

La opción **Widescreen** alterna las dos vistas. Las partidas se guardan en
`HOCUS.SAV` junto al juego. La carga restaura el episodio, el nivel, la
dificultad y el puntaje desde la entrada del nivel.

## Compilar

Necesitás Bash, Make, patch y [PSPDEV](https://github.com/pspdev/pspdev) con SDL2
y SDL2_mixer. Si el SDK está fuera del PATH, indicá su ruta con `PSPDEV`.

```sh
bash native/scripts/build.sh
```

La salida `BUILD_OUTPUT` indica dónde quedaron el EBOOT y su SHA-256. La
receta compila la revisión fijada del motor MIT con las modificaciones de PSP.
[Hocus Native](https://github.com/kandowontu2/hocus-native) ·
[Adaptación SDL2 para Pyra](https://github.com/micha2358/HocusNative-Pyra/tree/c1793600c7b7cf7ab4021ee41ca4f2d0377f7e55)
