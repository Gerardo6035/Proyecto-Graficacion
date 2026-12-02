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

//Objetos del sistema solar
Planeta sol;
Planeta planetas[TOTAL_PLANETAS];

//Variable textura para las esferas
static GLUquadric* quad = NULL;

//Posicion fija de las estrellas
static float estrellas[TOTAL_ESTRELLAS][3];

//Variables de control
static int pausado = 0;          //Tecla P: 0 = corriendo, 1 = pausado
static int vista_superficie = 1; //1 = Superficie del planeta, 0 = Sistema Solar
static int planeta_actual = MARTE;
static float rot_cam_x = 0.0f;
static float rot_cam_y = 0.0f;
static float escala_escena = 1.0f;
static float rot_planeta_surf = 0.0f;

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

//Ciclo de actualizacion a 60 FPS(16 ms)
void update(int valor) 
{
    if(!pausado) 
    {
        for(int i = 0; i < TOTAL_PLANETAS; i++) 
        {
            planetas[i].angulo += planetas[i].velocidad;
            if (planetas[i].angulo >= 360.0f) 
            {
                planetas[i].angulo -= 360.0f;
            }
        }
        rot_planeta_surf += 0.08f;
        if(rot_planeta_surf >= 360.0f) 
        {
            rot_planeta_surf -= 360.0f;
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

    if(vista_superficie) 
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
        if(vista_superficie) 
        {
            dibujar_superficie_planeta(planeta_actual);
        }else 
        {
            dibujar_sistema_solar();
        }
    glPopMatrix();

    //HUD
    char buffer[110];
    glColor3f(1.0f, 1.0f, 1.0f);
    if(vista_superficie) 
    {
        snprintf(buffer, sizeof(buffer), "Escenario: Superficie de %s | Escala: %.1fx (1-8 cambiar planeta)",
                planetas[planeta_actual].nombre, escala_escena);
    }else 
    {
        snprintf(buffer, sizeof(buffer), "Escenario: Sistema Solar Completo | Escala: %.1fx",
                escala_escena);
    }
    dibujar_texto_2d(20, 565, buffer);

    glColor3f(0.8f, 0.9f, 1.0f);
    dibujar_texto_2d(20, 20, "'V' Vista | '1-8' Planeta | 'Flechas' Rotar | 'd/s' Escala | 'P' Pausa | 'R' Reset");

    if(pausado) 
    {
        glColor3f(1.0f, 0.85f, 0.2f);
        dibujar_texto_2d(340, 300, "PAUSADO");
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
    switch (key) 
    {
        case 'q':
        case 'Q':
        case 27://Escape
            if (quad != NULL) gluDeleteQuadric(quad);
            exit(0);
            break;
        case 'p':
        case 'P':
            pausado = !pausado;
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
            rot_cam_x = 0.0f;
            rot_cam_y = 0.0f;
            escala_escena = 1.0f;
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
            planeta_actual = MERCURIO; 
            break;
        case '2': 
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

    inicializar_estrellas();
    inicializar_planetas();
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