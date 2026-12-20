#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombreantiguo, char *nombrenuevo);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre);
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre, FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino, FILE *fich);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

int main() {
	char comando[LONGITUD_COMANDO];
	char orden[LONGITUD_COMANDO];
	char argumento1[LONGITUD_COMANDO];
	char argumento2[LONGITUD_COMANDO];

	EXT_SIMPLE_SUPERBLOCK ext_superblock;
	EXT_BYTE_MAPS ext_bytemaps;
	EXT_BLQ_INODOS ext_blq_inodos;
	EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
	EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
	EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
	int salir = 0;
	FILE *fent;

	fent = fopen("particion.bin", "r+b");
	fread(datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);

	memcpy(&ext_superblock, &datosfich[0], SIZE_BLOQUE);
	memcpy(&ext_bytemaps, &datosfich[1], SIZE_BLOQUE);
	memcpy(&ext_blq_inodos, &datosfich[2], SIZE_BLOQUE);
	memcpy(directorio, &datosfich[3], sizeof(directorio));
	memcpy(memdatos, &datosfich[4], MAX_BLOQUES_DATOS * SIZE_BLOQUE);

	while (salir == 0) {
		do {
			printf(">> ");
			fgets(comando, LONGITUD_COMANDO, stdin);
		} while (ComprobarComando(comando, orden, argumento1, argumento2) != 0);

		if (strcmp(orden, "info") == 0) {
			LeeSuperBloque(&ext_superblock);
		} else if (strcmp(orden, "bytemaps") == 0) {
			Printbytemaps(&ext_bytemaps);
		} else if (strcmp(orden, "imprimir") == 0) {
			Imprimir(directorio, &ext_blq_inodos, memdatos, argumento1);
		} else if (strcmp(orden, "salir") == 0) {
			GrabarDatos(memdatos, fent);
			fclose(fent);
			salir = 1;
		}
	}
	return 0;
}

int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2) {
	int error = 1;
	orden[0] = '\0';
	argumento1[0] = '\0';
	argumento2[0] = '\0';

	if (sscanf(strcomando, "%s %s %s", orden, argumento1, argumento2) > 0) {
		if (strcmp(orden, "info") == 0 || strcmp(orden, "bytemaps") == 0 || strcmp(orden, "dir") == 0 || strcmp(orden, "rename") == 0) {
			error = 0;
		} else if (strcmp(orden, "imprimir") == 0 || strcmp(orden, "remove") == 0 || strcmp(orden, "copy") == 0 || strcmp(orden, "salir") == 0) {
			error = 0;
		} else {
			printf("ERROR: Comando ilegal [bytemaps, copy, dir, info, imprimir, rename, remove, salir]\n");
		}
	}
	return error;
}

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup) {
	printf("Bloque %u Bytes\n", psup->s_block_size);
	printf("inodos particion = %u\n", psup->s_inodes_count);
	printf("inodos libres = %u\n", psup->s_free_inodes_count);
	printf("Bloques particion = %u\n", psup->s_blocks_count);
	printf("Bloques libres = %u\n", psup->s_free_blocks_count);
	printf("Primer bloque de datos = %u\n", psup->s_first_data_block);
}

//Estado inodos/bloques
void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps) {
	
    int i;
    printf("Inodos : ");
	
	//Recorre e imprime estado inodos
    for (i = 0; i < MAX_INODOS; i++) {
        printf("%u ", ext_bytemaps->bmap_inodos[i]);
    }
	
	printf("\n");
    printf("Bloques [0-25] : ");
	printf("\n");
	
	//Recorre 25 bloques de particion
    for (i = 0; i < 25; i++) {
        printf("%u ", ext_bytemaps->bmap_bloques[i]);
    }
    printf("\n");
	
}



// Guarda inodos/directorio en la particion
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich) {

    // Posiciona cursor en bloque inodos
    fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET);

    // Escribe el bloque
    fwrite(inodos, SIZE_BLOQUE, 1, fich);

    // Posiciona cursor en bloque directorio
    fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET);

    // Escribe todas sus entradas
    fwrite(directorio, sizeof(EXT_ENTRADA_DIR), MAX_FICHEROS, fich);
	
}

void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich) {
	fseek(fich, 0, SEEK_SET);
	fwrite(ext_superblock, SIZE_BLOQUE, 1, fich);
}

void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich) {
	fseek(fich, SIZE_BLOQUE, SEEK_SET);
	fwrite(ext_bytemaps, SIZE_BLOQUE, 1, fich);
}

void GrabarDatos(EXT_DATOS *memdatos, FILE *fich) {
	fseek(fich, 4 * SIZE_BLOQUE, SEEK_SET);
	fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich);
}


// Busqueda de ficheros en el directorio
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre) {
    
	//Fichero no encontrado
    int posicionFich = -1;
	
	//Bucle principal
    for (int i = 1; i < MAX_FICHEROS && posicion == -1; i++) {

       //Si se encuentra fichero posicionFich = i 
	   if (directorio[i].dir_inodo != NULL_INODO && strcmp(directorio[i].dir_nfich, nombre) == 0) {
            posicionFich = i;
        }
    }

    return posicionFich;
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre) {
	int pos;
	int i, j;
	int inodo;
	int bloque;
	int tam;
	int impresos = 0;
	int error = 0;

	pos = BuscaFich(directorio, inodos, nombre);
	if (pos < 1) {
		printf("ERROR: Fichero %s no encontrado\n", nombre);
		error = 1;
	} else {
		inodo = directorio[pos].dir_inodo;
		tam = inodos->blq_inodos[inodo].size_fichero;

		for (i = 0; i < MAX_NUMS_BLOQUE_INODO && impresos < tam; i++) {
			bloque = inodos->blq_inodos[inodo].i_nbloque[i];
			if (bloque != NULL_BLOQUE && bloque >= PRIM_BLOQUE_DATOS) {
				for (j = 0; j < SIZE_BLOQUE && impresos < tam; j++) {
					printf("%c", memdatos[bloque - PRIM_BLOQUE_DATOS].dato[j]);
					impresos++;
				}
			}
		}
		printf("\n");
	}
	return error;
}
