/*
   Proyecto Final - Graficacion por Computadora
   Titulo: Supervivencia Planetaria
   Alumno: Luis Gerardo Ambrocio Montan
 
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <GL/glut.h>

#define PI 3.14159265358979323846f
#define TOTAL_PLANETAS 8
#define TOTAL_ESTRELLAS 250
#define TOTAL_PUNTOS 80

//Dimensiones para texturas procedurales (Villano y Xancho)
#define TEX_WIDTH 64
#define TEX_HEIGHT 64

//Struct para los planetas
typedef struct
{
    char nombre[20];
    float radio;
    float distancia;
    float velocidad;
    float angulo;
    float colorR, colorG, colorB;
    GLuint textura_id;
}Planeta;

//Indice de los planetas 
enum IndicePlaneta
{
    MERCURIO = 0,
    VENUS,
    TIERRA,
    MARTE,
    JUPITER,
    SATURNO,
    URANO,
    NEPTUNO
};

//Grafo del villano
typedef struct Vecino
{
    int destino;
    struct Vecino *sig;
}Vecino;

typedef struct
{
    int id;
    char nombre[20];
    float x, y, z;
    float h, v;
    Vecino *adyacente;
}Punto;

//Estados del juego
typedef enum
{
    ESTADO_MENU = 0,
    ESTADO_CINEMATICA,
    ESTADO_OPCION,
    ESTADO_JUEGO,
    ESTADO_PAUSA,
    ESTADO_VICTORIA,
    ESTADO_DERROTA
}EstadoJuego;

typedef struct NodoEstado
{
    EstadoJuego estado;
    struct NodoEstado *sig;
}NodoEstado;

//Cola de los 3 niveles con diferente dificultad
typedef struct NodoNivel
{
    int numero;
    char dificultad[15];
    int vida_jefe;
    float vel_jefe;
    int cadencia_jefe;
    struct NodoNivel *sig;
}NodoNivel;

typedef struct
{
    NodoNivel *frente;
    NodoNivel *final;
}ColaNiveles;

//Arbol de 3 nodos para elegir mejora
typedef struct NodoOpcion
{
    char pregunta[80];
    int bono_vida;
    int bono_ataque;
    struct NodoOpcion *izq;
    struct NodoOpcion *der;
}NodoOpcion;

//Lista enlazada de proyectiles
typedef struct Proyectil
{
    float x, y, z;
    float vx;
    int es_enemigo;
    struct Proyectil *sig;
}Proyectil;

//Objetos del sistema solar
Planeta sol;
Planeta planetas[TOTAL_PLANETAS];
//Variable textura para las esferas
static GLUquadric* quad = NULL;

//Posicion fija de las estrellas
static float estrellas[TOTAL_ESTRELLAS][3];

//Texturas de personajes 
static GLuint tex_villano = 0;
static GLuint tex_xancho = 0;

//Grafo del Villano
Punto grafo[TOTAL_PUNTOS];
static float pose_origen[TOTAL_PUNTOS][3];
static float pose_destino[TOTAL_PUNTOS][3];
static int estado_villano = 1;//1=Serio, 2=Feliz, 3=Enojado, 4=Triste
static float morph_t = 1.0f;//0.0 -> 1.0 para interpolacion suave

//Variables de control
static int pausado = 0;          //Tecla P: 0 = corriendo, 1 = pausado
static int vista_superficie = 1; //1 = Superficie del planeta, 0 = Sistema Solar
static int planeta_actual = MARTE;
static float rot_cam_x = 0.0f;
static float rot_cam_y = 0.0f;
static float escala_escena = 1.0f;
static float rot_planeta_surf = 0.0f;
static float anim_tiempo = 0.0f;

//Variables de estados, niveles y mejora
static NodoEstado *pila_estados = NULL;
static ColaNiveles cola_niveles = {NULL, NULL};
static NodoOpcion *raiz_opcion = NULL;

static int nivel_actual = 1;
static char dif_actual[15] = "Facil";
static int vida_jefe_max = 100;
static float vel_jefe = 1.5f;
static int cadencia_jefe = 110;
static int extra_vida = 0;
static int extra_ataque = 0;

//Variables de proyectiles y movimiento de Xancho
static Proyectil *lista_proyectiles = NULL;
static float xancho_x = -1.35f;
static float xancho_y = -0.05f;
static float vel_salto = 0.0f;
static int en_suelo = 1;
static float villano_x = 1.35f;
static float villano_y = 0.90f;

//Variables de combate
static int vida_jefe = 100;
static int vida_xancho = 100;
static int vida_xancho_max = 100;
static int contador_ataque = 0;

//Variables de cinematica (92 seg)
static float tiempo_cine = 0.0f;
static int escena_cine_ant = -1;
static float espera_fin = 0.0f;

//Luz Global/Direccional
const GLfloat light0_ambient[]  ={0.25f, 0.25f, 0.28f, 1.0f};
const GLfloat light0_diffuse[]  ={0.95f, 0.95f, 0.92f, 1.0f};
const GLfloat light0_specular[] ={0.70f, 0.70f, 0.70f, 1.0f};
const GLfloat light0_position[] ={2.0f, 4.0f, 3.0f, 0.0f};

//Luz Puntual/Spotlight
const GLfloat light1_ambient[]  ={0.08f, 0.10f, 0.14f, 1.0f};
const GLfloat light1_diffuse[]  ={0.45f, 0.65f, 0.95f, 1.0f};
const GLfloat light1_specular[] ={0.60f, 0.70f, 1.00f, 1.0f};
const GLfloat light1_position[] ={-3.0f, 3.5f, 4.0f, 1.0f};
const GLfloat light1_spot_dir[] ={0.5f, -0.6f, -0.8f};

//Materiales para planetas texturizados
const GLfloat mat_planeta_amb[]  ={0.50f, 0.50f, 0.50f, 1.0f};
const GLfloat mat_planeta_diff[] ={1.00f, 1.00f, 1.00f, 1.0f};
const GLfloat mat_planeta_spec[] ={0.20f, 0.20f, 0.20f, 1.0f};
const GLfloat mat_planeta_shin   =18.0f;

//Material para el anillo de Saturno
const GLfloat mat_anillo_amb[]   ={0.35f, 0.30f, 0.20f, 1.0f};
const GLfloat mat_anillo_diff[]  ={0.85f, 0.75f, 0.55f, 1.0f};
const GLfloat mat_anillo_spec[]  ={0.15f, 0.15f, 0.10f, 1.0f};

//Materiales del Villano
const GLfloat mat_villano_amb[]   = {0.15f, 0.40f, 0.15f, 1.0f};
const GLfloat mat_villano_diff[]  = {0.25f, 0.80f, 0.25f, 1.0f};
const GLfloat mat_villano_spec[]  = {0.10f, 0.20f, 0.10f, 1.0f};
const GLfloat mat_villano_shin[]  = {30.0f};
const GLfloat mat_lineas[]        = {0.0f, 0.0f, 0.0f, 1.0f};
const GLfloat mat_labios[]        = {0.20f, 0.30f, 0.20f, 1.0f};
const GLfloat mat_ojos_villano[]  = {1.0f, 1.0f, 0.0f, 1.0f};

//Coordenadas de los 80 puntos
const struct {
    char nom[20];
    float x, y, z;
} carita[TOTAL_PUNTOS] = {
    //27 Puntos principales (Rojos)
    {"MandibulaIzq",  -0.20f, -0.75f, -0.08f},//0
    {"MentonCentro",   0.00f, -0.80f,  0.06f},//1
    {"MandibulaDer",   0.20f, -0.75f, -0.08f},//2
    {"ComisuraIzq",   -0.22f, -0.40f,  0.02f},//3
    {"LabioInf",       0.00f, -0.45f,  0.08f},//4
    {"LabioSup",       0.00f, -0.37f,  0.08f},//5
    {"ComisuraDer",    0.22f, -0.40f,  0.02f},//6
    {"AletaNasalIzq", -0.14f, -0.20f,  0.07f},//7
    {"AletaNasalDer",  0.15f, -0.20f,  0.07f},//8
    {"PuntaNariz",     0.00f,  0.05f,  0.18f},//9
    {"OjoIzqInt",     -0.15f,  0.10f,  0.04f},//10
    {"OjoIzqSup",     -0.25f,  0.07f,  0.03f},//11
    {"OjoIzqExt",     -0.25f,  0.15f,  0.00f},//12
    {"OjoIzqInf",     -0.40f,  0.10f, -0.02f},//13
    {"CejaIzqExt",    -0.50f,  0.20f, -0.06f},//14
    {"CejaIzqArco",   -0.40f,  0.30f, -0.02f},//15
    {"CejaIzqInt",    -0.20f,  0.27f,  0.05f},//16
    {"OjoDerInt",      0.14f,  0.10f,  0.04f},//17
    {"OjoDerInf",      0.24f,  0.07f,  0.03f},//18
    {"CejaDerInt",     0.16f,  0.26f,  0.05f},//19
    {"OjoDerSup",      0.25f,  0.15f,  0.00f},//20
    {"OjoDerExt",      0.39f,  0.10f, -0.02f},//21
    {"CejaDerArco",    0.35f,  0.32f, -0.02f},//22
    {"CejaDerExt",     0.45f,  0.24f, -0.06f},//23
    {"FrenteDer",      0.20f,  0.70f, -0.02f},//24
    {"FrenteCentro",   0.00f,  0.70f,  0.06f},//25
    {"FrenteIzq",     -0.20f,  0.70f, -0.02f},//26

    //53 Puntos extras (Negros)
    {"27",  0.00f,  0.50f,  0.08f},
    {"28",  0.00f,  1.00f,  0.00f},
    {"29",  0.30f,  0.90f, -0.04f},
    {"30", -0.30f,  0.90f, -0.04f},
    {"31", -0.55f,  0.40f, -0.08f},
    {"32",  0.55f,  0.40f, -0.08f},
    {"33", -0.50f,  0.70f, -0.06f},
    {"34",  0.50f,  0.70f, -0.06f},
    {"35", -0.40f,  0.60f, -0.04f},
    {"36",  0.40f,  0.60f, -0.04f},
    {"37",  0.00f,  0.20f,  0.12f},
    {"38", -0.05f,  0.10f,  0.10f},
    {"39",  0.05f,  0.10f,  0.10f},
    {"40",  0.00f, -0.20f,  0.09f},
    {"41",  0.00f, -0.30f,  0.08f},
    {"42", -0.10f, -0.35f,  0.05f},
    {"43",  0.10f, -0.35f,  0.05f},
    {"44", -0.20f, -0.45f, -0.02f},
    {"45",  0.20f, -0.45f, -0.02f},
    {"46",  0.00f, -0.60f,  0.05f},
    {"47",  0.40f, -0.60f, -0.06f},
    {"48", -0.40f, -0.60f, -0.06f},
    {"49", -0.55f,  0.10f, -0.10f},
    {"50",  0.55f,  0.15f, -0.10f},
    {"51", -0.50f, -0.30f, -0.08f},
    {"52",  0.50f, -0.30f, -0.08f},
    {"53", -0.45f, -0.12f, -0.06f},
    {"54",  0.45f, -0.12f, -0.06f},
    {"55", -0.40f, -0.35f, -0.07f},
    {"56",  0.40f, -0.35f, -0.07f},
    {"57", -0.57f, -0.22f, -0.10f},
    {"58",  0.56f, -0.23f, -0.10f},
    {"59",  0.65f,  0.15f, -0.12f},
    {"60",  0.65f,  0.00f, -0.12f},
    {"61", -0.65f,  0.05f, -0.12f},
    {"62",  0.65f,  0.20f, -0.12f},
    {"63", -0.20f, -0.30f, -0.02f},
    {"64",  0.20f, -0.30f, -0.02f},
    {"65", -0.55f,  0.00f, -0.10f},
    {"66",  0.19f,  0.14f,  0.02f},
    {"67",  0.33f,  0.14f, -0.01f},
    {"68",  0.33f,  0.08f, -0.01f},
    {"69",  0.35f,  0.27f,  0.00f},
    {"70", -0.40f,  0.25f,  0.00f},
    {"71", -0.20f,  0.14f,  0.02f},
    {"72", -0.35f,  0.14f, -0.01f},
    {"73", -0.35f,  0.08f, -0.01f},
    {"74", -0.65f,  0.15f, -0.12f},
    {"75",  0.00f, -0.50f,  0.06f},
    {"76", -0.65f,  0.10f, -0.12f},
    {"77", -0.65f, -0.15f, -0.12f},
    {"78",  0.65f, -0.10f, -0.12f},
    {"79",  0.55f,  0.05f, -0.10f}
};

const int conexiones[][2] =
{
    //Contorno
    {70, 14}, {70, 16}, {73, 11}, {73, 13}, {3, 0}, {0, 1}, {1, 2},
    {2, 6}, {22, 23}, {69, 19}, {69, 23}, {70, 12}, {24, 25}, {69, 20},
    {67, 23}, {72, 14}, {25, 26}, {26, 15}, {24, 22}, {0, 3}, {2, 6},
    {33, 30}, {30, 28}, {28, 29}, {29, 34}, {34, 32}, {32, 50}, {50, 58},
    {58, 47}, {47, 2}, {0, 48}, {48, 57}, {57, 49}, {49, 31}, {31, 33}, {26, 27},

    //Ojos
    {10, 11}, {12, 71}, {71, 10}, {12, 72}, {72, 13}, {13, 14}, {14, 15},
    {15, 16}, {16, 10}, {17, 18}, {68, 21}, {68, 18}, {17, 19}, {19, 22},
    {17, 66}, {66, 20}, {20, 67}, {67, 21}, {21, 23}, {14, 12}, {12, 16},
    {19, 20}, {20, 23},

    //Nariz y boca
    {7, 9}, {9, 8}, {3, 4}, {3, 6}, {4, 6},

    //Relleno de la malla
    {31, 35}, {35, 33}, {35, 26}, {35, 30}, {26, 30}, {26, 28}, {28, 25},
    {28, 24}, {24, 29}, {29, 36}, {36, 34}, {36, 22}, {23, 36}, {32, 36},
    {27, 25}, {27, 24}, {24, 36}, {27, 36}, {27, 19}, {27, 16}, {16, 37},
    {37, 19}, {35, 27}, {27, 22}, {27, 15}, {14, 35}, {15, 35}, {31, 14},
    {14, 49}, {49, 13}, {13, 53}, {53, 57}, {53, 49}, {53, 51}, {57, 51},
    {51, 48}, {48, 55}, {55, 51}, {55, 0}, {55, 3}, {73, 53}, {55, 63},
    {63, 3}, {3, 44}, {44, 46}, {46, 45}, {45, 2}, {46, 1}, {46, 0},
    {0, 44}, {44, 75}, {4, 46}, {46, 45}, {45, 75}, {45, 6}, {46, 2},
    {3, 42}, {42, 5}, {5, 43}, {43, 6}, {5, 41}, {41, 40}, {40, 9},
    {9, 37}, {37, 27}, {42, 63}, {63, 41}, {41, 7}, {7, 63}, {7, 10},
    {7, 11}, {63, 11}, {42, 41}, {7, 38}, {38, 37}, {38, 16}, {10, 38},
    {10, 9}, {38, 9}, {7, 40}, {40, 8}, {41, 64}, {41, 43}, {9, 39},
    {39, 37}, {41, 8}, {8, 64}, {39, 17}, {39, 19}, {23, 32}, {9, 17},
    {39, 8}, {8, 17}, {17, 8}, {8, 18}, {43, 64}, {64, 6}, {6, 56},
    {56, 47}, {56, 2}, {56, 54}, {54, 21}, {21, 50}, {50, 23}, {68, 54},
    {54, 58}, {58, 52}, {52, 54}, {52, 47}, {52, 56}, {53, 65}, {54, 50},
    {64, 54}, {63, 53}, {18, 64}, {64, 68}, {73, 63}, {71, 16}, {66, 19},
    {53, 55}, {64, 56}, {79, 54}
};

const int triangulos_piel[][3] =
{
    //Frente y craneo superior
    {33, 30, 35}, {31, 33, 35}, {35, 30, 26}, {26, 30, 28},
    {26, 28, 25}, {25, 28, 24}, {24, 28, 29}, {24, 29, 36},
    {29, 34, 36}, {36, 34, 32}, {27, 26, 25}, {27, 25, 24},
    {35, 26, 15}, {26, 27, 15}, {27, 24, 22}, {24, 36, 22},
    {31, 35, 14}, {14, 35, 15}, {27, 15, 16}, {27, 16, 37},
    {27, 37, 19}, {27, 19, 22}, {36, 22, 23}, {36, 23, 32},

    //Contorno ocular y sienes
    {70, 14, 12}, {70, 12, 16}, {12, 14, 72}, {72, 14, 13},
    {16, 12, 71}, {16, 71, 10}, {31, 14, 49}, {14, 13, 49},
    {49, 13, 53}, {49, 53, 57}, {13, 73, 53}, {73, 11, 63},
    {73, 63, 53}, {11, 10, 7},  {11, 7, 63},
    {69, 19, 20}, {69, 20, 23}, {19, 66, 20}, {19, 17, 66},
    {20, 67, 23}, {67, 21, 23}, {23, 50, 32}, {23, 21, 50},
    {21, 54, 50}, {50, 54, 58}, {21, 68, 54}, {68, 18, 64},
    {68, 64, 54}, {17, 8, 18},  {18, 8, 64},

    //Tabique y piramide nasal
    {16, 38, 37}, {16, 10, 38}, {10, 7, 38},  {38, 7, 9},
    {37, 38, 9},  {37, 9, 39},  {37, 39, 19}, {39, 17, 19},
    {39, 8, 17},  {9, 8, 39},   {7, 9, 8},    {7, 40, 9},
    {9, 40, 8},

    //Mejillas y mandibula
    {7, 41, 40},  {40, 41, 8},  {7, 63, 41},  {8, 41, 64},
    {63, 42, 41}, {41, 43, 64}, {42, 5, 41},  {41, 5, 43},
    {63, 3, 42},  {43, 6, 64},  {53, 51, 57}, {53, 55, 51},
    {51, 55, 48}, {57, 51, 48}, {55, 0, 48},  {53, 63, 55},
    {55, 63, 3},  {55, 3, 0},   {54, 58, 52}, {54, 52, 56},
    {52, 47, 56}, {58, 47, 52}, {56, 2, 47},  {64, 56, 54},
    {64, 6, 56},  {6, 2, 56},

    //Menton y zona inferior de la boca
    {3, 44, 0},   {0, 44, 46},  {0, 46, 1},   {1, 46, 2},
    {2, 46, 45},  {2, 45, 6},   {3, 4, 44},   {4, 75, 44},
    {75, 46, 44}, {4, 45, 75},  {75, 45, 46}, {4, 6, 45}
};

const int triangulos_labios[][3] =
{
    {3, 42, 5}, {3, 5, 6}, {6, 5, 43}, {3, 4, 6}
};

const int triangulos_cejas[][3] =
{
    {14, 15, 70}, {15, 16, 70}, {19, 22, 69}, {22, 23, 69}
};

const int triangulos_ojos[][3] =
{
    {10, 11, 71}, {11, 73, 71}, {73, 12, 71}, {73, 13, 12}, {13, 72, 12},
    {17, 66, 18}, {66, 20, 18}, {20, 67, 18}, {67, 21, 18}, {21, 68, 18}
};

//Aplica color de material
void aplicar_material(float r, float g, float b, float shininess)
{
    GLfloat amb[]  ={r * 0.35f, g * 0.35f, b * 0.35f, 1.0f};
    GLfloat diff[] ={r, g, b, 1.0f};
    GLfloat spec[] ={0.30f, 0.30f, 0.30f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diff);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
}

//Cargar textura BMP
GLuint cargarTexturaBMP(const char* ruta)
{
    FILE* f = fopen(ruta, "rb");
    if(!f)
    { 
        printf("No se abrio: %s\n", ruta);
        return 0;
    }

    unsigned char h[54];
    fread(h, 1, 54, f);

    int offset =*(int*)&h[10];
    int w      =*(int*)&h[18];
    int alto   =abs(*(int*)&h[22]);
    int bpp    =*(short*)&h[28];//Detecta si es de 24 o 32 bits

    //Saca exacto los pixeles hasta el final del archivo
    fseek(f, 0, SEEK_END);
    long size = ftell(f) - offset;

    unsigned char* data = (unsigned char*)malloc(size);
    if(!data)
    { 
        fclose(f);
        return 0;
    }
    fseek(f, offset, SEEK_SET);
    fread(data, 1, size, f);
    fclose(f);

    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    //OpenGL lee BGR o BGRA directo
    GLenum formato = (bpp == 32) ? GL_BGRA_EXT : GL_BGR_EXT;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, alto, 0, formato, GL_UNSIGNED_BYTE, data);

    free(data);
    return id;
}

//Textura de escamas para el Villano
void cargar_textura_villano(void)
{
    GLubyte imagen[TEX_HEIGHT][TEX_WIDTH][3];

    for(int i = 0; i < TEX_HEIGHT; i++)
    {
        for(int j = 0; j < TEX_WIDTH; j++)
        {
            int res = (((i & 0x4) == 0) ^ ((j & 0x4) == 0));
            imagen[i][j][0] = res ? 155 : 130;
            imagen[i][j][1] = res ? 190 : 175;
            imagen[i][j][2] = res ? 160 : 100;
        }
    }

    glGenTextures(1, &tex_villano);
    glBindTexture(GL_TEXTURE_2D, tex_villano);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_WIDTH, TEX_HEIGHT, 0, GL_RGB, GL_UNSIGNED_BYTE, imagen);
}

//Textura para el traje de Xancho
void cargar_textura_xancho(void)
{
    GLubyte imagen[TEX_HEIGHT][TEX_WIDTH][3];

    for(int i = 0; i < TEX_HEIGHT; i++)
    {
        for(int j = 0; j < TEX_WIDTH; j++)
        {
            int res = (((i & 0x8) == 0) ^ ((j & 0x8) == 0));
            imagen[i][j][0] = res ? 255 : 205;
            imagen[i][j][1] = res ? 255 : 205;
            imagen[i][j][2] = res ? 255 : 205;
        }
    }

    glGenTextures(1, &tex_xancho);
    glBindTexture(GL_TEXTURE_2D, tex_xancho);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_WIDTH, TEX_HEIGHT, 0, GL_RGB, GL_UNSIGNED_BYTE, imagen);
}

void crear_punto(int idx, const char* nom, float x, float y, float z)
{
    grafo[idx].id = idx;
    strcpy(grafo[idx].nombre, nom);
    grafo[idx].x = x;
    grafo[idx].y = y;
    grafo[idx].z = z;
    grafo[idx].h = (x + 1.0f) * 0.5f;
    grafo[idx].v = (y + 1.0f) * 0.5f;
    grafo[idx].adyacente = NULL;
}

void conexion(int origen, int destino)
{
    Vecino *nuevo = (Vecino*)malloc(sizeof(Vecino));
    nuevo->destino = destino;
    nuevo->sig = grafo[origen].adyacente;
    grafo[origen].adyacente = nuevo;
}

void liberar_grafo(void)
{
    for(int i = 0; i < TOTAL_PUNTOS; i++)
    {
        Vecino *actual = grafo[i].adyacente;
        while(actual != NULL)
        {
            Vecino *temp = actual;
            actual = actual->sig;
            free(temp);
        }
        grafo[i].adyacente = NULL;
    }
}

//Coordenadas de las 4 expresiones
void calcular_pose_expresion(int estado, float destino[TOTAL_PUNTOS][3])
{
    for(int i = 0; i < TOTAL_PUNTOS; i++)
    {
        destino[i][0] = carita[i].x;
        destino[i][1] = carita[i].y;
        destino[i][2] = carita[i].z;
    }

    if(estado == 2)//Feliz
    {
        destino[3][1]  += 0.04f; destino[3][0]  -= 0.05f;
        destino[6][1]  += 0.04f; destino[6][0]  += 0.05f;
        destino[42][1] += 0.01f; destino[43][1] += 0.01f;
        destino[44][1] += 0.01f; destino[44][0] -= 0.01f;
        destino[45][1] += 0.01f; destino[45][0] += 0.01f;
        destino[5][1]  += 0.01f;
        destino[55][1] += 0.04f; destino[56][1] += 0.04f;
        destino[63][1] += 0.01f; destino[64][1] += 0.01f;
        destino[20][1] -= 0.01f; destino[12][1] -= 0.01f;
        destino[18][1] += 0.01f; destino[11][1] += 0.01f;
    }
    else if(estado == 3)//Enojado
    {
        destino[16][1] -= 0.06f; destino[16][0] += 0.02f;
        destino[19][1] -= 0.06f; destino[19][0] -= 0.02f;
        destino[15][1] -= 0.03f; destino[22][1] -= 0.03f;
        destino[37][1] -= 0.02f;
        destino[3][1]  -= 0.02f; destino[3][0]  += 0.01f;
        destino[6][1]  -= 0.02f; destino[6][0]  -= 0.01f;
        destino[5][1]  -= 0.01f; destino[4][1]  += 0.01f;
        destino[42][1] -= 0.02f; destino[43][1] -= 0.02f;
        destino[44][1] -= 0.01f; destino[45][1] -= 0.01f;
    }
    else if(estado == 4)//Triste
    {
        destino[16][1] += 0.04f; destino[16][0] += 0.01f;
        destino[19][1] += 0.04f; destino[19][0] -= 0.01f;
        destino[14][1] -= 0.02f; destino[23][1] -= 0.02f;
        destino[3][1]  -= 0.05f; destino[3][0]  -= 0.01f;
        destino[6][1]  -= 0.05f; destino[6][0]  += 0.01f;
        destino[4][1]  += 0.02f; destino[5][1]  -= 0.02f;
        destino[42][1] -= 0.03f; destino[43][1] -= 0.03f;
        destino[44][1] -= 0.03f; destino[45][1] -= 0.03f;
    }
}

//Transicion hacia una nueva expresion facial
void cambiar_expresion_villano(int nuevo_estado)
{
    if(nuevo_estado < 1 || nuevo_estado > 4) return;

    for(int i = 0; i < TOTAL_PUNTOS; i++)
    {
        pose_origen[i][0] = grafo[i].x;
        pose_origen[i][1] = grafo[i].y;
        pose_origen[i][2] = grafo[i].z;
    }

    estado_villano = nuevo_estado;
    calcular_pose_expresion(nuevo_estado, pose_destino);
    morph_t = 0.0f;
}

//Interpola los 80 nodos entre pose_origen y pose_destino
void interpolar_rostro(void)
{
    for(int i = 0; i < TOTAL_PUNTOS; i++)
    {
        grafo[i].x = pose_origen[i][0] + (pose_destino[i][0] - pose_origen[i][0]) * morph_t;
        grafo[i].y = pose_origen[i][1] + (pose_destino[i][1] - pose_origen[i][1]) * morph_t;
        grafo[i].z = pose_origen[i][2] + (pose_destino[i][2] - pose_origen[i][2]) * morph_t;
        grafo[i].h = (grafo[i].x + 1.0f) * 0.5f;
        grafo[i].v = (grafo[i].y + 1.0f) * 0.5f;
    }
}

void dib_grafo(void)
{
    for(int i = 0; i < TOTAL_PUNTOS; i++)
    {
        crear_punto(i, carita[i].nom, carita[i].x, carita[i].y, carita[i].z);
        pose_origen[i][0]  = carita[i].x;
        pose_origen[i][1]  = carita[i].y;
        pose_origen[i][2]  = carita[i].z;
        pose_destino[i][0] = carita[i].x;
        pose_destino[i][1] = carita[i].y;
        pose_destino[i][2] = carita[i].z;
    }

    int lineas_tot = sizeof(conexiones)/sizeof(conexiones[0]);
    for(int i = 0; i < lineas_tot; i++)
    {
        conexion(conexiones[i][0], conexiones[i][1]);
    }
}

//Normal unitaria por producto cruz para el rostro
void calcular_normal_triangulo(Punto p1, Punto p2, Punto p3, float *normal)
{
    float v1x = p2.x - p1.x;
    float v1y = p2.y - p1.y;
    float v1z = p2.z - p1.z;

    float v2x = p3.x - p1.x;
    float v2y = p3.y - p1.y;
    float v2z = p3.z - p1.z;

    normal[0] = v1y * v2z - v1z * v2y;
    normal[1] = v1z * v2x - v1x * v2z;
    normal[2] = v1x * v2y - v1y * v2x;

    float len = sqrtf(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2]);
    if(len > 1e-5f)
    {
        normal[0] /= len;
        normal[1] /= len;
        normal[2] /= len;
    }
}

void renderizar_triangulos(const int tris[][3], int total)
{
    glBegin(GL_TRIANGLES);
    for(int i = 0; i < total; i++)
    {
        int v0 = tris[i][0];
        int v1 = tris[i][1];
        int v2 = tris[i][2];

        float n[3];
        calcular_normal_triangulo(grafo[v0], grafo[v1], grafo[v2], n);
        glNormal3f(n[0], n[1], n[2]);

        glTexCoord2f(grafo[v0].h, grafo[v0].v);
        glVertex3f(grafo[v0].x, grafo[v0].y, grafo[v0].z);

        glTexCoord2f(grafo[v1].h, grafo[v1].v);
        glVertex3f(grafo[v1].x, grafo[v1].y, grafo[v1].z);

        glTexCoord2f(grafo[v2].h, grafo[v2].v);
        glVertex3f(grafo[v2].x, grafo[v2].y, grafo[v2].z);
    }
    glEnd();
}

//Dibuja el Villano
void dibujar_villano(void)
{
    glPushMatrix();

        //Piel con textura de escamas
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, mat_villano_amb);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mat_villano_diff);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_villano_spec);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mat_villano_shin);

        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex_villano);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

        int total_piel = sizeof(triangulos_piel)/sizeof(triangulos_piel[0]);
        renderizar_triangulos(triangulos_piel, total_piel);

        glDisable(GL_TEXTURE_2D);

        //Rasgos faciales
        glPushMatrix();
            glTranslatef(0.0f, 0.0f, 0.004f);

            //Labios
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, mat_labios);
            glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mat_labios);
            renderizar_triangulos(triangulos_labios, sizeof(triangulos_labios)/sizeof(triangulos_labios[0]));

            //Cejas
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, mat_lineas);
            glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mat_lineas);
            renderizar_triangulos(triangulos_cejas, sizeof(triangulos_cejas)/sizeof(triangulos_cejas[0]));

            //Ojos amarillos
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, mat_ojos_villano);
            glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mat_ojos_villano);
            renderizar_triangulos(triangulos_ojos, sizeof(triangulos_ojos)/sizeof(triangulos_ojos[0]));

            //Pupilas reptilianas rojas
            glDisable(GL_LIGHTING);
            glLineWidth(3.5f);
            glColor3f(0.85f, 0.0f, 0.0f);
            glBegin(GL_LINES);
                float cx_izq = (grafo[10].x + grafo[13].x) / 2.0f;
                glVertex3f(cx_izq, grafo[12].y - 0.002f, grafo[10].z + 0.003f);
                glVertex3f(cx_izq, grafo[11].y + 0.002f, grafo[10].z + 0.003f);

                float cx_der = (grafo[17].x + grafo[21].x) / 2.0f;
                glVertex3f(cx_der, grafo[20].y - 0.002f, grafo[17].z + 0.003f);
                glVertex3f(cx_der, grafo[18].y + 0.002f, grafo[17].z + 0.003f);
            glEnd();
            glEnable(GL_LIGHTING);
        glPopMatrix();
    glPopMatrix();
}

//Personajes
void dibujar_brazo(float largo, float grosor)
{
    glPushMatrix();
        glScalef(grosor, largo, grosor);
        glutSolidCube(1.0f);
    glPopMatrix();
}

//Xancho
void dibujar_xancho(void)
{
    float balanceo = sinf(anim_tiempo * 5.0f) * 12.0f;

    glPushMatrix();
        glScalef(0.65f, 0.65f, 0.65f);

        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex_xancho);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

        //Parte inferior(roja)
        aplicar_material(0.95f, 0.18f, 0.18f, 35.0f);
        glPushMatrix();
            glTranslatef(0.0f, -0.20f, 0.0f);
            glScalef(1.0f, 1.2f, 1.0f);
            gluSphere(quad, 0.30f, 20, 20);
        glPopMatrix();

        //Parte superior(amarilla)
        aplicar_material(1.00f, 0.88f, 0.12f, 35.0f);
        glPushMatrix();
            glTranslatef(0.0f, 0.20f, 0.0f);
            glScalef(1.0f, 1.2f, 1.0f);
            gluSphere(quad, 0.30f, 20, 20);
        glPopMatrix();

        glDisable(GL_TEXTURE_2D);

        //Ojo izquierdo
        glPushMatrix();
            glTranslatef(-0.12f, 0.08f, 0.27f);
            aplicar_material(0.98f, 0.98f, 0.98f, 40.0f);
            glutSolidSphere(0.08f, 12, 12);
            glTranslatef(0.0f, 0.0f, 0.055f);
            aplicar_material(0.05f, 0.05f, 0.05f, 20.0f);
            glutSolidSphere(0.04f, 10, 10);
        glPopMatrix();

        //Ojo derecho
        glPushMatrix();
            glTranslatef(0.12f, 0.08f, 0.27f);
            aplicar_material(0.98f, 0.98f, 0.98f, 40.0f);
            glutSolidSphere(0.08f, 12, 12);
            glTranslatef(0.0f, 0.0f, 0.055f);
            aplicar_material(0.05f, 0.05f, 0.05f, 20.0f);
            glutSolidSphere(0.04f, 10, 10);
        glPopMatrix();

        //Boca
        glPushMatrix();
            aplicar_material(0.08f, 0.08f, 0.08f, 10.0f);
            glTranslatef(0.0f, -0.09f, 0.28f);
            glScalef(0.35f, 0.18f, 0.10f);
            glutSolidSphere(0.25f, 14, 14);
        glPopMatrix();

        //Brazo izquierdo
        aplicar_material(0.95f, 0.18f, 0.18f, 25.0f);
        glPushMatrix();
            glTranslatef(-0.34f, 0.02f, 0.0f);
            glRotatef(40.0f + balanceo, 0.0f, 0.0f, 1.0f);
            dibujar_brazo(0.38f, 0.06f);
        glPopMatrix();

        //Brazo derecho
        glPushMatrix();
            glTranslatef(0.34f, 0.02f, 0.0f);
            glRotatef(-40.0f - balanceo, 0.0f, 0.0f, 1.0f);
            dibujar_brazo(0.38f, 0.06f);
        glPopMatrix();

        //Pierna y pie izquierdo
        glPushMatrix();
            glTranslatef(-0.12f, -0.55f, 0.0f);
            glPushMatrix();
                glScalef(0.07f, 0.30f, 0.07f);
                glutSolidCube(1.0f);
            glPopMatrix();
            glPushMatrix();
                glTranslatef(0.0f, -0.17f, 0.03f);
                glScalef(0.14f, 0.05f, 0.14f);
                glutSolidCube(1.0f);
            glPopMatrix();
        glPopMatrix();

        //Pierna y pie derecho
        glPushMatrix();
            glTranslatef(0.12f, -0.55f, 0.0f);
            glPushMatrix();
                glScalef(0.07f, 0.30f, 0.07f);
                glutSolidCube(1.0f);
            glPopMatrix();
            glPushMatrix();
                glTranslatef(0.0f, -0.17f, 0.03f);
                glScalef(0.14f, 0.05f, 0.14f);
                glutSolidCube(1.0f);
            glPopMatrix();
        glPopMatrix();
    glPopMatrix();
}

//Inicializar planetas y cargar sus 8 texturas
void inicializar_planetas(void) 
{
    strcpy(sol.nombre,"Sol");
    sol.radio = 1.1f;
    sol.distancia = 0.0f;
    sol.velocidad = 0.0f;
    sol.angulo = 0.0f;
    sol.colorR = 1.0f; sol.colorG = 0.8f; sol.colorB = 0.1f;
    sol.textura_id = 0;

    const char* nombres[TOTAL_PLANETAS] =
    {
        "Mercurio", 
        "Venus", 
        "Tierra", 
        "Marte",
        "Jupiter", 
        "Saturno", 
        "Urano", 
        "Neptuno"
    };
    const char* archivos[TOTAL_PLANETAS] =
    {
        "assets/Mercurio.bmp", 
        "assets/Venus.bmp", 
        "assets/Tierra.bmp", 
        "assets/Marte.bmp",
        "assets/Jupiter.bmp", 
        "assets/Saturno.bmp", 
        "assets/Urano.bmp", 
        "assets/Neptuno.bmp"
    };
    const float radios[TOTAL_PLANETAS] =
    {
        0.20f, 
        0.30f, 
        0.35f, 
        0.28f, 
        0.75f, 
        0.65f, 
        0.45f, 
        0.45f
    };
    const float distancias[TOTAL_PLANETAS] =
    {
        2.5f, 
        3.8f, 
        5.2f, 
        6.8f, 
        9.5f, 
        12.5f, 
        15.5f, 
        18.5f
    };
    const float velocidades[TOTAL_PLANETAS] =
    {
        0.80f, 
        0.60f, 
        0.45f, 
        0.35f, 
        0.20f, 
        0.15f, 
        0.10f, 
        0.08f
    };
    const float angulos[TOTAL_PLANETAS] =
    {
        0.0f, 
        45.0f, 
        110.0f, 
        175.0f, 
        220.0f, 
        280.0f, 
        320.0f, 
        65.0f
    };
    const float colores[TOTAL_PLANETAS][3] =
    {
        {0.5f, 0.5f, 0.5f}, 
        {0.9f, 0.7f, 0.4f}, 
        {0.2f, 0.5f, 1.0f}, 
        {0.9f, 0.3f, 0.2f},
        {0.9f, 0.6f, 0.3f}, 
        {0.9f, 0.8f, 0.5f}, 
        {0.5f, 0.8f, 0.9f}, 
        {0.2f, 0.4f, 0.8f}
    };

    for (int i = 0; i < TOTAL_PLANETAS; i++) 
    {
        strcpy(planetas[i].nombre, nombres[i]);
        planetas[i].radio = radios[i];
        planetas[i].distancia = distancias[i];
        planetas[i].velocidad = velocidades[i];
        planetas[i].angulo = angulos[i];
        planetas[i].colorR = colores[i][0];
        planetas[i].colorG = colores[i][1];
        planetas[i].colorB = colores[i][2];
        planetas[i].textura_id = cargarTexturaBMP(archivos[i]);
    }
}

//Generar posiciones fijas de las estrellas una sola vez
void inicializar_estrellas(void) 
{
    srand(12345);
    for(int i = 0; i < TOTAL_ESTRELLAS; i++) 
    {
        estrellas[i][0] = ((float)(rand() % 600)-300.0f)/10.0f;
        estrellas[i][1] = ((float)(rand() % 600)-300.0f)/10.0f;
        estrellas[i][2] = ((float)(rand() % 600)-300.0f)/10.0f;
    }
}

//Dibujar texto 2D
void dibujar_texto_2d(float x, float y, const char *texto) 
{
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
        glLoadIdentity();
        gluOrtho2D(0, 800, 0, 600);

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
            glLoadIdentity();
            glRasterPos2f(x, y);
            for(const char *c = texto; *c != '\0'; c++) 
            {
                glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
            }
        glPopMatrix();

        glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_LIGHTING);
}

//Dibujar texto centrado en X (sobre ancho base 800)
void dibujar_texto_centrado(float y, const char *texto)
{
    int ancho = 0;
    for(const char *c = texto; *c != '\0'; c++)
    {
        ancho += glutBitmapWidth(GLUT_BITMAP_HELVETICA_18, *c);
    }
    float x = (800.0f - (float)ancho) / 2.0f;
    dibujar_texto_2d(x, y, texto);
}

//Dibujar barra de vida 2D
void dibujar_barra_vida_2d(float x, float y, float ancho, float alto, int actual, int max, float r, float g, float b)
{
    if(actual < 0) actual =0;
    if(max <= 0) max =1;
    float porcentaje =(float)actual/(float)max;

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
        glLoadIdentity();
        gluOrtho2D(0, 800, 0, 600);

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
            glLoadIdentity();
            //Fondo gris
            glColor3f(0.25f, 0.25f, 0.25f);
            glRectf(x, y, x + ancho, y + alto);
            //Relleno de vida actual
            glColor3f(r, g, b);
            glRectf(x, y, x + (ancho * porcentaje), y + alto);
        glPopMatrix();

        glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_LIGHTING);
}

//Cuadro de fondo 2D para mensajes finales
void dibujar_cuadro_2d(float x1, float y1, float x2, float y2, float r, float g, float b)
{
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
        glLoadIdentity();
        gluOrtho2D(0, 800, 0, 600);

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
            glLoadIdentity();
            glColor3f(r, g, b);
            glRectf(x1, y1, x2, y2);
        glPopMatrix();

        glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_LIGHTING);
}

//Dibujar estrellas de fondo
void dibujar_estrellas(void) 
{
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glColor3f(1.0f, 1.0f, 1.0f);
    glPointSize(2.0f);
    glBegin(GL_POINTS);
        for(int i = 0; i < TOTAL_ESTRELLAS; i++) 
        {
            glVertex3f(estrellas[i][0], estrellas[i][1], estrellas[i][2]);
        }
    glEnd();

    glEnable(GL_LIGHTING);
}

//Dibujar esferas con textura
void dibujar_esfera_planeta(Planeta p, float radio_custom, int slices, int stacks) 
{
    if(p.textura_id != 0) 
    {
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, mat_planeta_amb);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mat_planeta_diff);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_planeta_spec);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, mat_planeta_shin);

        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, p.textura_id);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        glColor3f(1.0f, 1.0f, 1.0f);

        gluSphere(quad, radio_custom, slices, stacks);

        glDisable(GL_TEXTURE_2D);
    }else 
    {
        GLfloat amb[]  = { p.colorR * 0.3f, p.colorG * 0.3f, p.colorB * 0.3f, 1.0f };
        GLfloat diff[] = { p.colorR, p.colorG, p.colorB, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diff);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_planeta_spec);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, mat_planeta_shin);

        glutSolidSphere(radio_custom, slices, stacks);
    }
}

//Dibujar el Sistema Solar
void dibujar_sistema_solar(void) 
{
    //Sol con emision
    glPushMatrix();
        GLfloat sin_luz[]     = {0.0f, 0.0f, 0.0f, 1.0f};
        GLfloat emision_sol[] = {1.0f, 0.85f, 0.15f, 1.0f};
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, sin_luz);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, sin_luz);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, sin_luz);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emision_sol);
        glutSolidSphere(sol.radio, 32, 32);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, sin_luz);
    glPopMatrix();

    //Planetas en orbita
    for (int i = 0; i < TOTAL_PLANETAS; i++) 
    {
        glPushMatrix();
            glRotatef(planetas[i].angulo, 0.0f, 1.0f, 0.0f);
            glTranslatef(planetas[i].distancia, 0.0f, 0.0f);

            glPushMatrix();
                //Alinea los polos arriba/abajo con la vista de frente
                glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
                dibujar_esfera_planeta(planetas[i], planetas[i].radio, 28, 28);
            glPopMatrix();

            //Anillo de Saturno
            if(i == SATURNO) 
            {
                glPushMatrix();
                    glRotatef(75.0f, 1.0f, 0.0f, 0.0f);
                    glDisable(GL_TEXTURE_2D);
                    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, mat_anillo_amb);
                    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mat_anillo_diff);
                    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_anillo_spec);
                    gluDisk(quad, planetas[i].radio + 0.12f, planetas[i].radio + 0.45f, 40, 1);
                glPopMatrix();
            }
        glPopMatrix();
    }
}

//Dibuja la superficie curva del planeta
void dibujar_superficie_planeta(int idx) 
{
    float R = 12.0f;

    glPushMatrix();
        glTranslatef(0.0f, -R - 0.6f, 0.0f);
        glRotatef(rot_planeta_surf, 0.0f, 1.0f, 0.0f);

        //Solo en Saturno giramos la esfera para que las lineas sean con el anillo
        glPushMatrix();
            if(idx == SATURNO)
                glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            dibujar_esfera_planeta(planetas[idx], R, 48, 48);
        glPopMatrix();

        //Anillo
        if (idx == SATURNO)
        {
            glPushMatrix();
                glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
                glDisable(GL_TEXTURE_2D);
                glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, mat_anillo_amb);
                glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mat_anillo_diff);
                glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_anillo_spec);
                gluDisk(quad, R + 1.8f, R + 7.0f, 60, 1);
            glPopMatrix();
        }
    glPopMatrix();
}

//Pila de estados
void push_estado(EstadoJuego e)
{
    NodoEstado *nuevo=(NodoEstado*)malloc(sizeof(NodoEstado));
    if(!nuevo) return;
    nuevo->estado =e;
    nuevo->sig =pila_estados;
    pila_estados =nuevo;
}

void pop_estado(void)
{
    if(pila_estados == NULL) return;
    NodoEstado *tmp=pila_estados;
    pila_estados=pila_estados->sig;
    free(tmp);
}

EstadoJuego estado_actual(void)
{
    if(pila_estados == NULL) return ESTADO_MENU;
    return pila_estados->estado;
}

//Devuelve el estado que hay debajo cuando esta en pausa
EstadoJuego estado_base(void)
{
    if(pila_estados != NULL && pila_estados->estado == ESTADO_PAUSA && pila_estados->sig != NULL)
        return pila_estados->sig->estado;
    return estado_actual();
}

//Interpolacion lineal para tomas de camara
float lerp(float a, float b, float t)
{
    if(t < 0.0f) t = 0.0f;
    if(t > 1.0f) t = 1.0f;
    return a + (b - a) * t;
}

void liberar_pila(void)
{
    while(pila_estados != NULL) pop_estado();
}

//Lista enlazada de proyectiles
void agregar_proyectil(float x, float y, float z, float vx, int es_enemigo)
{
    Proyectil *nuevo =(Proyectil*)malloc(sizeof(Proyectil));
    if(!nuevo) return;
    nuevo->x =x;
    nuevo->y =y;
    nuevo->z =z;
    nuevo->vx =vx;
    nuevo->es_enemigo =es_enemigo;
    nuevo->sig =lista_proyectiles;
    lista_proyectiles =nuevo;
}

void liberar_proyectiles(void)
{
    while(lista_proyectiles != NULL)
    {
        Proyectil *tmp =lista_proyectiles;
        lista_proyectiles =lista_proyectiles->sig;
        free(tmp);
    }
}

void actualizar_proyectiles(void)
{
    Proyectil *actual = lista_proyectiles;
    Proyectil *ant = NULL;

    while(actual != NULL)
    {
        actual->x += actual->vx;
        int impacto = 0;

        if(!actual->es_enemigo)
        {
            //Colision proyectil de Xancho vs Villano
            float dx = actual->x - villano_x;
            float dy = actual->y - villano_y;
            if(sqrtf(dx * dx + dy * dy) < 1.05f)
            {
                vida_jefe -=(20 + extra_ataque);
                cambiar_expresion_villano(4);//Triste al recibir dano
                impacto = 1;
            }
        }else
        {
            //Colision proyectil del Villano vs Xancho
            float dx = actual->x - xancho_x;
            float dy = actual->y - (xancho_y + 0.05f);
            if(sqrtf(dx * dx + dy * dy) < 0.45f)
            {
                vida_xancho -=15;
                cambiar_expresion_villano(2);//Feliz al golpear
                impacto = 1;
            }
        }

        if(impacto || actual->x > 4.0f || actual->x < -4.0f)
        {
            Proyectil *borrar = actual;
            if(ant == NULL) lista_proyectiles = actual->sig;
            else ant->sig = actual->sig;
            actual = actual->sig;
            free(borrar);
        }else
        {
            ant = actual;
            actual = actual->sig;
        }
    }
}

void dibujar_proyectiles(void)
{
    Proyectil *actual =lista_proyectiles;
    while(actual != NULL)
    {
        glPushMatrix();
            glDisable(GL_TEXTURE_2D);
            glTranslatef(actual->x, actual->y, actual->z);
            if(actual->es_enemigo)
                aplicar_material(0.20f, 1.00f, 0.25f, 40.0f);
            else
                aplicar_material(1.00f, 0.85f, 0.10f, 50.0f);
            glutSolidSphere(0.11f, 12, 12);
        glPopMatrix();
        actual = actual->sig;
    }
}

//Cola de los 3 niveles globales
void encolar_nivel(int num, const char *dif, int vida, float vel, int cad)
{
    NodoNivel *nuevo=(NodoNivel*)malloc(sizeof(NodoNivel));
    if(!nuevo) return;
    nuevo->numero =num;
    strcpy(nuevo->dificultad, dif);
    nuevo->vida_jefe =vida;
    nuevo->vel_jefe =vel;
    nuevo->cadencia_jefe =cad;
    nuevo->sig = NULL;

    if(cola_niveles.final == NULL)
    {
        cola_niveles.frente=nuevo;
        cola_niveles.final=nuevo;
    }else
    {
        cola_niveles.final->sig=nuevo;
        cola_niveles.final=nuevo;
    }
}

void liberar_cola(void)
{
    while(cola_niveles.frente !=NULL)
    {
        NodoNivel *tmp = cola_niveles.frente;
        cola_niveles.frente = cola_niveles.frente->sig;
        free(tmp);
    }
    cola_niveles.final =NULL;
}

void inicializar_niveles(void)
{
    liberar_cola();
    //Nivel 1: Facil | Nivel 2: Medio | Nivel 3: Dificil
    encolar_nivel(1, "Facil",   100, 1.5f, 110);
    encolar_nivel(2, "Medio",   150, 2.4f, 75);
    encolar_nivel(3, "Dificil", 200, 3.3f, 50);
}

int siguiente_nivel(void)
{
    if(cola_niveles.frente == NULL) return 0;

    NodoNivel *tmp = cola_niveles.frente;
    nivel_actual = tmp->numero;
    strcpy(dif_actual, tmp->dificultad);
    vida_jefe_max = tmp->vida_jefe;
    vel_jefe = tmp->vel_jefe;
    cadencia_jefe = tmp->cadencia_jefe;

    cola_niveles.frente = tmp->sig;
    if(cola_niveles.frente == NULL) cola_niveles.final = NULL;
    free(tmp);

    liberar_proyectiles();

    vida_jefe = vida_jefe_max;
    vida_xancho = vida_xancho_max;
    contador_ataque = 0;

    cambiar_expresion_villano(1);
    return 1;
}

//Arbol de 3 nodos para elegir mejora
NodoOpcion* crear_opcion(const char *txt, int bv, int ba)
{
    NodoOpcion *n = (NodoOpcion*)malloc(sizeof(NodoOpcion));
    if(!n) return NULL;
    strcpy(n->pregunta, txt);
    n->bono_vida = bv;
    n->bono_ataque = ba;
    n->izq = NULL;
    n->der = NULL;
    return n;
}

void inicializar_opciones(void)
{
    raiz_opcion = crear_opcion("Que opcion deseas para la mision?", 0, 0);
    raiz_opcion->izq = crear_opcion("Escudo", 30, 0);
    raiz_opcion->der = crear_opcion("Ataque", 0, 10);
}

void liberar_opciones(NodoOpcion *n)
{
    if(n == NULL) return;
    liberar_opciones(n->izq);
    liberar_opciones(n->der);
    free(n);
}

void ir_a_opcion(void)
{
    vista_superficie = 1;
    rot_cam_x = 0.0f;
    rot_cam_y = 0.0f;
    escala_escena = 1.0f;
    pausado = 0;
    xancho_x = 0.0f;
    xancho_y = -0.05f;
    vel_salto = 0.0f;
    en_suelo = 1;
    liberar_proyectiles();
    push_estado(ESTADO_OPCION);
}

void iniciar_partida(void)
{
    vista_superficie =1;
    rot_cam_x =0.0f;
    rot_cam_y =0.0f;
    escala_escena =1.0f;
    pausado =0;

    xancho_x =-1.35f;
    xancho_y =-0.05f;
    vel_salto =0.0f;
    en_suelo =1;

    vida_xancho_max = 100 + extra_vida;
    vida_xancho = vida_xancho_max;
    contador_ataque = 0;

    inicializar_niveles();
    siguiente_nivel();

    liberar_pila();
    push_estado(ESTADO_MENU);
    push_estado(ESTADO_JUEGO);
}

//Ciclo de actualizacion a 60 FPS(16 ms)
void update(int valor) 
{
    if(!pausado) 
    {
        anim_tiempo += 0.016f;

        if(espera_fin > 0.0f)
        {
            espera_fin -= 0.016f;
            if(espera_fin < 0.0f) espera_fin = 0.0f;
        }

        for(int i = 0; i < TOTAL_PLANETAS; i++) 
        {
            planetas[i].angulo += planetas[i].velocidad;
            if (planetas[i].angulo >= 360.0f) 
                planetas[i].angulo -= 360.0f;
        }
        rot_planeta_surf += 0.08f;
        if(rot_planeta_surf >= 360.0f) 
            rot_planeta_surf -= 360.0f;

        //Avance del morphing facial del Villano
        if(morph_t < 1.0f)
        {
            morph_t += 0.04f;
            if(morph_t > 1.0f) morph_t = 1.0f;
            interpolar_rostro();
        }

        if(estado_actual() == ESTADO_CINEMATICA)
        {
            tiempo_cine += 0.016f;

            villano_x = 1.35f;
            villano_y = 0.90f + sinf(anim_tiempo * 1.5f) * 0.18f;

            //Cambios automaticos de expresion del Villano por escena
            int fase = 1;
            if(tiempo_cine >= 81.0f) fase = 5;
            else if(tiempo_cine >= 70.0f) fase = 4;
            else if(tiempo_cine >= 58.0f) fase = 3;
            else if(tiempo_cine >= 46.0f) fase = 2;

            if(fase != escena_cine_ant)
            {
                escena_cine_ant = fase;
                if(fase == 1) cambiar_expresion_villano(1);//Serio
                else if(fase == 2) cambiar_expresion_villano(2);//Feliz
                else if(fase == 3) cambiar_expresion_villano(3);//Enojado
                else if(fase == 4) cambiar_expresion_villano(4);//Triste
                else if(fase == 5) cambiar_expresion_villano(3);//Enojado
            }

            //Al completar 92 segundos (1:32) pasa a elegir mejora y jugar
            if(tiempo_cine >= 92.0f)
            {
                pop_estado();
                ir_a_opcion();
            }
        }

        if(estado_actual() == ESTADO_JUEGO && vista_superficie)
        {
            //Gravedad del salto de Xancho
            if(!en_suelo)
            {
                xancho_y += vel_salto;
                vel_salto -= 0.012f;
                if(xancho_y <= -0.05f)
                {
                    xancho_y = -0.05f;
                    vel_salto = 0.0f;
                    en_suelo = 1;
                }
            }

            //Movimiento del Villano en X y Y (acelera segun vel_jefe del nivel)
            villano_x = 1.60f + sinf(anim_tiempo * vel_jefe * 0.7f) * 0.75f;
            villano_y = 0.80f + cosf(anim_tiempo * vel_jefe) * 0.45f;

            //Ataque automatico del Villano segun dificultad
            contador_ataque++;
            if(contador_ataque >= cadencia_jefe)
            {
                contador_ataque = 0;
                float vel_bala = -0.06f - (nivel_actual * 0.02f);
                agregar_proyectil(villano_x - 0.40f, villano_y - 0.40f, 1.35f, vel_bala, 1);
                cambiar_expresion_villano(3);//Enojado al atacar
            }

            actualizar_proyectiles();

            //Avance automatico de nivel o fin de partida
            if(vida_jefe <= 0)
            {
                if(!siguiente_nivel())
                {
                    liberar_proyectiles();
                    espera_fin = 1.5f;
                    rot_cam_x = 0.0f;
                    rot_cam_y = 0.0f;
                    escala_escena = 1.0f;
                    push_estado(ESTADO_VICTORIA);
                }
            }
            else if(vida_xancho <= 0)
            {
                liberar_proyectiles();
                espera_fin = 1.5f;
                rot_cam_x = 0.0f;
                rot_cam_y = 0.0f;
                escala_escena = 1.0f;
                cambiar_expresion_villano(2);//Feliz por derrotar a Xancho
                push_estado(ESTADO_DERROTA);
            }
        }
    }
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void display(void) 
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    EstadoJuego base = estado_base();
    int ver_planeta = 0;

    if(base == ESTADO_CINEMATICA)
    {
        if(tiempo_cine < 23.0f)
        {
            //Toma 1 (0-23s): Orbital del Sistema Solar
            float t = tiempo_cine / 23.0f;
            float ang = t * 1.6f;
            float rad = lerp(26.0f, 15.0f, t);
            gluLookAt(sinf(ang) * rad, lerp(16.0f, 8.0f, t), cosf(ang) * rad,
                      0.0f, 0.0f, 0.0f,
                      0.0f, 1.0f, 0.0f);
            ver_planeta = 0;
        }
        else if(tiempo_cine < 46.0f)
        {
            //Toma 2 (23-46s): Acercamiento frontal a Xancho
            float t = (tiempo_cine - 23.0f) / 23.0f;
            gluLookAt(lerp(-2.4f, -0.8f, t), lerp(1.3f, 0.55f, t), lerp(5.6f, 4.3f, t),
                      -1.35f, 0.05f, 1.5f,
                      0.0f, 1.0f, 0.0f);
            ver_planeta = 1;
        }
        else if(tiempo_cine < 70.0f)
        {
            //Toma 3 (46-70s): Primer plano centrado al rostro del Villano
            float t = (tiempo_cine - 46.0f) / 24.0f;
            gluLookAt(lerp(0.2f, 1.5f, t), lerp(1.10f, 0.90f, t), lerp(5.2f, 4.4f, t),
                      1.35f, 0.90f, 1.1f,
                      0.0f, 1.0f, 0.0f);
            ver_planeta = 1;
        }
        else
        {
            //Toma 4 (70-92s): Plano general de duelo hacia camara de juego
            float t = (tiempo_cine - 70.0f) / 22.0f;
            gluLookAt(lerp(1.5f, 0.0f, t), lerp(0.90f, 1.8f, t), lerp(4.4f, 7.5f, t),
                      lerp(1.35f, 0.0f, t), lerp(0.90f, 0.4f, t), lerp(1.1f, 0.0f, t),
                      0.0f, 1.0f, 0.0f);
            ver_planeta = 1;
        }
    }else
    {
        ver_planeta = (vista_superficie && base != ESTADO_MENU);

        if(ver_planeta) 
        {
            gluLookAt(0.0f, 1.8f, 7.5f,
                      0.0f, 0.4f, 0.0f,
                      0.0f, 1.0f, 0.0f);
        }else 
        {
            gluLookAt(0.0f, 14.0f, 24.0f,
                      0.0f, 0.0f, 0.0f,
                      0.0f, 1.0f, 0.0f);
        }

        //Rotacion con flechas
        glRotatef(rot_cam_x, 1.0f, 0.0f, 0.0f);
        glRotatef(rot_cam_y, 0.0f, 1.0f, 0.0f);
    }

    //Posicionar las dos luces activas
    glLightfv(GL_LIGHT0, GL_POSITION, light0_position);
    glLightfv(GL_LIGHT1, GL_POSITION, light1_position);
    glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, light1_spot_dir);

    //Fondo de estrellas
    glPushMatrix();
        glRotatef(-rot_planeta_surf * 0.5f, 0.0f, 1.0f, 0.0f);
        dibujar_estrellas();
    glPopMatrix();

    //Escenario con escalado
    glPushMatrix();
        glScalef(escala_escena, escala_escena, escala_escena);
        if(ver_planeta) 
        {
            dibujar_superficie_planeta(planeta_actual);

            float rebote_xancho  = fabsf(sinf(anim_tiempo * 3.5f)) * 0.14f;

            //Xancho sobre la superficie del planeta
            if(base != ESTADO_DERROTA)
            {
                float y_xancho = en_suelo ? (xancho_y + rebote_xancho) : xancho_y;
                glPushMatrix();
                    glTranslatef(xancho_x, y_xancho, 1.5f);
                    glRotatef(22.0f, 0.0f, 1.0f, 0.0f);
                    dibujar_xancho();
                glPopMatrix();
            }

            //Villano Reptiliano frente a Xancho
            if(base != ESTADO_OPCION && base != ESTADO_VICTORIA)
            {
                glPushMatrix();
                    glTranslatef(villano_x, villano_y, 1.1f);
                    glRotatef(-18.0f, 0.0f, 1.0f, 0.0f);
                    glScalef(1.15f, 1.15f, 1.15f);
                    dibujar_villano();
                glPopMatrix();

                dibujar_proyectiles();
            }
        }else 
        {
            dibujar_sistema_solar();
        }
    glPopMatrix();

    //HUD
    if(base == ESTADO_MENU)
    {
        glColor3f(1.0f, 0.88f, 0.2f);
        dibujar_texto_centrado(572, "SUPERVIVENCIA PLANETARIA");
        glColor3f(1.0f, 1.0f, 1.0f);
        dibujar_texto_centrado(544, "[C] Cinematica  |  [ENTER] Jugar Directo  |  [Q] Salir");
    }
    else if(base == ESTADO_CINEMATICA)
    {
        char reloj[60];
        int segs = (int)tiempo_cine;
        glColor3f(0.8f, 0.9f, 1.0f);
        snprintf(reloj, sizeof(reloj), "Cinematica %02d:%02d / 01:32", segs / 60, segs % 60);
        dibujar_texto_2d(20, 574, reloj);

        //Subtitulos cinematograficos
        const char *sub = "";
        if(tiempo_cine < 11.5f)      sub = "En los confines del Sistema Solar, la paz ha sido interrumpida...";
        else if(tiempo_cine < 23.0f) sub = "El Villano Reptiliano amenaza con dominar todos los planetas.";
        else if(tiempo_cine < 34.5f) sub = "Solo un heroe se atreve a enfrentarlo: Xancho.";
        else if(tiempo_cine < 46.0f) sub = "Xancho: No dejare que destruyas este sistema planetario.";
        else if(tiempo_cine < 58.0f) sub = "Villano: Jajaja! Nadie podra detener mi poder.";
        else if(tiempo_cine < 70.0f) sub = "Villano: Preparate para sufrir mi furia en 3 niveles!";
        else if(tiempo_cine < 81.0f) sub = "El destino de los planetas depende de esta batalla.";
        else                         sub = "Elige tu mejora y derrota al Villano!";

        glColor3f(1.0f, 0.95f, 0.45f);
        dibujar_texto_centrado(48, sub);

        glColor3f(0.8f, 0.9f, 1.0f);
        dibujar_texto_centrado(15, "P:Pausar/Reanudar | R:Reiniciar | ENTER:Ir al Juego | Q:Salir");

        if(pausado)
        {
            glColor3f(1.0f, 0.85f, 0.2f);
            dibujar_texto_centrado(540, "PAUSADO");
        }
    }
    else if(base == ESTADO_OPCION && raiz_opcion != NULL)
    {
        glColor3f(0.4f, 1.0f, 0.4f);
        dibujar_texto_centrado(572, raiz_opcion->pregunta);
        glColor3f(1.0f, 1.0f, 1.0f);
        dibujar_texto_centrado(544, "[1] Escudo (+30 Vida)  |  [2] Ataque (+10 Poder)");
    }
    else if(base == ESTADO_VICTORIA)
    {
        dibujar_cuadro_2d(150, 235, 650, 385, 0.06f, 0.14f, 0.08f);
        glColor3f(0.3f, 1.0f, 0.4f);
        dibujar_texto_centrado(345, "VICTORIA! HAS SALVADO EL SISTEMA SOLAR");
        glColor3f(1.0f, 1.0f, 1.0f);
        dibujar_texto_centrado(305, "Xancho derroto al Villano Reptiliano en los 3 niveles.");
        glColor3f(1.0f, 0.90f, 0.35f);
        if(espera_fin <= 0.0f)
            dibujar_texto_centrado(260, "Presiona [ENTER] para volver al Menu Principal");
    }
    else if(base == ESTADO_DERROTA)
    {
        dibujar_cuadro_2d(150, 235, 650, 385, 0.18f, 0.05f, 0.05f);
        glColor3f(1.0f, 0.30f, 0.30f);
        dibujar_texto_centrado(345, "DERROTA! XANCHO HA CAIDO EN COMBATE");
        glColor3f(1.0f, 1.0f, 1.0f);
        dibujar_texto_centrado(305, "El Villano Reptiliano domino el planeta... Intentalo de nuevo!");
        glColor3f(1.0f, 0.90f, 0.35f);
        if(espera_fin <= 0.0f)
            dibujar_texto_centrado(260, "Presiona [ENTER] para volver al Menu Principal");
    }
    else
    {
        char buffer[110];
        glColor3f(1.0f, 1.0f, 1.0f);
        if(vista_superficie) 
        {
            snprintf(buffer, sizeof(buffer), "Nivel %d/3 (%s) | Planeta: %s | Bono: +%dHP +%dATK",
                    nivel_actual, dif_actual, planetas[planeta_actual].nombre, extra_vida, extra_ataque);
            dibujar_texto_2d(20, 574, buffer);

            //Barra de vida de Xancho (izquierda)
            dibujar_barra_vida_2d(20, 544, 180, 14, vida_xancho, vida_xancho_max, 0.20f, 0.85f, 0.30f);
            glColor3f(0.85f, 1.0f, 0.85f);
            snprintf(buffer, sizeof(buffer), "Xancho: %d/%d", vida_xancho, vida_xancho_max);
            dibujar_texto_2d(210, 545, buffer);

            //Barra de vida del Villano (derecha)
            dibujar_barra_vida_2d(590, 544, 190, 14, vida_jefe, vida_jefe_max, 0.95f, 0.20f, 0.20f);
            glColor3f(1.0f, 0.80f, 0.80f);
            snprintf(buffer, sizeof(buffer), "Villano: %d/%d", vida_jefe, vida_jefe_max);
            dibujar_texto_2d(440, 545, buffer);
        }else 
        {
            snprintf(buffer, sizeof(buffer), "Escenario: Sistema Solar Completo | Escala: %.1fx",
                    escala_escena);
            dibujar_texto_2d(20, 574, buffer);
        }

        glColor3f(0.8f, 0.9f, 1.0f);
        dibujar_texto_2d(15, 15, "J/L:Mover | W:Saltar | Esp:Disparar | 1-8:Planeta | E:Expr | P:Pausa");

        if(pausado) 
        {
            glColor3f(1.0f, 0.85f, 0.2f);
            dibujar_texto_centrado(512, "PAUSADO");
        }
    }
    glutSwapBuffers();
}

void reshape(int width, int height) 
{
    if(height == 0) height = 1;
    float aspect = (float)width / (float)height;

    glViewport(0, 0, (GLsizei)width, (GLsizei)height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    gluPerspective(45.0f, aspect, 1.0f, 150.0f);

    glMatrixMode(GL_MODELVIEW);
}

void specialKeys(int key, int x, int y) 
{
    EstadoJuego est = estado_actual();
    if(est != ESTADO_JUEGO && est != ESTADO_MENU) return;

    if(key == GLUT_KEY_RIGHT)
       rot_cam_y += 4;
    else if(key == GLUT_KEY_LEFT)
       rot_cam_y -= 4;
    else if(key == GLUT_KEY_UP)
       rot_cam_x += 4;
    else if(key == GLUT_KEY_DOWN)
       rot_cam_x -= 4;
}

void normalKeys(unsigned char key, int x, int y) 
{
    EstadoJuego est = estado_actual();

    switch (key) 
    {
        case 'q':
        case 'Q':
        case 27://Escape
            liberar_pila();
            liberar_cola();
            liberar_opciones(raiz_opcion);
            liberar_grafo();
            liberar_proyectiles();
            if (quad != NULL) gluDeleteQuadric(quad);
            exit(0);
            break;
        case 13://Enter
            if (est == ESTADO_MENU)
              ir_a_opcion();
            else if (est == ESTADO_CINEMATICA)
            {
              pop_estado();
              ir_a_opcion();
            }
            else if ((est == ESTADO_VICTORIA || est == ESTADO_DERROTA) && espera_fin <= 0.0f)
            {
              pausado = 0;
              rot_cam_x = 0.0f;
              rot_cam_y = 0.0f;
              escala_escena = 1.0f;
              liberar_proyectiles();
              liberar_pila();
              push_estado(ESTADO_MENU);
            }
            break;
        case 'p':
        case 'P':
            if (est == ESTADO_JUEGO || est == ESTADO_CINEMATICA)
            {
                push_estado(ESTADO_PAUSA);
                pausado = 1;
            }
            else if (est == ESTADO_PAUSA)
            {
                pop_estado();
                pausado = 0;
            }
            break;
        case 'v':
        case 'V':
            vista_superficie = !vista_superficie;
            rot_cam_x = 0.0f;
            rot_cam_y = 0.0f;
            escala_escena = 1.0f;
            break;
        case 'r':
        case 'R':
            if (est == ESTADO_CINEMATICA || (est == ESTADO_PAUSA && estado_base() == ESTADO_CINEMATICA))
            {
                if (est == ESTADO_PAUSA) { pop_estado(); pausado = 0; }
                tiempo_cine = 0.0f;
                escena_cine_ant = -1;
                cambiar_expresion_villano(1);
            }else
            {
                rot_cam_x = 0.0f;
                rot_cam_y = 0.0f;
                escala_escena = 1.0f;
                cambiar_expresion_villano(1);
            }
            break;
        case 'e':
        case 'E':
            //Cicla entre las 4 expresiones (1 -> 2 -> 3 -> 4 -> 1)
            cambiar_expresion_villano((estado_villano % 4) + 1);
            break;
        case 'd':
        case 'D':
            if (escala_escena < 2.5f) escala_escena += 0.1f;
            break;
        case 's':
        case 'S':
            if (escala_escena > 0.15f) escala_escena -= 0.1f;
            break;
        case '1':
            if (est == ESTADO_OPCION && raiz_opcion != NULL)
            {
                extra_vida = raiz_opcion->izq->bono_vida;
                extra_ataque = raiz_opcion->izq->bono_ataque;
                iniciar_partida();
            }
            else
                planeta_actual = MERCURIO;
            break;
        case '2':
            if (est == ESTADO_OPCION && raiz_opcion != NULL)
            {
                extra_vida = raiz_opcion->der->bono_vida;
                extra_ataque = raiz_opcion->der->bono_ataque;
                iniciar_partida();
            }
            else
                planeta_actual = VENUS;
            break;
        case '3': 
            planeta_actual = TIERRA;
            break;
        case '4': 
            planeta_actual = MARTE;
            break;
        case '5': 
            planeta_actual = JUPITER;
            break;
        case '6': 
            planeta_actual = SATURNO;
            break;
        case '7': 
            planeta_actual = URANO;
            break;
        case '8': 
            planeta_actual = NEPTUNO;
            break;
        case 'j':
        case 'J':
            if (est == ESTADO_JUEGO && xancho_x > -2.95f) xancho_x -= 0.22f;
            break;
        case 'l':
        case 'L':
            if (est == ESTADO_JUEGO && xancho_x < 0.35f) xancho_x += 0.22f;
            break;
        case 'w':
        case 'W':
            if (est == ESTADO_JUEGO && en_suelo)
            {
                vel_salto = 0.16f;
                en_suelo = 0;
            }
            break;
        case ' ':
            if (est == ESTADO_JUEGO)
                agregar_proyectil(xancho_x + 0.35f, xancho_y + 0.15f, 1.30f, 0.14f, 0);
            break;
        case 'c':
        case 'C':
            if (est == ESTADO_MENU)
            {
                villano_x = 1.35f; 
                villano_y = 0.90f;
                liberar_proyectiles();
                tiempo_cine = 0.0f;
                escena_cine_ant = -1;
                xancho_x = -1.35f;
                xancho_y = -0.05f;
                vel_salto = 0.0f;
                en_suelo = 1;
                pausado = 0;
                rot_cam_x = 0.0f;
                rot_cam_y = 0.0f;
                escala_escena = 1.0f;
                push_estado(ESTADO_CINEMATICA);
            }
            break;
    }
}

void init(void) 
{
    glClearColor(0.02f, 0.02f, 0.05f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_NORMALIZE);

    //Iluminacion (2 activas)
    glEnable(GL_LIGHTING);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);

    GLfloat global_ambient[] ={0.25f, 0.25f, 0.28f, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, global_ambient);

    //Fuente Global/Direccional
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light0_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light0_specular);

    //Fuente Puntual/Spotlight
    glEnable(GL_LIGHT1);
    glLightfv(GL_LIGHT1, GL_AMBIENT, light1_ambient);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_diffuse);
    glLightfv(GL_LIGHT1, GL_SPECULAR, light1_specular);
    glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 45.0f);
    glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 4.0f);

    //Molde con textura
    quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluQuadricNormals(quad, GLU_SMOOTH);

    dib_grafo();
    cargar_textura_villano();
    cargar_textura_xancho();
    inicializar_estrellas();
    inicializar_planetas();

    inicializar_opciones();
    push_estado(ESTADO_MENU);
}

int main(int argc, char **argv) 
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Supervivencia Planetaria - Proyecto Final GC");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutSpecialFunc(specialKeys);
    glutKeyboardFunc(normalKeys);
    glutTimerFunc(16, update, 0);

    glutMainLoop();
    return 0;
}