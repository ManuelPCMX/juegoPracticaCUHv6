#ifndef JUEGO_H
#define JUEGO_H

/* ============================================================
 *  Constantes globales del juego
 * ============================================================ */
#define ALTO               10
#define ANCHO              20
#define TROFEOS_PARA_GANAR 20
#define MAX_ENEMIGOS        5   /* Hardcodeado: maximo de enemigos permitidos          */
#define ENEMIGOS_INICIALES  1   /* Solo un enemigo al inicio de la partida             */
#define TROFEOS_REPRODUCIR  2   /* Trofeos que necesita un enemigo para reproducirse   */

/* ============================================================
 *  Estado del programa  (maquina de estados principal)
 * ============================================================ */
typedef enum {
    ESTADO_MENU,
    ESTADO_JUGANDO,
    ESTADO_PAUSA,
    ESTADO_CONFIRMAR_MENU,
    ESTADO_INSTRUCCIONES,
    ESTADO_SALIR,
    ESTADO_VICTORIA,
    ESTADO_DERROTA
} EstadoJuego;

/* ============================================================
 *  Estructura principal del juego
 * ============================================================ */
typedef struct {
    /* --- Mapa --- */
    char mapa[ALTO][ANCHO + 1];   /* +1 para el '\0' de fin de linea */

    /* --- Jugador --- */
    int  jugador_x;
    int  jugador_y;
    int  inicio_x;
    int  inicio_y;
    int  vidas;
    int  pasos;
    int  choques;
    int  partida_activa;
    char ultima_tecla;
    char mensaje[128];

    /* --- Trofeo activo en el mapa --- */
    int meta_x;
    int meta_y;
    int trofeo_activo;
    int trofeos_capturados;
    int proxima_meta_vida;

    /* --- Enemigos --- */
    int enemigos_x[MAX_ENEMIGOS];
    int enemigos_y[MAX_ENEMIGOS];
    int enemigos_activos[MAX_ENEMIGOS];
    int enemigos_trofeos[MAX_ENEMIGOS];   /* Trofeos capturados por cada enemigo */
    int total_enemigos;

    /* --- Estado de la maquina --- */
    EstadoJuego estado;
} Juego;

/* ============================================================
 *  Prototipos de funciones
 * ============================================================ */

/* Inicializacion */
void juego_inicializar(Juego *j);
void juego_reiniciar_partida(Juego *j);

/* Movimiento del jugador */
void juego_intentar_mover(Juego *j, int dx, int dy);

/* Consultas de mapa */
int  juego_es_pared(const Juego *j, int x, int y);
int  juego_hay_enemigo_en(const Juego *j, int x, int y);
int  juego_posicion_ocupada(const Juego *j, int x, int y);

/* Trofeos */
void juego_agregar_trofeo(Juego *j, int x, int y);
void juego_agregar_trofeo_aleatorio(Juego *j);

/* Enemigos */
void juego_mover_enemigos(Juego *j);
int  juego_agregar_enemigo_en_esquina(Juego *j);

#endif /* JUEGO_H */
