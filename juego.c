#include "juego.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* ============================================================
 *  Mapa fijo del laberinto
 *  Dimensiones: ALTO=10 filas, ANCHO=20 columnas (sin '\0')
 *
 *  Las filas 0 y ALTO-1 son paredes solidas.
 *  Las columnas 0 y ANCHO-1 son paredes solidas.
 *  Por tanto el area jugable es [1, ANCHO-2] x [1, ALTO-2].
 * ============================================================ */
static const char *MAPA_FIJO[ALTO] = {
    "###################",
    "# ### #  ### ## ###",
    "#                 #",
    "#     #   # # # # #",
    "#   # ##### #   # #",
    "#       #     ### #",
    "#   ### # ###   # #",
    "#                 #",
    "#   ##### #####   #",
    "###################"
};

/* ============================================================
 *  Limites del area interior jugable (excluye bordes de paredes)
 *
 *  Todo trofeo y todo enemigo debe quedar dentro de este rango.
 *  Las macros se usan en generacion aleatoria y en las guardas
 *  de movimiento para que ningun elemento salga del mapa.
 * ============================================================ */
#define INTERIOR_X_MIN  1
#define INTERIOR_X_MAX  (ANCHO - 2)
#define INTERIOR_Y_MIN  1
#define INTERIOR_Y_MAX  (ALTO  - 2)
#define INTERIOR_ANCHO  (ANCHO - 2)   /* ancho del area interior */
#define INTERIOR_ALTO   (ALTO  - 2)   /* alto  del area interior */

/* ============================================================
 *  Funciones internas (privadas al modulo)
 * ============================================================ */

static void juego_reubicar_jugador_inicio(Juego *j)
{
    j->jugador_x = j->inicio_x;
    j->jugador_y = j->inicio_y;
}

static void juego_aplicar_colision_enemigo(Juego *j)
{
    if (j->vidas > 0)
    {
        j->vidas--;
    }

    if (j->trofeos_capturados > 0)
    {
        j->trofeos_capturados--;
    }

    if (j->vidas <= 0)
    {
        j->estado         = ESTADO_DERROTA;
        j->partida_activa = 0;
        strcpy(j->mensaje, "Sin vidas. Derrota.");
        return;
    }

    juego_reubicar_jugador_inicio(j);
    snprintf(j->mensaje,
             sizeof(j->mensaje),
             "Colision con enemigo: -1 vida, -1 trofeo. Vidas: %d | Trofeos: %d/%d.",
             j->vidas,
             j->trofeos_capturados,
             TROFEOS_PARA_GANAR);
}

/* ============================================================
 *  Consultas de mapa
 * ============================================================ */

int juego_es_pared(const Juego *j, int x, int y)
{
    /* Fuera del array de mapa -> pared logica */
    if (x < 0 || x >= ANCHO || y < 0 || y >= ALTO)
    {
        return 1;
    }
    return (j->mapa[y][x] == '#');
}

int juego_hay_enemigo_en(const Juego *j, int x, int y)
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

int juego_posicion_ocupada(const Juego *j, int x, int y)
{
    if (x == j->jugador_x && y == j->jugador_y)
    {
        return 1;
    }
    if (j->trofeo_activo && x == j->meta_x && y == j->meta_y)
    {
        return 1;
    }
    if (juego_hay_enemigo_en(j, x, y))
    {
        return 1;
    }
    return 0;
}

/* ============================================================
 *  Trofeos
 *
 *  CORRECCION: toda generacion aleatoria usa el rango
 *  [INTERIOR_X_MIN, INTERIOR_X_MAX] x [INTERIOR_Y_MIN,
 *  INTERIOR_Y_MAX], garantizando que el trofeo nunca aparece
 *  en un borde de pared ni fuera del mapa visible.
 * ============================================================ */

void juego_agregar_trofeo(Juego *j, int x, int y)
{
    if (x < INTERIOR_X_MIN || x > INTERIOR_X_MAX ||
        y < INTERIOR_Y_MIN || y > INTERIOR_Y_MAX  ||
        juego_es_pared(j, x, y)                   ||
        (x == j->jugador_x && y == j->jugador_y)  ||
        juego_hay_enemigo_en(j, x, y))
    {
        j->trofeo_activo = 0;
        strcpy(j->mensaje, "No se pudo colocar el trofeo, posicion invalida.");
        return;
    }

    j->meta_x        = x;
    j->meta_y        = y;
    j->trofeo_activo = 1;
    strcpy(j->mensaje, "Trofeo colocado en el mapa.");
}

void juego_agregar_trofeo_aleatorio(Juego *j)
{
    int x, y;
    int intentos     = 0;
    int max_intentos = 500;

    do
    {
        /*
         * rand() % INTERIOR_ANCHO  -> [0, ANCHO-3]
         * + INTERIOR_X_MIN         -> [1, ANCHO-2]
         *
         * Nunca genera coordenada 0 ni ANCHO-1 (filas/columnas
         * de paredes del borde), eliminando el bug de trofeo
         * invisible fuera del area jugable.
         */
        x = (rand() % INTERIOR_ANCHO) + INTERIOR_X_MIN;
        y = (rand() % INTERIOR_ALTO)  + INTERIOR_Y_MIN;
        intentos++;
    }
    while (intentos < max_intentos &&
           (juego_es_pared(j, x, y)                     ||
            (x == j->jugador_x && y == j->jugador_y)    ||
            juego_hay_enemigo_en(j, x, y)));

    if (intentos >= max_intentos)
    {
        j->trofeo_activo = 0;
        strcpy(j->mensaje, "No se pudo colocar el trofeo aleatorio.");
        return;
    }

    j->meta_x        = x;
    j->meta_y        = y;
    j->trofeo_activo = 1;
}

/* ============================================================
 *  Enemigos
 * ============================================================ */

/*
 * juego_agregar_enemigo_en_esquina
 * ---------------------------------
 * Coloca un nuevo enemigo en (INTERIOR_X_MAX, INTERIOR_Y_MAX),
 * es decir la celda interior mas cercana a la esquina inferior
 * derecha del mapa. Si esta ocupada, expande en espiral hacia
 * el interior siempre dentro del area jugable.
 *
 * Nunca coloca al enemigo en una pared ni fuera del mapa.
 * Retorna 1 si tuvo exito, 0 si ya hay MAX o no hay espacio.
 */
int juego_agregar_enemigo_en_esquina(Juego *j)
{
    int indice = -1;
    for (int i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (!j->enemigos_activos[i])
        {
            indice = i;
            break;
        }
    }
    if (indice < 0)
    {
        return 0;
    }

    int base_x  = INTERIOR_X_MAX;
    int base_y  = INTERIOR_Y_MAX;
    int max_r   = (INTERIOR_ANCHO > INTERIOR_ALTO) ? INTERIOR_ANCHO : INTERIOR_ALTO;
    int colocado = 0;

    for (int radio = 0; radio <= max_r && !colocado; radio++)
    {
        for (int dy = -radio; dy <= radio && !colocado; dy++)
        {
            for (int dx = -radio; dx <= radio && !colocado; dx++)
            {
                /* Solo el borde del cuadrado de radio actual */
                if (abs(dx) != radio && abs(dy) != radio)
                {
                    continue;
                }

                int cx = base_x + dx;
                int cy = base_y + dy;

                /* Obligatorio: dentro del area interior */
                if (cx < INTERIOR_X_MIN || cx > INTERIOR_X_MAX ||
                    cy < INTERIOR_Y_MIN || cy > INTERIOR_Y_MAX)
                {
                    continue;
                }

                if (juego_es_pared(j, cx, cy))
                {
                    continue;
                }

                if (juego_posicion_ocupada(j, cx, cy))
                {
                    continue;
                }

                j->enemigos_x[indice]       = cx;
                j->enemigos_y[indice]       = cy;
                j->enemigos_activos[indice]  = 1;
                j->enemigos_trofeos[indice]  = 0;
                j->total_enemigos++;
                colocado = 1;
            }
        }
    }

    return colocado;
}

/* ============================================================
 *  juego_mover_enemigos
 *  ---------------------
 *  Para cada enemigo activo, en orden:
 *
 *  PASO 1 — Elegir objetivo dinamicamente
 *    Si hay trofeo activo Y la distancia Manhattan al trofeo
 *    es menor O IGUAL que al jugador  ->  objetivo = trofeo.
 *    En cualquier otro caso            ->  objetivo = jugador.
 *
 *    El uso de '<=' (y no solo '<') es deliberado: cuando el
 *    enemigo esta a la misma distancia del trofeo y del jugador
 *    prioriza el trofeo. Esto corrige el bug original donde el
 *    enemigo ignoraba el trofeo aunque estuviera al lado.
 *
 *  PASO 2 — Ordenar las 4 direcciones por ganancia de distancia
 *    Manhattan al objetivo elegido. Las direcciones que acercan
 *    mas al objetivo van primero.
 *
 *  PASO 3 — Intentar moverse
 *    Iteramos en el orden calculado. Una direccion es valida si:
 *      a) La celda destino esta dentro del area interior.
 *      b) No es pared (juego_es_pared lo verifica).
 *      c) No esta ocupada por otro enemigo.
 *    El enemigo toma el primer movimiento valido (un paso/tick).
 *    Si ninguna direccion es valida, no se mueve — nunca saldra
 *    del mapa porque la guarda de interior_X/Y lo impide.
 *
 *  PASO 4 — Captura de trofeo
 *    Si tras moverse el enemigo pisa la celda del trofeo:
 *      - Incrementa su contador de trofeos.
 *      - Resta 1 trofeo al jugador (si tiene alguno).
 *      - Genera un nuevo trofeo aleatorio (siempre en interior).
 *      - Si llego a TROFEOS_REPRODUCIR: reinicia su contador y
 *        crea un nuevo enemigo en la esquina inferior derecha
 *        (solo si activos < MAX_ENEMIGOS).
 *
 *  PASO 5 — Colision con el jugador
 *    Si la celda del enemigo coincide con la del jugador,
 *    aplica penalizacion y detiene la iteracion del tick.
 * ============================================================ */
void juego_mover_enemigos(Juego *j)
{
    if (j->estado != ESTADO_JUGANDO)
    {
        return;
    }

    static const int DIR_X[4] = { 0,  0, -1,  1};
    static const int DIR_Y[4] = {-1,  1,  0,  0};

    for (int e = 0; e < MAX_ENEMIGOS; e++)
    {
        if (!j->enemigos_activos[e])
        {
            continue;
        }

        int ex = j->enemigos_x[e];
        int ey = j->enemigos_y[e];

        /* ---- PASO 1: elegir objetivo ---- */
        int obj_x, obj_y;

        if (j->trofeo_activo)
        {
            int dist_trofeo  = abs(ex - j->meta_x)   + abs(ey - j->meta_y);
            int dist_jugador = abs(ex - j->jugador_x) + abs(ey - j->jugador_y);

            if (dist_trofeo <= dist_jugador)
            {
                obj_x = j->meta_x;
                obj_y = j->meta_y;
            }
            else
            {
                obj_x = j->jugador_x;
                obj_y = j->jugador_y;
            }
        }
        else
        {
            obj_x = j->jugador_x;
            obj_y = j->jugador_y;
        }

        /* ---- PASO 2: calcular ganancia por direccion ---- */
        int dist_actual = abs(ex - obj_x) + abs(ey - obj_y);
        int orden[4]    = {0, 1, 2, 3};
        int ganancia[4];

        for (int d = 0; d < 4; d++)
        {
            int nx      = ex + DIR_X[d];
            int ny      = ey + DIR_Y[d];
            int dist    = abs(nx - obj_x) + abs(ny - obj_y);
            ganancia[d] = dist_actual - dist;
        }

        /* Ordenamiento burbuja descendente sobre 4 elementos */
        for (int i = 0; i < 3; i++)
        {
            for (int k = i + 1; k < 4; k++)
            {
                if (ganancia[orden[i]] < ganancia[orden[k]])
                {
                    int tmp  = orden[i];
                    orden[i] = orden[k];
                    orden[k] = tmp;
                }
            }
        }

        /* ---- PASO 3: intentar moverse ---- */
        for (int d = 0; d < 4; d++)
        {
            int dir = orden[d];
            int nx  = ex + DIR_X[dir];
            int ny  = ey + DIR_Y[dir];

            /* Guarda de area interior: nunca pisa bordes ni sale del mapa */
            if (nx < INTERIOR_X_MIN || nx > INTERIOR_X_MAX ||
                ny < INTERIOR_Y_MIN || ny > INTERIOR_Y_MAX)
            {
                continue;
            }

            /* No atravesar paredes internas */
            if (juego_es_pared(j, nx, ny))
            {
                continue;
            }

            /* No solaparse con otro enemigo */
            int bloqueado = 0;
            for (int o = 0; o < MAX_ENEMIGOS; o++)
            {
                if (o != e && j->enemigos_activos[o] &&
                    j->enemigos_x[o] == nx && j->enemigos_y[o] == ny)
                {
                    bloqueado = 1;
                    break;
                }
            }
            if (bloqueado)
            {
                continue;
            }

            j->enemigos_x[e] = nx;
            j->enemigos_y[e] = ny;
            break;
        }

        /* ---- PASO 4: verificar captura de trofeo ---- */
        if (j->trofeo_activo           &&
            j->enemigos_x[e] == j->meta_x &&
            j->enemigos_y[e] == j->meta_y)
        {
            j->enemigos_trofeos[e]++;

            if (j->trofeos_capturados > 0)
            {
                j->trofeos_capturados--;
            }

            juego_agregar_trofeo_aleatorio(j);

            snprintf(j->mensaje,
                     sizeof(j->mensaje),
                     "Enemigo %d capturo trofeo #%d! Tus trofeos: %d/%d.",
                     e + 1,
                     j->enemigos_trofeos[e],
                     j->trofeos_capturados,
                     TROFEOS_PARA_GANAR);

            if (j->enemigos_trofeos[e] >= TROFEOS_REPRODUCIR)
            {
                j->enemigos_trofeos[e] = 0;

                int activos = 0;
                for (int i = 0; i < MAX_ENEMIGOS; i++)
                {
                    if (j->enemigos_activos[i])
                    {
                        activos++;
                    }
                }

                if (activos < MAX_ENEMIGOS)
                {
                    if (juego_agregar_enemigo_en_esquina(j))
                    {
                        snprintf(j->mensaje,
                                 sizeof(j->mensaje),
                                 "Enemigo %d se reprodujo! Total enemigos: %d/%d.",
                                 e + 1,
                                 j->total_enemigos,
                                 MAX_ENEMIGOS);
                    }
                }
            }
        }

        /* ---- PASO 5: colision con el jugador ---- */
        if (j->enemigos_x[e] == j->jugador_x &&
            j->enemigos_y[e] == j->jugador_y)
        {
            juego_aplicar_colision_enemigo(j);
            return;
        }
    }
}

/* ============================================================
 *  Inicializacion y reinicio
 * ============================================================ */

void juego_reiniciar_partida(Juego *j)
{
    for (int y = 0; y < ALTO; y++)
    {
        strncpy(j->mapa[y], MAPA_FIJO[y], ANCHO);
        j->mapa[y][ANCHO] = '\0';
    }

    /* Posicion de inicio: (1,1) o la primera celda interior libre */
    j->inicio_x = 1;
    j->inicio_y = 1;

    if (juego_es_pared(j, j->inicio_x, j->inicio_y))
    {
        for (int y = INTERIOR_Y_MIN; y <= INTERIOR_Y_MAX; y++)
        {
            for (int x = INTERIOR_X_MIN; x <= INTERIOR_X_MAX; x++)
            {
                if (!juego_es_pared(j, x, y))
                {
                    j->inicio_x = x;
                    j->inicio_y = y;
                    goto inicio_encontrado;
                }
            }
        }
    }
    inicio_encontrado:

    juego_reubicar_jugador_inicio(j);

    for (int i = 0; i < MAX_ENEMIGOS; i++)
    {
        j->enemigos_x[i]       = 0;
        j->enemigos_y[i]       = 0;
        j->enemigos_activos[i]  = 0;
        j->enemigos_trofeos[i]  = 0;
    }
    j->total_enemigos = 0;

    j->vidas              = 3;
    j->proxima_meta_vida  = 5;
    j->pasos              = 0;
    j->choques            = 0;
    j->partida_activa     = 1;
    j->ultima_tecla       = '-';
    j->trofeos_capturados = 0;
    j->trofeo_activo      = 0;

    juego_agregar_trofeo_aleatorio(j);

    for (int i = 0; i < ENEMIGOS_INICIALES; i++)
    {
        juego_agregar_enemigo_en_esquina(j);
    }

    strcpy(j->mensaje, "Partida iniciada. Captura 20 trofeos para ganar.");
}

void juego_inicializar(Juego *j)
{
    srand((unsigned int)time(NULL));
    juego_reiniciar_partida(j);
    j->estado         = ESTADO_MENU;
    j->partida_activa = 0;
    strcpy(j->mensaje, "Bienvenido al laberinto.");
}

/* ============================================================
 *  Movimiento del jugador
 * ============================================================ */

void juego_intentar_mover(Juego *j, int dx, int dy)
{
    int nx = j->jugador_x + dx;
    int ny = j->jugador_y + dy;

    if (juego_es_pared(j, nx, ny))
    {
        j->choques++;
        strcpy(j->mensaje, "Has chocado contra una pared.");
        return;
    }

    j->jugador_x = nx;
    j->jugador_y = ny;
    j->pasos++;
    strcpy(j->mensaje, "Movimiento realizado.");

    if (juego_hay_enemigo_en(j, j->jugador_x, j->jugador_y))
    {
        juego_aplicar_colision_enemigo(j);
        return;
    }

    if (j->trofeo_activo          &&
        j->jugador_x == j->meta_x &&
        j->jugador_y == j->meta_y)
    {
        int gano_vida = 0;
        j->trofeos_capturados++;

        if (j->trofeos_capturados >= j->proxima_meta_vida)
        {
            j->vidas++;
            j->proxima_meta_vida += 5;
            gano_vida = 1;
        }

        if (j->trofeos_capturados >= TROFEOS_PARA_GANAR)
        {
            j->trofeo_activo  = 0;
            j->estado         = ESTADO_VICTORIA;
            j->partida_activa = 0;
            strcpy(j->mensaje, "Ganaste. Capturaste los 20 trofeos.");
        }
        else
        {
            juego_agregar_trofeo_aleatorio(j);

            if (gano_vida)
            {
                snprintf(j->mensaje,
                         sizeof(j->mensaje),
                         "Trofeo capturado. +1 vida por 5 trofeos. Vidas: %d | Trofeos: %d/%d.",
                         j->vidas,
                         j->trofeos_capturados,
                         TROFEOS_PARA_GANAR);
            }
            else
            {
                snprintf(j->mensaje,
                         sizeof(j->mensaje),
                         "Trofeo capturado. Llevas %d de %d.",
                         j->trofeos_capturados,
                         TROFEOS_PARA_GANAR);
            }
        }
    }
}
