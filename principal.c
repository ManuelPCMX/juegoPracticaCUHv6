#include "juego.h"
#include "render.h"
#include "entrada.h"
#include "consola.h"
#include "persistencia.h"
#include <string.h>

#define ARCHIVO_PARTIDA "partida_guardada.txt"

/* ============================================================
 *  Utilitarios internos
 * ============================================================ */

/* Registra la ultima tecla visible en el HUD */
static void registrar_tecla(Juego *j, char tecla)
{
    if (tecla >= 32 && tecla <= 126)
    {
        j->ultima_tecla = tecla;
    }
    else
    {
        j->ultima_tecla = '?';
    }
}

/* Convierte una tecla WASD en vector de desplazamiento.
 * Retorna 1 si la tecla es de movimiento, 0 si no lo es. */
static int tecla_a_vector(char tecla, int *dx, int *dy)
{
    *dx = 0;
    *dy = 0;

    switch (tecla)
    {
    case 'w': case 'W': *dy = -1; return 1;
    case 's': case 'S': *dy =  1; return 1;
    case 'a': case 'A': *dx = -1; return 1;
    case 'd': case 'D': *dx =  1; return 1;
    default: return 0;
    }
}

/* ============================================================
 *  Manejadores de estado
 * ============================================================ */

/* --- Menu principal --- */
static void manejar_menu(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);

    if (tecla == '1')
    {
        juego_reiniciar_partida(j);
        j->estado = ESTADO_JUGANDO;
    }
    else if (tecla == '2')
    {
        j->estado = ESTADO_INSTRUCCIONES;
        strcpy(j->mensaje, "Consulta los controles antes de jugar.");
    }
    else if (tecla == '3')
    {
        strcpy(j->mensaje, "Saliendo del juego.");
        j->estado = ESTADO_SALIR;
    }
    else
    {
        strcpy(j->mensaje, "Comando no valido.");
    }
}

/* --- Juego en curso --- */
static void manejar_jugando(Juego *j, char tecla)
{
    if (tecla != '\0')
    {
        registrar_tecla(j, tecla);
    }

    if (tecla == 'p' || tecla == 'P')
    {
        strcpy(j->mensaje, "Partida pausada.");
        j->estado = ESTADO_PAUSA;
        return;
    }

    if (tecla == 'q' || tecla == 'Q')
    {
        strcpy(j->mensaje, "Saliendo del juego.");
        j->estado = ESTADO_SALIR;
        return;
    }

    int dx, dy;
    if (tecla_a_vector(tecla, &dx, &dy))
    {
        juego_intentar_mover(j, dx, dy);
    }
    else if (tecla != '\0')
    {
        strcpy(j->mensaje, "Comando no valido. Usa WASD para moverte, P para pausar o Q para salir.");
    }

    /* Los enemigos se mueven solo cuando el juego sigue activo */
    if (j->estado == ESTADO_JUGANDO)
    {
        juego_mover_enemigos(j);
    }
}

/* --- Pausa ---
 *
 *  Comportamiento esperado:
 *    - NO se limpia la pantalla al entrar en pausa.
 *    - El menu de pausa se muestra en 1 sola linea debajo del mapa.
 *    - Al CARGAR: la partida queda en ESTADO_PAUSA (lo hace
 *      juego_cargar_partida internamente), el mapa se dibuja
 *      y el jugador puede revisar su posicion antes de reanudar.
 */
static void manejar_pausa(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);

    if (tecla == 'p' || tecla == 'P')
    {
        strcpy(j->mensaje, "Partida reanudada.");
        j->estado = ESTADO_JUGANDO;
    }
    else if (tecla == 'g' || tecla == 'G')
    {
        if (juego_guardar_partida(j, ARCHIVO_PARTIDA))
        {
            strcpy(j->mensaje, "Partida guardada exitosamente.");
        }
        else
        {
            strcpy(j->mensaje, "Error al guardar la partida.");
        }
        /* Se permanece en pausa despues de guardar */
    }
    else if (tecla == 'c' || tecla == 'C')
    {
        /*
         * juego_cargar_partida coloca el estado en ESTADO_PAUSA
         * de forma interna, por lo que no es necesario forzarlo
         * aqui. El mapa se redibuja en el siguiente ciclo cuando
         * render_pausa es invocado desde el bucle principal.
         */
        if (juego_cargar_partida(j, ARCHIVO_PARTIDA))
        {
            strcpy(j->mensaje, "Partida cargada. Revisa tu posicion y presiona P para continuar.");
            /* El estado ya es ESTADO_PAUSA gracias a persistencia.c */
        }
        else
        {
            strcpy(j->mensaje, "Error al cargar la partida. Verifica que exista un guardado.");
        }
    }
    else if (tecla == 'm' || tecla == 'M')
    {
        strcpy(j->mensaje, "Confirma si deseas volver al menu principal.");
        j->estado = ESTADO_CONFIRMAR_MENU;
    }
    else
    {
        strcpy(j->mensaje, "Comando no valido. P:Continuar G:Guardar C:Cargar M:Menu");
    }
}

/* --- Confirmacion de salida al menu --- */
static void manejar_confirmar_menu(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);

    if (tecla == 's' || tecla == 'S')
    {
        j->partida_activa = 0;
        strcpy(j->mensaje, "Regresaste al menu principal.");
        j->estado = ESTADO_MENU;
    }
    else if (tecla == 'n' || tecla == 'N')
    {
        strcpy(j->mensaje, "Se conservo el avance actual.");
        j->estado = ESTADO_PAUSA;
    }
    else
    {
        strcpy(j->mensaje, "Comando no valido.");
    }
}

/* --- Instrucciones --- */
static void manejar_instrucciones(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);

    if (tecla == 'b' || tecla == 'B')
    {
        strcpy(j->mensaje, "Volviste al menu principal.");
        j->estado = ESTADO_MENU;
    }
    else
    {
        strcpy(j->mensaje, "Comando no valido. Presiona B para volver.");
    }
}

/* --- Victoria --- */
static void manejar_victoria(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);

    if (tecla == 'r' || tecla == 'R')
    {
        strcpy(j->mensaje, "Reiniciando partida.");
        juego_reiniciar_partida(j);
        j->estado = ESTADO_JUGANDO;
    }
    else if (tecla == 'm' || tecla == 'M')
    {
        j->partida_activa = 0;
        strcpy(j->mensaje, "Regresaste al menu principal.");
        j->estado = ESTADO_MENU;
    }
    else if (tecla == 'q' || tecla == 'Q')
    {
        strcpy(j->mensaje, "Saliendo del juego.");
        j->estado = ESTADO_SALIR;
    }
    else
    {
        strcpy(j->mensaje, "Comando no valido. Presiona R para reiniciar, M para menu o Q para salir.");
    }
}

/* --- Derrota --- */
static void manejar_derrota(Juego *j, char tecla)
{
    registrar_tecla(j, tecla);

    if (tecla == 'r' || tecla == 'R')
    {
        strcpy(j->mensaje, "Reiniciando partida.");
        juego_reiniciar_partida(j);
        j->estado = ESTADO_JUGANDO;
    }
    else if (tecla == 'm' || tecla == 'M')
    {
        j->partida_activa = 0;
        strcpy(j->mensaje, "Regresaste al menu principal.");
        j->estado = ESTADO_MENU;
    }
    else if (tecla == 'q' || tecla == 'Q')
    {
        strcpy(j->mensaje, "Saliendo del juego.");
        j->estado = ESTADO_SALIR;
    }
    else
    {
        strcpy(j->mensaje, "Comando no valido. Presiona R para reiniciar, M para menu o Q para salir.");
    }
}

/* ============================================================
 *  Punto de entrada principal
 * ============================================================ */
int main(void)
{
    Juego juego;

    juego_inicializar(&juego);

    /* Bucle principal de la maquina de estados */
    while (juego.estado != ESTADO_SALIR)
    {
        switch (juego.estado)
        {
        case ESTADO_MENU:
            render_menu(&juego);
            manejar_menu(&juego, entrada_leer_tecla());
            break;

        case ESTADO_JUGANDO:
            render_juego(&juego);
            /*
             * Timeout de 250 ms: si no hay tecla el juego igual
             * avanza (los enemigos se mueven en manejar_jugando).
             */
            manejar_jugando(&juego, entrada_leer_tecla_con_timeout(250));
            break;

        case ESTADO_PAUSA:
            /*
             * render_pausa dibuja el mapa actual + menu en 1 linea.
             * No invoca consola_limpiar_simple antes de dibujar el
             * mapa, respetando el requisito de no limpiar pantalla
             * al pausar ni al cargar.
             */
            render_pausa(&juego);
            manejar_pausa(&juego, entrada_leer_tecla());
            break;

        case ESTADO_CONFIRMAR_MENU:
            render_confirmar_menu(&juego);
            manejar_confirmar_menu(&juego, entrada_leer_tecla());
            break;

        case ESTADO_INSTRUCCIONES:
            render_instrucciones(&juego);
            manejar_instrucciones(&juego, entrada_leer_tecla());
            break;

        case ESTADO_VICTORIA:
            render_victoria(&juego);
            manejar_victoria(&juego, entrada_leer_tecla());
            break;

        case ESTADO_DERROTA:
            render_derrota(&juego);
            manejar_derrota(&juego, entrada_leer_tecla());
            break;

        default:
            break;
        }
    }

    return 0;
}
