================================================================

PROYECTO SISTEMAS OPERATIVOS 

Simulador de un sistema de ficheros tipo Linux ext simplificado

================================================================



INTEGRANTES DEL EQUIPO:

- Ericka Victoria Robles Sanchez

- Adelaide Fernandez



ENLACE AL VIDEO EXPLICATIVO:

- [https://drive.google.com/file/d/1mN1M30I6B8Zh13PBwCVIa0x3joVnXOIP/view?usp=drive_link]



----------------------------------------------------------------

DESCRIPCION:

Este repositorio contiene el codigo fuente `simul_ext.c` (junto con `cabeceras.h`), 

que implementa un simulador de un sistema deficheros ext simplificado sobre el 

fichero binario `particion.bin`.


----------------------------------------------------------------

TABLA DE APARTADOS DE EVALUACIÓN:

|  Apartado  |  Realizado  |  Observaciones  |
|  ---  |  ---  |  ---  |
|  Lectura de particion.bin y carga de estructuras  |  Sí  |  ---  |
|  Comprobación de comandos  |  Sí  |  ---  |
|  info  |  Sí  |  ---  |
|  bytemaps  |  Sí  |  ---  |
|  dir  |  Sí  |  ---  |
|  rename  |  Sí  |  ---  |
|  imprimir  |  Sí  |  ---  |
|  remove  |  Sí  |  ---  |
|  copy  |  Sí  |  ---  |
|  Grabado en participacion.bin y salir  |  Sí  |  ---  |

----------------------------------------------------------------


COMPILACION Y EJECUCION:

  gcc simul_ext.c -o simul_ext

  ./simul_ext


----------------------------------------------------------------


COMANDOS IMPLEMENTADOS:

- info      : Muestra la informacion del superbloque.

- bytemaps  : Muestra el bytemap de inodos y los 25 primeros elementos del bytemap de bloques.

- dir       : Lista los ficheros, tamaño, inodo y bloques.

- rename    : Renombra un fichero existente.

- imprimir  : Muestra el contenido de un fichero (1 o varios bloques).

- remove    : Elimina un fichero liberando inodo y bloques.

- copy      : Copia un fichero a uno nuevo (1 o varios bloques).

- salir     : Guarda los cambios en particion.bin y sale.
