#include "render.h"
#include "consola.h"
#include <stdio.h>

#define NOMBRE_JUEGO "Laberinto del CUH"

/* ============================================================
 *  Funcion auxiliar interna
 * ============================================================ */
static int render_hay_enemigo_en(const Juego *j, int x, int y)
{
    for (int i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (j->enemigos_activos[i] &&
            j->enemigos_x[i] == x  &&
            j->enemigos_y[i] == y)
        {
            return 1;
        }
    }
    return 0;
}

/* ============================================================
 *  Menu principal
 * ============================================================ */
void render_menu(const Juego *j)
{
    consola_limpiar_simple();
    printf("=== %s ===\n", NOMBRE_JUEGO);
    printf("=== MENU PRINCIPAL ===\n");
    printf("1. Jugar\n");
    printf("2. Ver instrucciones\n");
    printf("3. Salir\n");
    printf("\nEstado: %s\n", j->mensaje);
    printf("Seleccione una opcion: ");
}

/* ============================================================
 *  Juego en curso  (dibuja el mapa completo)
 * ============================================================ */
void render_juego(const Juego *j)
{
    consola_limpiar_simple();

    /* HUD superior */
    printf("Pasos: %d | Pos: (%d,%d) | Tecla: %c | Choques: %d | Vidas: %d | Trofeos: %d/%d | Enemigos: %d/%d\n",
           j->pasos,
           j->jugador_x,
           j->jugador_y,
           j->ultima_tecla,
           j->choques,
           j->vidas,
           j->trofeos_capturados,
           TROFEOS_PARA_GANAR,
           j->total_enemigos,
           MAX_ENEMIGOS);
    printf("Estado: %s\n\n", j->mensaje);

    /* Dibujar mapa */
    for (int y = 0; y < ALTO; y++)
    {
        for (int x = 0; x < ANCHO; x++)
        {
            if (x == j->jugador_x && y == j->jugador_y)
            {
                putchar('@');
            }
            else if (render_hay_enemigo_en(j, x, y))
            {
                putchar('X');
            }
            else if (j->trofeo_activo && x == j->meta_x && y == j->meta_y)
            {
                putchar('$');
            }
            else
            {
                putchar(j->mapa[y][x]);
            }
        }
        putchar('\n');
    }

    puts("\nControles: W/A/S/D mover | P pausar | Q salir");
}

/* ============================================================
 *  Pausa
 *  - NO se limpia la pantalla: se imprime el mapa actual y
 *    el menu de pausa debajo en UNA SOLA LINEA.
 * ============================================================ */
void render_pausa(const Juego *j)
{
    /* Dibujar el estado actual del mapa SIN limpiar pantalla */
    consola_limpiar_simple();

    /* HUD */
    printf("Pasos: %d | Pos: (%d,%d) | Tecla: %c | Choques: %d | Vidas: %d | Trofeos: %d/%d | Enemigos: %d/%d\n",
           j->pasos,
           j->jugador_x,
           j->jugador_y,
           j->ultima_tecla,
           j->choques,
           j->vidas,
           j->trofeos_capturados,
           TROFEOS_PARA_GANAR,
           j->total_enemigos,
           MAX_ENEMIGOS);
    printf("Estado: %s\n\n", j->mensaje);

    /* Mapa */
    for (int y = 0; y < ALTO; y++)
    {
        for (int x = 0; x < ANCHO; x++)
        {
            if (x == j->jugador_x && y == j->jugador_y)
            {
                putchar('@');
            }
            else if (render_hay_enemigo_en(j, x, y))
            {
                putchar('X');
            }
            else if (j->trofeo_activo && x == j->meta_x && y == j->meta_y)
            {
                putchar('$');
            }
            else
            {
                putchar(j->mapa[y][x]);
            }
        }
        putchar('\n');
    }

    /* Menu de pausa en UNA SOLA LINEA debajo del mapa */
    printf("\n[PAUSA] P:Continuar | G:Guardar | C:Cargar | M:Menu principal\n");
    printf("Opcion: ");
}

/* ============================================================
 *  Confirmar volver al menu
 * ============================================================ */
void render_confirmar_menu(const Juego *j)
{
    consola_limpiar_simple();
    printf("=== CONFIRMAR SALIDA AL MENU ===\n");
    printf("Se perdera el avance actual de la partida.\n");
    printf("S. Confirmar y volver al menu\n");
    printf("N. Cancelar y seguir en pausa\n");
    printf("\nEstado: %s\n", j->mensaje);
    printf("Seleccione una opcion: ");
}

/* ============================================================
 *  Instrucciones
 * ============================================================ */
void render_instrucciones(const Juego *j)
{
    consola_limpiar_simple();
    printf("=== INSTRUCCIONES ===\n");
    printf("Objetivo: captura %d trofeos en el laberinto para ganar.\n", TROFEOS_PARA_GANAR);
    printf("Movimiento: W arriba, A izquierda, S abajo, D derecha.\n");
    printf("Hay varios enemigos que te persiguen y se mueven cada tick.\n");
    printf("Los enemigos tambien capturan trofeos. Si un enemigo captura %d,\n", TROFEOS_REPRODUCIR);
    printf("se reproduce y crea otro enemigo (maximo %d enemigos).\n", MAX_ENEMIGOS);
    printf("Todos los enemigos nuevos aparecen en la esquina inferior derecha.\n");
    printf("Colision con enemigo: -1 vida, -1 trofeo y vuelves al inicio.\n");
    printf("Cada 5 trofeos obtenidos ganas 1 vida extra.\n");
    printf("P: pausar partida. Q: salir del juego.\n");
    printf("G: guardar partida (desde pausa). C: cargar partida (desde pausa).\n");
    printf("Presiona B para volver al menu principal.\n");
    printf("\nEstado: %s\n", j->mensaje);
}

/* ============================================================
 *  Victoria
 * ============================================================ */
void render_victoria(const Juego *j)
{
    consola_limpiar_simple();
    printf("=== VICTORIA ===\n");
    printf("Capturaste %d trofeos en %d pasos y %d choques.\n",
           j->trofeos_capturados, j->pasos, j->choques);
    printf("Presiona M para volver al menu principal, R para reiniciar o Q para salir.\n");
    printf("\nEstado: %s\n", j->mensaje);
}

/* ============================================================
 *  Derrota
 * ============================================================ */
void render_derrota(const Juego *j)
{
    consola_limpiar_simple();
    printf("=== DERROTA ===\n");
    printf("Te quedaste sin vidas despues de %d pasos y %d choques.\n",
           j->pasos, j->choques);
    printf("Presiona M para volver al menu principal, R para reiniciar o Q para salir.\n");
    printf("\nEstado: %s\n", j->mensaje);
}
