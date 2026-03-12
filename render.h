#ifndef RENDER_H
#define RENDER_H

#include "juego.h"

/* ============================================================
 *  Declaraciones de las funciones de renderizado
 *
 *  render_juego         : dibuja HUD + mapa durante la partida
 *  render_pausa         : dibuja mapa + menu de pausa en 1 linea
 *                         (NO limpia pantalla, solo refresca)
 *  render_menu          : menu principal
 *  render_confirmar_menu: confirmacion de salida al menu
 *  render_instrucciones : pantalla de instrucciones
 *  render_victoria      : pantalla de victoria
 *  render_derrota       : pantalla de derrota
 * ============================================================ */
void render_menu(const Juego *j);
void render_pausa(const Juego *j);
void render_confirmar_menu(const Juego *j);
void render_instrucciones(const Juego *j);
void render_juego(const Juego *j);
void render_victoria(const Juego *j);
void render_derrota(const Juego *j);

#endif /* RENDER_H */
