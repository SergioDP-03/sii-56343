// MundoServidor.cpp: implementation of the CMundoServidor class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
#include "glut.h"
#include<signal.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include<fcntl.h>
#include<unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <pthread.h>
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

//pthread_create solo deja pasar un void*, asi que meto el mundo y el indice en un struct
struct ArgsJugador {
CMundoServidor* mundo;
int indice;
};

void* hilo_comandos(void* d)
{
ArgsJugador* a=(ArgsJugador*) d;
a->mundo->RecibeComandosJugador(a->indice);
delete a;
return NULL;
}

void* hilo_conexiones(void* d)
{
CMundoServidor* p=(CMundoServidor*) d;
p->GestionaConexiones();
return NULL;
}
CMundoServidor::CMundoServidor()
{
	Init();
}

CMundoServidor::~CMundoServidor()
{
close(fifo);
for (int i=0; i<(int)conexiones.size(); i++)
conexiones[i].Close();
servidor.Close();
}

void CMundoServidor::InitGL()
{
	//Habilitamos las luces, la renderizacion y el color de los materiales
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective( 40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable (GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT) );

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen (mensaje );
	for (int i = 0; i < len; i++) 
		glutBitmapCharacter (GLUT_BITMAP_HELVETICA_18, mensaje[i] );
		
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable( GL_DEPTH_TEST );
}
void CMundoServidor::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	/////////////////
	///////////
	//		AQUI EMPIEZA MI DIBUJO
	char cad[100];
	sprintf(cad,"Jugador1: %d",puntos1);
	print(cad,10,0,1,1,1);
	sprintf(cad,"Jugador2: %d",puntos2);
	print(cad,650,0,1,1,1);
	int i;
	for(i=0;i<paredes.size();i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	/////////////////
	///////////
	//		AQUI TERMINA MI DIBUJO
	////////////////////////////

	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundoServidor::OnTimer(int value)
{	
	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);
	int i;
	for(i=0;i<paredes.size();i++)
	{
		paredes[i].Rebota(esfera);
		paredes[i].Rebota(jugador1);
		paredes[i].Rebota(jugador2);
	}

	jugador1.Rebota(esfera);
	jugador2.Rebota(esfera);
	if(fondo_izq.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=2+2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=2+2*rand()/(float)RAND_MAX;
		puntos2++;
char cad[200];
sprintf(cad, "Jugador 2 marca 1 punto, lleva un total de %d puntos.\n",puntos2);
write(fifo, cad, strlen(cad));
if(puntos2 >=3) exit(0);
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;
		puntos1++;
char cad[200];
sprintf(cad, "Jugador 1 marca 1 punto, lleva un total de %d puntos.\n",puntos1);
write(fifo, cad, strlen(cad));
if(puntos1 >=3) exit(0);
	}
//envio las coordenadas al cliente
char cad[200]={0};
sprintf(cad,"%f %f %f %f %f %f %f %f %f %f %d %d", esfera.centro.x,esfera.centro.y, jugador1.x1,jugador1.y1,jugador1.x2,jugador1.y2,jugador2.x1,jugador2.y1,jugador2.x2,jugador2.y2, puntos1, puntos2);
pthread_mutex_lock(&mutex);
for (int i=0; i<(int)conexiones.size(); i++)
conexiones[i].Send(cad, sizeof(cad));
pthread_mutex_unlock(&mutex);
}

void CMundoServidor::OnKeyboardDown(unsigned char key, int x, int y)
{
	switch(key)
	{
//	case 'a':jugador1.velocidad.x=-1;break;
//	case 'd':jugador1.velocidad.x=1;break;
	case 's':jugador1.velocidad.y=-4;break;
	case 'w':jugador1.velocidad.y=4;break;
	case 'l':jugador2.velocidad.y=-4;break;
	case 'o':jugador2.velocidad.y=4;break;

	}
}

void CMundoServidor::RecibeComandosJugador(int indice)
{
//el jugador 0 mueve la raqueta 1 y el 1 la raqueta 2
Raqueta* r = (indice==0) ? &jugador1 : &jugador2;
while (1) {
char cad[100];
if (conexiones[indice].Receive(cad, sizeof(cad)) < 0) {
printf("Se ha desconectado %s\n", nombres[indice].c_str());
break;
}
unsigned char key;
sscanf(cad,"%c",&key);
if(key=='w' || key=='o') r->velocidad.y=4;
if(key=='s' || key=='l') r->velocidad.y=-4;
}
}

void CMundoServidor::GestionaConexiones()
{
while (1) {
//se queda esperando aqui, pero solo este hilo
Socket s = servidor.Accept();
char nombre[100] = {0};
if (s.Receive(nombre, sizeof(nombre)) < 0) {
s.Close();
continue;
}
//solo este hilo hace push_back, asi que el size() lo leo sin cerrojo
int indice = conexiones.size();
if (indice >= 2) {
printf("Partida llena, se rechaza a %s\n", nombre);
s.Close();
continue;
}
//le digo al cliente que jugador es (0 o 1)
char cad[100] = {0};
sprintf(cad, "%d", indice);
s.Send(cad, sizeof(cad));
//OnTimer recorre los vectores a la vez, por eso el mutex
pthread_mutex_lock(&mutex);
conexiones.push_back(s);
nombres.push_back(nombre);
pthread_mutex_unlock(&mutex);
printf("Jugador %d conectado: %s\n", indice+1, nombre);
//un hilo para las teclas de este jugador
ArgsJugador* a = new ArgsJugador;
a->mundo = this;
a->indice = indice;
pthread_t th;
pthread_create(&th, NULL, hilo_comandos, a);
pthread_detach(th);
}
}
void CMundoServidor::Init()
{
signal(SIGPIPE, SIG_IGN);
	Plano p;
//pared inferior
	p.x1=-7;p.y1=-5;
	p.x2=7;p.y2=-5;
	paredes.push_back(p);

//superior
	p.x1=-7;p.y1=5;
	p.x2=7;p.y2=5;
	paredes.push_back(p);

	fondo_izq.r=0;
	fondo_izq.x1=-7;fondo_izq.y1=-5;
	fondo_izq.x2=-7;fondo_izq.y2=5;

	fondo_dcho.r=0;
	fondo_dcho.x1=7;fondo_dcho.y1=-5;
	fondo_dcho.x2=7;fondo_dcho.y2=5;

	//a la izq
	jugador1.g=0;
	jugador1.x1=-6;jugador1.y1=-1;
	jugador1.x2=-6;jugador1.y2=1;

	//a la dcha
	jugador2.g=0;
	jugador2.x1=6;jugador2.y1=-1;
	jugador2.x2=6;jugador2.y2=1;

fifo=open("/tmp/loggerFIFO", O_WRONLY);
if(fifo<0){
perror("No puede abriste el FIFO");
exit(1);
}
//socket de escucha: todas las interfaces, puerto 12000
char ip[]="0.0.0.0";
if (servidor.InitServer(ip, 12000) < 0) {
	printf("No se puede iniciar el servidor\n");
	exit(1);
}
//los clientes se aceptan en otro hilo, asi el juego arranca sin esperar
pthread_mutex_init(&mutex, NULL);
conexiones.reserve(2);
nombres.reserve(2);
pthread_create(&thid1, NULL, hilo_conexiones, this);
}
