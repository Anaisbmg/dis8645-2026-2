# nombre del programa
TARGET = sampler

# archivos que se compilan. al agregar un efecto nuevo, sumarlo aqui
CPP_SOURCES = main.cpp \
	Grabar.cpp \
	ModoEditar.cpp \
	Mezcla.cpp \
	SDCard.cpp \
	Pantalla.cpp \
	PantallaILI9341.cpp \
	Lucecitas.cpp \
	efectos/Efecto.cpp \
	efectos/EfectoAscenso.cpp \
	efectos/EfectoRebote.cpp \
	efectos/EfectoTono.cpp \
	efectos/EfectoPulsacion.cpp \
	efectos/EfectoTriturador.cpp \
	efectos/EfectoRoboto.cpp \
	efectos/EfectoVelocidad.cpp \
	efectos/EfectoFiltro.cpp

# donde estan las librerias (mismas rutas que test-04)
LIBDAISY_DIR = C:/Users/Hp/Documents/GitHub/DaisyExamples/libDaisy
DAISYSP_DIR = C:/Users/Hp/Documents/GitHub/DaisyExamples/DaisySP

# optimizar por tamano (-Os) en vez de velocidad (-O2): con -O2 el
# programa llenaba el 99,97 % de la memoria flash (128 kb). el daisy es
# suficientemente rapido para no notar la diferencia
OPT = -Os

# rebote (ReverbSc) esta en daisysp-lgpl
USE_DAISYSP_LGPL = 1

# fatfs: lectura y escritura de la tarjeta sd
USE_FATFS = 1

# makefile general de libdaisy
SYSTEM_FILES_DIR = $(LIBDAISY_DIR)/core
include $(SYSTEM_FILES_DIR)/Makefile
