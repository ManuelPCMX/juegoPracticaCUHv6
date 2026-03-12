#include "persistencia.h"
#include <stdio.h>
#include <string.h>

/* ============================================================
 *  Cabecera del archivo de guardado
 *  Cambiar version al modificar el formato para evitar cargas
 *  incompatibles con versiones anteriores.
 * ============================================================ */
#define CABECERA_GUARDADO "LABERINTO_CUH_V2"

/* Valida que la coordenada este dentro del mapa */
static int posicion_valida(int x, int y)
{
    return (x >= 0 && x < ANCHO && y >= 0 && y < ALTO);
}

/* ============================================================
 *  juego_guardar_partida
 *  ---------------------
 *  Guarda el estado completo de la partida en un archivo de
 *  texto plano con el formato definido por CABECERA_GUARDADO.
 *
 *  Formato:
 *    LABERINTO_CUH_V2
 *    jugador_x  jugador_y  inicio_x  inicio_y
 *    vidas  pasos  choques  partida_activa  ultima_tecla(int)
 *    meta_x  meta_y  trofeo_activo  trofeos_capturados
 *      proxima_meta_vida  estado(int)  total_enemigos
 *    [por cada enemigo i en 0..MAX_ENEMIGOS-1]
 *      enemigos_x[i]  enemigos_y[i]  enemigos_activos[i]
 *      enemigos_trofeos[i]
 *
 *  Retorna 1 si tuvo exito, 0 si no pudo abrir el archivo.
 * ============================================================ */
int juego_guardar_partida(const Juego *j, const char *ruta)
{
    FILE *archivo = fopen(ruta, "w");
    if (archivo == NULL)
    {
        return 0;
    }

    /* Cabecera de version */
    fprintf(archivo, "%s\n", CABECERA_GUARDADO);

    /* Posiciones del jugador e inicio */
    fprintf(archivo, "%d %d %d %d\n",
            j->jugador_x, j->jugador_y,
            j->inicio_x,  j->inicio_y);

    /* Estadisticas del jugador */
    fprintf(archivo, "%d %d %d %d %d\n",
            j->vidas,
            j->pasos,
            j->choques,
            j->partida_activa,
            (int)j->ultima_tecla);

    /* Estado del trofeo y del juego */
    fprintf(archivo, "%d %d %d %d %d %d %d\n",
            j->meta_x,
            j->meta_y,
            j->trofeo_activo,
            j->trofeos_capturados,
            j->proxima_meta_vida,
            (int)j->estado,
            j->total_enemigos);

    /* Datos de cada slot de enemigo */
    for (int i = 0; i < MAX_ENEMIGOS; i++)
    {
        fprintf(archivo, "%d %d %d %d\n",
                j->enemigos_x[i],
                j->enemigos_y[i],
                j->enemigos_activos[i],
                j->enemigos_trofeos[i]);
    }

    fclose(archivo);
    return 1;
}

/* ============================================================
 *  juego_cargar_partida
 *  ---------------------
 *  Carga el estado de la partida desde el archivo indicado.
 *
 *  Comportamiento especial al cargar:
 *    - El estado queda en ESTADO_PAUSA independientemente de
 *      como estuviera guardado, para que el jugador pueda ver
 *      el mapa cargado antes de reanudar.
 *    - NO se limpia la pantalla al cargar: render_pausa se
 *      encarga de dibujar el mapa sobre la pantalla actual.
 *
 *  Retorna 1 si la carga fue exitosa, 0 si hubo error de
 *  formato, archivo inexistente o datos fuera de rango.
 * ============================================================ */
int juego_cargar_partida(Juego *j, const char *ruta)
{
    FILE *archivo = fopen(ruta, "r");
    if (archivo == NULL)
    {
        return 0;
    }

    /* Verificar cabecera */
    char cabecera[32];
    if (fscanf(archivo, "%31s", cabecera) != 1 ||
        strcmp(cabecera, CABECERA_GUARDADO) != 0)
    {
        fclose(archivo);
        return 0;
    }

    /* Usar estructura temporal para no corromper el estado actual
     * si la carga falla en algun punto intermedio */
    Juego temp;
    juego_reiniciar_partida(&temp);

    int ultima_tecla_int = (int)'-';
    int estado_int       = (int)ESTADO_JUGANDO;

    /* Leer posiciones del jugador */
    if (fscanf(archivo, "%d %d %d %d",
               &temp.jugador_x, &temp.jugador_y,
               &temp.inicio_x,  &temp.inicio_y) != 4)
    {
        fclose(archivo);
        return 0;
    }

    /* Leer estadisticas del jugador */
    if (fscanf(archivo, "%d %d %d %d %d",
               &temp.vidas,
               &temp.pasos,
               &temp.choques,
               &temp.partida_activa,
               &ultima_tecla_int) != 5)
    {
        fclose(archivo);
        return 0;
    }

    /* Leer estado del trofeo y del juego */
    if (fscanf(archivo, "%d %d %d %d %d %d %d",
               &temp.meta_x,
               &temp.meta_y,
               &temp.trofeo_activo,
               &temp.trofeos_capturados,
               &temp.proxima_meta_vida,
               &estado_int,
               &temp.total_enemigos) != 7)
    {
        fclose(archivo);
        return 0;
    }

    /* Leer datos de cada slot de enemigo */
    for (int i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (fscanf(archivo, "%d %d %d %d",
                   &temp.enemigos_x[i],
                   &temp.enemigos_y[i],
                   &temp.enemigos_activos[i],
                   &temp.enemigos_trofeos[i]) != 4)
        {
            fclose(archivo);
            return 0;
        }
    }

    fclose(archivo);

    /* ---- Validaciones de integridad ---- */

    if (!posicion_valida(temp.jugador_x, temp.jugador_y) ||
        !posicion_valida(temp.inicio_x,  temp.inicio_y))
    {
        return 0;
    }

    if (temp.trofeo_activo && !posicion_valida(temp.meta_x, temp.meta_y))
    {
        return 0;
    }

    if (temp.vidas < 0 || temp.trofeos_capturados < 0 || temp.proxima_meta_vida < 5)
    {
        return 0;
    }

    if (estado_int < ESTADO_MENU || estado_int > ESTADO_DERROTA)
    {
        return 0;
    }

    for (int i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (temp.enemigos_activos[i] &&
            !posicion_valida(temp.enemigos_x[i], temp.enemigos_y[i]))
        {
            return 0;
        }

        if (temp.enemigos_trofeos[i] < 0)
        {
            return 0;
        }
    }

    /* ---- Todo correcto: copiar a la estructura real ---- */
    temp.ultima_tecla = (char)ultima_tecla_int;

    /*
     * Al cargar siempre se inicia en ESTADO_PAUSA:
     *   - El jugador ve el mapa tal como estaba guardado.
     *   - Puede revisar su posicion antes de reanudar.
     *   - La pantalla NO se limpia; render_pausa dibuja sobre ella.
     */
    temp.estado = ESTADO_PAUSA;

    *j = temp;
    return 1;
}
