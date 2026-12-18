#include<stdio.h>
#include<string.h>
#include<ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombreantiguo, char *nombrenuevo);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre);
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, 
            EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre,  FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);


int main(){
    char comando[LONGITUD_COMANDO];
    char orden[LONGITUD_COMANDO];
    char argumento1[LONGITUD_COMANDO];
    char argumento2[LONGITUD_COMANDO];
    
    int i,j;
    unsigned long int m;
    EXT_SIMPLE_SUPERBLOCK ext_superblock; //estadisticas generales
    EXT_BYTE_MAPS ext_bytemaps; //lista de libres
    EXT_BLQ_INODOS ext_blq_inodos; //lista inodos
    EXT_ENTRADA_DIR directorio[MAX_FICHEROS]; //nombrar files
    EXT_DATOS memdatos[MAX_BLOQUES_DATOS]; //memdatos empieza en el bloque 4
    EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
    int entradadir;
    int grabardatos;
    FILE *fent;
    

    // Lectura del fichero completo de una sola vez
    //...
    fent = fopen("particion.bin","r+b");
    fread(&datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);    
    
    memcpy(&ext_superblock,(EXT_SIMPLE_SUPERBLOCK *)&datosfich[0], SIZE_BLOQUE); 
    memcpy(&ext_bytemaps,(EXT_BLQ_INODOS *)&datosfich[1], SIZE_BLOQUE);
    memcpy(&ext_blq_inodos,(EXT_BLQ_INODOS *)&datosfich[2], SIZE_BLOQUE);
    memcpy(&directorio,(EXT_ENTRADA_DIR *)&datosfich[3], sizeof(directorio));
    memcpy(&memdatos,(EXT_DATOS *)&datosfich[4],MAX_BLOQUES_DATOS*SIZE_BLOQUE);
    
    // Bucle de tratamiento de comandos
    for (;;){
        do {
            printf (">> ");
            fflush(stdin);
            fgets(comando, LONGITUD_COMANDO, stdin);
        } while (ComprobarComando(comando,orden,argumento1,argumento2) !=0);


        if (strcmp(orden,"info")==0) {
            LeeSuperBloque(&ext_superblock);
            continue;
        }

        if (strcmp(orden,"bytemaps")==0) {
            Printbytemaps(&ext_bytemaps);
            continue;
        }

        if (strcmp(orden,"dir")==0) {
            Directorio(directorio,&ext_blq_inodos);
            continue;
        }

        if (strcmp(orden,"rename")==0) {
            Renombrar(directorio,&ext_blq_inodos, argumento1, argumento2);
            Grabarinodosydirectorio(directorio,&ext_blq_inodos,fent);
            GrabarByteMaps(&ext_bytemaps,fent);
            GrabarSuperBloque(&ext_superblock,fent);
            grabardatos = 1;
            continue;
        }

        if (strcmp(orden,"imprimir")==0) {
            Imprimir(directorio, &ext_blq_inodos, memdatos, argumento1);
            continue;
        }

        if (strcmp(orden,"remove")==0) {
            Borrar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, argumento1, fent);
            Grabarinodosydirectorio(directorio,&ext_blq_inodos,fent);
            GrabarByteMaps(&ext_bytemaps,fent);
            GrabarSuperBloque(&ext_superblock,fent);
            grabardatos = 1;
            continue;
        }

        if (strcmp(orden,"copy")==0) {
            Copiar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, memdatos, argumento1, argumento2, fent);
            Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent);
            GrabarByteMaps(&ext_bytemaps, fent);
            GrabarSuperBloque(&ext_superblock, fent);
            grabardatos = 1;
            continue;
        }

        if (grabardatos)
            GrabarDatos(memdatos,fent);
            grabardatos = 0;

        //Si el comando es salir se habrán escrito todos los metadatos
        //faltan los datos y cerrar
        if (strcmp(orden,"salir")==0){
            GrabarDatos(memdatos,fent);
            fclose(fent);
            return 0;
        }
    }
}

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps){
    int i;

    printf("Bloques [0-25]: ");
    for (i = 0; i < 25; i++) {
        printf("%d ", ext_bytemaps->bmap_bloques[i]);
    }
    printf("\n");

    printf("Inodos: ");
    for (i = 0; i < MAX_INODOS; i++) {
        printf("%d ", ext_bytemaps->bmap_inodos[i]);
    }
    printf("\n");
}

int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2){//Devuelve 0 si todo es válido o 1 si hay que volver a pedir el comando.
    // Limpiamos las variables de ejecuciones anteriores
    strcpy(orden, "");
    strcpy(argumento1, "");
    strcpy(argumento2, "");

    // Extraemos la primera palabra (la orden) eliminando espacios y el '\n' final
    char *token = strtok(strcomando, " \n\r\t");
    if (token == NULL) {
        return 1; // El usuario solo pulsó Enter
    }
    strcpy(orden, token);

    // Extraemos argumento1 y argumento2 si existen
    token = strtok(NULL, " \n\r\t");
    if (token != NULL) {
        strcpy(argumento1, token);
        token = strtok(NULL, " \n\r\t");
        if (token != NULL) {
            strcpy(argumento2, token);
        }
    }

    // Validamos comandos sin argumentos
    if (strcmp(orden, "info") == 0 || strcmp(orden, "bytemaps") == 0 || 
        strcmp(orden, "dir") == 0 || strcmp(orden, "salir") == 0) {
        return 0;
    }
    // Validamos comandos con 1 argumento
    else if (strcmp(orden, "imprimir") == 0 || strcmp(orden, "remove") == 0) {
        if (strlen(argumento1) == 0) {
            printf("ERROR: Faltan argumentos para %s\n", orden);
            return 1;
        }
        return 0;
    }
    // Validamos comandos con 2 argumentos
    else if (strcmp(orden, "rename") == 0 || strcmp(orden, "copy") == 0) {
        if (strlen(argumento1) == 0 || strlen(argumento2) == 0) {
            printf("ERROR: Faltan argumentos para %s\n", orden);
            return 1;
        }
        return 0;
    }
    // Si no coincide con ninguno, mostramos el mensaje exacto del enunciado
    else {
        printf("ERROR: Comando ilegal [bytemaps, copy, dir, info, imprimir, rename, remove, salir]\n");
        return 1;
    }
}

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup){
    printf("Bloque %d Bytes\n", psup->s_block_size);
    printf("Inodos particion = %d\n", psup->s_inodes_count);
    printf("Inodos libres = %d\n", psup->s_free_inodes_count);
    printf("Bloques particion = %d\n", psup->s_blocks_count);
    printf("Bloques libres = %d\n", psup->s_free_blocks_count);
    printf("Primer bloque de datos = %d\n", PRIM_BLOQUE_DATOS); 
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre){
    for(int i = 0; i < MAX_FICHEROS; i++){
        if((directorio[i].dir_inodo != NULL_INODO) &&
            (strcmp(directorio[i].dir_nfich, nombre) == 0)){
            return i;
        }
    }

    return -1;//fichero no existe
}

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos){
    int no_inodo;

    // Empezamos en i = 1 para saltar "." (directorio raíz)
    for (int i = 1; i < MAX_FICHEROS; i++) {
        if(directorio[i].dir_inodo != NULL_INODO){
            no_inodo = directorio[i].dir_inodo;

            printf("%s\ttamaño: %u\tinodo: %u\tbloques: ",
                directorio[i].dir_nfich,
                inodos->blq_inodos[no_inodo].size_fichero,
                no_inodo);

            for(int j = 0; j < MAX_NUMS_BLOQUE_INODO; j++){
                int bloque = inodos->blq_inodos[no_inodo].i_nbloque[j];
                if(bloque != NULL_BLOQUE){
                    printf("%d ", bloque);
                }
            }
            printf("\n");
        }
    }
}

int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombreantiguo, char *nombrenuevo){
    int pos_antiguo, pos_nuevo;

    pos_antiguo = BuscaFich(directorio, inodos, nombreantiguo);
    if (pos_antiguo == -1) {
        printf("ERROR: Fichero %s no encontrado\n", nombreantiguo);
        return -1;
    }

    pos_nuevo = BuscaFich(directorio, inodos, nombrenuevo);
    if (pos_nuevo != -1) {
        printf("ERROR: El fichero %s ya existe\n", nombrenuevo);
        return -1;
    }

    strcpy(directorio[pos_antiguo].dir_nfich, nombrenuevo);
    return 0;
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre){
    int no_fichero = BuscaFich(directorio, inodos, nombre);
    int no_bloque;

    //revisar existencia
    if(no_fichero == -1){
        printf("ERROR: Fichero %s no encontrado.\n", nombre);
        return -1;
    }

    int no_inodo = directorio[no_fichero].dir_inodo;
    int tam_fichero = inodos->blq_inodos[no_inodo].size_fichero;

    //recorrer bloques 
    for(int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++){
        no_bloque = inodos->blq_inodos[no_inodo].i_nbloque[i];

        if(no_bloque != NULL_BLOQUE){
            for (int j = 0; j < SIZE_BLOQUE; j++) {
                //memdatos empieza en el bloque 4, por eso restamos PRIM_BLOQUE_DATOS
                putchar(memdatos[no_bloque - PRIM_BLOQUE_DATOS].dato[j]); //impreme solo un caracter 
            }
        }
    }
    printf("\n");
    return 0;
}

int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre,  FILE *fich){
    int no_fichero = BuscaFich(directorio, inodos, nombre);
    int no_bloque;

    //revisar existencia 
    if(no_fichero == -1){
        printf("ERROR: Fichero %s no encontrado.\n", nombre);
        return -1;
    }

    int no_inodo = directorio[no_fichero].dir_inodo;

    //eliminar inodo.
    inodos[no_inodo].blq_inodos->size_fichero = 0;
    ext_superblock->s_free_inodes_count ++;
    directorio[no_fichero].dir_inodo = NULL_INODO;
    ext_bytemaps->bmap_inodos[no_inodo] = 0;

    //eliminar bloques
    for(int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++){
        no_bloque = inodos->blq_inodos[no_inodo].i_nbloque[i];
        if(no_bloque != NULL_BLOQUE){
            ext_bytemaps->bmap_bloques[no_bloque] = 0; //de bytemaps
            ext_superblock->s_free_blocks_count ++; //de superbloque
        }
        inodos->blq_inodos[no_inodo].i_nbloque[i] = NULL_BLOQUE; //de inodo.blq[]
    }

    return 0;
}

int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich){
    int no_dir_org = BuscaFich(directorio, inodos, nombreorigen);
    int no_dir_nvo = BuscaFich(directorio, inodos, nombredestino);
    int no_inodo_org, no_bloques, no_inodo_nvo, blq_org, blq_nvo;

    //revisar argumentos
    if(no_dir_org == -1){
        printf("ERROR: Fichero %s no encontrado.\n", nombreorigen);
        return -1;
    } else if(no_dir_nvo != -1){
        printf("ERROR: Fichero %s ya existe.\n", nombredestino);
        return -1;
    }

    //revisare espacio libre
    if(ext_superblock->s_free_inodes_count < 1){
        printf("ERROR: No queda espacio en el dispositivo.\n");
        return -1;
    }

    no_inodo_org = directorio[no_dir_org].dir_inodo;
    no_bloques = 0;
    for (int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++){
        if(inodos->blq_inodos[no_inodo_org].i_nbloque[i] != NULL_BLOQUE){
            no_bloques ++;
        }
    } 

    if(no_bloques > ext_superblock->s_free_blocks_count){
        printf("ERROR: No queda espacio en el dispositivo.\n");
        return -1;
    }

    //editar superbloque
    ext_superblock->s_free_blocks_count -= no_bloques;
    ext_superblock->s_free_inodes_count --;

    //limpiar inodo
    for(int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++){
        inodos->blq_inodos[no_inodo_nvo].i_nbloque[i] = NULL_INODO;
    }

    //editar bytemaps
    for(int i = 0; i < MAX_INODOS; i++){
        if(ext_bytemaps->bmap_inodos[i] == 0){
            no_inodo_nvo = i;
            ext_bytemaps->bmap_inodos[no_inodo_nvo] = 1;
            break;
        }
    }
    for(int i = 0; i < no_bloques; i++){
        for(int j = PRIM_BLOQUE_DATOS; j < MAX_BLOQUES_DATOS; j++){
            if(ext_bytemaps->bmap_bloques[j] == 0){
                inodos->blq_inodos[no_inodo_nvo].i_nbloque[i] = j;
                ext_bytemaps->bmap_bloques[j] = 1;
                break;
            }
        }
    }

    //editar inodo
    inodos->blq_inodos[no_inodo_nvo].size_fichero = inodos->blq_inodos[no_inodo_org].size_fichero;

    //añadir a dir 
    for(int i = 0; i < MAX_FICHEROS; i++){
        if(directorio[i].dir_inodo == NULL_INODO){
            strcpy(directorio[i].dir_nfich, nombredestino);
            directorio[i].dir_inodo = no_inodo_nvo;
            break;
        }
    }
    
    //copiar bloques 
    for(int i = 0; i < no_bloques; i++){
        blq_org = inodos->blq_inodos[no_inodo_org].i_nbloque[i];
        blq_nvo = inodos->blq_inodos[no_inodo_nvo].i_nbloque[i];

        memdatos[blq_nvo - PRIM_BLOQUE_DATOS] = memdatos[blq_org - PRIM_BLOQUE_DATOS];
    }

    return 0;
}

void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich){
    //bloque 2: lista de inodos (512B)
    fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET);
    fwrite(inodos, SIZE_BLOQUE, 1, fich);

    //bloque 3: directorio (400B = MAX_FICHEROSxsizeof(EXT_ENTRADA_DIR))
    fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET);
    fwrite(directorio, sizeof(EXT_ENTRADA_DIR), MAX_FICHEROS, fich);
}

void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich){
    //bloque 1 (512B)
    fseek(fich, 1 * SIZE_BLOQUE, SEEK_SET);
    fwrite(ext_bytemaps, SIZE_BLOQUE, 1, fich);
}

void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich){
    //bloque 0 (512B)
    fseek(fich, 0 * SIZE_BLOQUE, SEEK_SET);
    fwrite(ext_superblock, SIZE_BLOQUE, 1, fich);
}

void GrabarDatos(EXT_DATOS *memdatos, FILE *fich){
    //bloques 4 al 99 (96blq x 512B)
    fseek(fich, PRIM_BLOQUE_DATOS * SIZE_BLOQUE, SEEK_SET);
    fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich);
}