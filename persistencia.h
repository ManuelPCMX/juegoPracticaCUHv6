#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include "juego.h"

/* ============================================================
 *  Persistencia de partidas
 *
 *  juego_guardar_partida:
 *    Guarda el estado completo (jugador, enemigos con sus
 *    trofeos, trofeo activo, estadisticas) en un archivo de
 *    texto con cabecera de version LABERINTO_CUH_V2.
 *    Retorna 1 si tuvo exito, 0 si fallo.
 *
 *  juego_cargar_partida:
 *    Carga el estado desde el archivo indicado.
 *    Al cargar, el estado queda en ESTADO_PAUSA para que el
 *    jugador vea el mapa antes de reanudar.
 *    La pantalla NO se limpia al cargar.
 *    Retorna 1 si tuvo exito, 0 si fallo.
 * ============================================================ */
int juego_guardar_partida(const Juego *j, const char *ruta);
int juego_cargar_partida(Juego *j, const char *ruta);

#endif /* PERSISTENCIA_H */
