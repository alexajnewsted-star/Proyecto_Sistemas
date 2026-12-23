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

//Main
int main() {

    //Almacena comando, orden y argumentos
    char comando[LONGITUD_COMANDO];
    char orden[LONGITUD_COMANDO];
    char argumento1[LONGITUD_COMANDO];
    char argumento2[LONGITUD_COMANDO];

    //Estructuras que almacenan contenido particion
    EXT_SIMPLE_SUPERBLOCK ext_superblock;
    EXT_BYTE_MAPS ext_bytemaps;
    EXT_BLQ_INODOS ext_blq_inodos;
    EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
    EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
    EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];

    int salir = 0;
    int error = 0;
    int c = 0;

    FILE *fent;




    //Abre particion en modo lectura/escritura
    fent = fopen("particion.bin", "r+b");

    //Comprueba apertura correcta fichero
    if (fent == NULL) {

        printf("ERROR: No se ha podido abrir particion.bin\n");
        error = 1;



    //Lee particion y comprueba lectura de todos sus bloques
    } else if (fread(datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent) != MAX_BLOQUES_PARTICION) {

        printf("ERROR: No se ha podido leer particion.bin\n");
        error = 1;
    }



    //Si no hay error carga bloques en memoria
    if (error == 0) {

        //Bloque 0 = superbloque
        memcpy(&ext_superblock, &datosfich[0], SIZE_BLOQUE);

        //Bloque 1 = mapas inodos/bloques
        memcpy(&ext_bytemaps, &datosfich[1], SIZE_BLOQUE);

        //Bloque 2 = inodos
        memcpy(&ext_blq_inodos, &datosfich[2], SIZE_BLOQUE);

        //Bloque 3 = directorio
        memcpy(directorio, &datosfich[3], sizeof(directorio));

        //Bloques 4-99 = datos
        memcpy(memdatos, &datosfich[4], MAX_BLOQUES_DATOS * SIZE_BLOQUE);
    }






    //Ejecuta comandos hasta salir o encontrar error
    while (salir == 0 && error == 0) {

        printf(">> ");

        //Lee comando y comprueba si ha terminado entrada o fallado lectura
        if (fgets(comando, LONGITUD_COMANDO, stdin) == NULL) {

            salir = 1;

        //Comprueba si comando supera longitud permitida
        } else if (strlen(comando) == LONGITUD_COMANDO - 1 && comando[LONGITUD_COMANDO - 2] != '\n') {

            //Lee primer caracter sobrante
            c = getchar();

            //Descarta resto caracteres hasta salto de linea o fin entrada
            while (c != '\n' && c != EOF) {
                c = getchar();
            }

            printf("ERROR: Comando demasiado largo\n");

        //Separa comando y argumentos, comprueba si orden es valida
        } else if (ComprobarComando(comando, orden, argumento1, argumento2) == 0) {



            //Muestra informacion general particion
            if (strcmp(orden, "info") == 0) {

                LeeSuperBloque(&ext_superblock);



            //Muestra estado inodos/bloques (0 libre, 1 ocupado)
            } else if (strcmp(orden, "bytemaps") == 0) {

                Printbytemaps(&ext_bytemaps);



            //Muestra listado ficheros directorio
            } else if (strcmp(orden, "dir") == 0) {

                Directorio(directorio, &ext_blq_inodos);



            //Imprime contenido fichero indicado
            } else if (strcmp(orden, "imprimir") == 0) {

                Imprimir(directorio, &ext_blq_inodos, memdatos, argumento1);



            //Renombra fichero
            } else if (strcmp(orden, "rename") == 0) {

                //Ejecuta Renombrar y comprueba si devuelve 0 (correcto)
                if (Renombrar(directorio, &ext_blq_inodos, argumento1, argumento2) == 0) {

                    //Si renombrado correcto guarda cambios en particion
                    Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent);
                }





            //Borra fichero
            } else if (strcmp(orden, "remove") == 0) {

                //Ejecuta Borrar y comprueba si devuelve 0 (correcto)
                if (Borrar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, argumento1, fent) == 0) {

                    //Si borrado correcto actualiza inodos y directorio
                    Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent);

                    //Guarda nuevo estado bloques/inodos libres
                    GrabarByteMaps(&ext_bytemaps, fent);

                    //Actualiza contadores de espacio libre
                    GrabarSuperBloque(&ext_superblock, fent);
                }



            //Copia fichero
            } else if (strcmp(orden, "copy") == 0) {

                //Ejecuta Copiar y comprueba si devuelve 0 (correcto)
                if (Copiar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, memdatos, argumento1, argumento2, fent) == 0) {

                    //Si copia correcta guarda nuevo inodo y entrada directorio
                    Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent);

                    //Actualiza estado bloques/inodos ocupados
                    GrabarByteMaps(&ext_bytemaps, fent);

                    //Actualiza contadores de espacio libre
                    GrabarSuperBloque(&ext_superblock, fent);

                    //Guarda datos fichero copiado
                    GrabarDatos(memdatos, fent);
                }



            //Fin bucle principal
            } else if (strcmp(orden, "salir") == 0) {

                salir = 1;
            }
        }
    }






    //Comprueba apertura correcta de fichero
    if (fent != NULL) {

        //Cierra fichero y comprueba si cierre es correcto
        if (fclose(fent) != 0) {

            printf("ERROR: No se ha podido cerrar particion.bin\n");
            error = 1;
        }
    }


    return error;
}

int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2) {
	int error = 1;
	orden[0] = '\0';
	argumento1[0] = '\0';
	argumento2[0] = '\0';

	// separa lo escrito en orden y hasta 2 argumentos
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

// muestra la info del superbloque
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
	//(24 + 0)
    printf("Bloques [0-24] : ");
	printf("\n");
	
	//Recorre 25 bloques de particion
    for (i = 0; i < 25; i++) {
        printf("%u ", ext_bytemaps->bmap_bloques[i]);
    }
    printf("\n");
	
}



//Guarda inodos, directorio en la particion
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich) {

    //Posiciona cursor en bloque inodos
    fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET);

    //Escribe el bloque
    fwrite(inodos, SIZE_BLOQUE, 1, fich);

    //Posiciona cursor en bloque directorio
    fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET);

    //Escribe todas sus entradas
    fwrite(directorio, sizeof(EXT_ENTRADA_DIR), MAX_FICHEROS, fich);
	
}

// bloque 0
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich) {
	fseek(fich, 0, SEEK_SET);
	fwrite(ext_superblock, SIZE_BLOQUE, 1, fich);
}

// los bytemaps van en el bloque 1
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich) {
	fseek(fich, SIZE_BLOQUE, SEEK_SET);
	fwrite(ext_bytemaps, SIZE_BLOQUE, 1, fich);
}

// datos a partir del bloque 4
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich) {
	fseek(fich, 4 * SIZE_BLOQUE, SEEK_SET);
	fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich);
}


//Busqueda de ficheros en el directorio
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre) {
    
	//Fichero no encontrado
    int posicionFich = -1;
	
	//Bucle principal
    for (int i = 1; i < MAX_FICHEROS && posicionFich == -1; i++) {

       //Si se encuentra fichero posicionFich = i (es decir guardamos su indice en la variable posicionFich)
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

		// recorre los bloques del inodo sin pasarse del tamaño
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

int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino, FILE *fich) {
	int pos_orig;
	int pos_dest;
	int inodo_orig;
	int inodo_libre = 0;
	int inodo_encontrado = 0;
	int dir_libre = 0;
	int num_bloques = 0;
	int encontrados = 0;
	int bloques_nuevos[MAX_NUMS_BLOQUE_INODO];
	int indice_nuevo = 0;
	int blq_orig;
	int blq_dest;
	int i, j;
	int error = 0;

	// miramos argumentos, largo del nombre y si existen origen y destino
	if (nombreorigen[0] == '\0' || nombredestino[0] == '\0') {
		printf("ERROR: Faltan argumentos para copy\n");
		error = 1;
	} else if (strlen(nombredestino) >= sizeof(directorio[0].dir_nfich)) {
		printf("ERROR: Nombre de fichero demasiado largo\n");
		error = 1;
	} else if (strcmp(nombredestino, ".") == 0) {
		printf("ERROR: Nombre reservado para directorio raiz\n");
		error = 1;
	} else {
		pos_orig = BuscaFich(directorio, inodos, nombreorigen);
		if (pos_orig < 1) {
			printf("ERROR: Fichero %s no encontrado\n", nombreorigen);
			error = 1;
		} else {
			pos_dest = BuscaFich(directorio, inodos, nombredestino);
			if (pos_dest >= 1) {
				printf("ERROR: El fichero %s ya existe\n", nombredestino);
				error = 1;
			}
		}
	}

	// hueco libre en directorio desde la entrada 1
	if (error == 0) {
		for (i = 1; i < MAX_FICHEROS && dir_libre == 0; i++) {
			if (directorio[i].dir_inodo == NULL_INODO) {
				dir_libre = i;
			}
		}
		if (dir_libre == 0) {
			printf("ERROR: Directorio lleno\n");
			error = 1;
		}
	}

	// primer inodo libre
	if (error == 0) {
		for (i = 0; i < MAX_INODOS && inodo_encontrado == 0; i++) {
			if (ext_bytemaps->bmap_inodos[i] == 0) {
				inodo_libre = i;
				inodo_encontrado = 1;
			}
		}
		if (inodo_encontrado == 0 || ext_superblock->s_free_inodes_count < 1) {
			printf("ERROR: No hay inodos libres\n");
			error = 1;
		}
	}

	// cuenta bloques del origen y busca si estan libres
	if (error == 0) {
		inodo_orig = directorio[pos_orig].dir_inodo;
		for (i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {
			blq_orig = inodos->blq_inodos[inodo_orig].i_nbloque[i];
			if (blq_orig != NULL_BLOQUE && blq_orig >= PRIM_BLOQUE_DATOS) {
				num_bloques++;
			}
		}
		for (j = PRIM_BLOQUE_DATOS; j < MAX_BLOQUES_PARTICION && encontrados < num_bloques; j++) {
			if (ext_bytemaps->bmap_bloques[j] == 0) {
				bloques_nuevos[encontrados] = j;
				encontrados++;
			}
		}
		if (encontrados < num_bloques || ext_superblock->s_free_blocks_count < num_bloques) {
			printf("ERROR: No hay bloques libres suficientes\n");
			error = 1;
		}
	}

	// reservamos entrada, inodo y copiamos los bloques de datos
	if (error == 0) {
		strcpy(directorio[dir_libre].dir_nfich, nombredestino);
		directorio[dir_libre].dir_inodo = inodo_libre;
		ext_bytemaps->bmap_inodos[inodo_libre] = 1;
		ext_superblock->s_free_inodes_count--;
		inodos->blq_inodos[inodo_libre].size_fichero = inodos->blq_inodos[inodo_orig].size_fichero;

		for (i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {
			inodos->blq_inodos[inodo_libre].i_nbloque[i] = NULL_BLOQUE;
		}
		for (i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {
			blq_orig = inodos->blq_inodos[inodo_orig].i_nbloque[i];
			if (blq_orig != NULL_BLOQUE && blq_orig >= PRIM_BLOQUE_DATOS) {
				blq_dest = bloques_nuevos[indice_nuevo];
				inodos->blq_inodos[inodo_libre].i_nbloque[i] = blq_dest;
				ext_bytemaps->bmap_bloques[blq_dest] = 1;
				ext_superblock->s_free_blocks_count--;
				memcpy(memdatos[blq_dest - PRIM_BLOQUE_DATOS].dato, memdatos[blq_orig - PRIM_BLOQUE_DATOS].dato, SIZE_BLOQUE);
				indice_nuevo++;
			}
		}
	}

	return error;
}





//Listado de ficheros del directorio
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos) {

    int inodo;

    //Recorre directorio (0 = raiz, se omite)
    for (int i = 1; i < MAX_FICHEROS; i++) {

        //Comprueba que posicion = directorio 
        if (directorio[i].dir_inodo != NULL_INODO) {

            //Guarda numero inodo
            inodo = directorio[i].dir_inodo;

            //Imprime nombre, tamano y numero del inodo
            printf("%s\ttamanio:%u\tinodo:%d\tbloques:",
                   directorio[i].dir_nfich,
                   inodos->blq_inodos[inodo].size_fichero,
                   inodo);

            //Recorre los 7 bloques del inodo
            for (int j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {

                //Comprueba link entre fichero e inodo
                if (inodos->blq_inodos[inodo].i_nbloque[j] != NULL_BLOQUE) {

                    //Imprime el numero del bloque ocupado
                    printf(" %u", inodos->blq_inodos[inodo].i_nbloque[j]);
                }
            }

            printf("\n");
        }
    }
}




//Renombra ficheros
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombreantiguo, char *nombrenuevo) {

    int pos;
    int error = 0;

    //Busca fichero original y guarda posicion
    pos = BuscaFich(directorio, inodos, nombreantiguo);

    //Comprueba existencia fichero original
    if (pos == -1) {

        printf("ERROR: Fichero %s no encontrado\n", nombreantiguo);
        error = -1;
    }

    //Comprueba longitud nombre (no vacio, no raiz)
    if (error == 0 && (strlen(nombrenuevo) == 0 || strlen(nombrenuevo) >= LEN_NFICH || strcmp(nombrenuevo, ".") == 0)) {

        printf("ERROR: Nombre de fichero no valido\n");
        error = -1;
    }

    //Comprueba si existe fichero con nombre nuevo
    if (error == 0 && BuscaFich(directorio, inodos, nombrenuevo) != -1) {

        printf("ERROR: El fichero %s ya existe\n", nombrenuevo);
        error = -1;
    }

    //Si no hay error sustituye nombre antiguo por nuevo
    if (error == 0) {

        strcpy(directorio[pos].dir_nfich, nombrenuevo);
    }

    return error;
}



//Borra ficheros y libera espacio
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre, FILE *fich) {

    int pos = 0; 
	int inodo = 0;
	int num_bloque = 0;
    int error = 0;

    //Busca fichero y guarda posicion
    pos = BuscaFich(directorio, inodos, nombre);

    //Comprueba existencia fichero
    if (pos == -1) {

        printf("ERROR: Fichero %s no encontrado\n", nombre);
        error = -1;
    }

    //Si no hay error procede al borrado
    if (error == 0) {

        //Guarda numero inodo
        inodo = directorio[pos].dir_inodo;

        //Recorre los 7 posibles bloques del inodo
        for (int j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {

            num_bloque = inodos->blq_inodos[inodo].i_nbloque[j];

            //Comprueba si bloque esta asignado
            if (num_bloque != NULL_BLOQUE) {

                //Marca bloque como libre
                ext_bytemaps->bmap_bloques[num_bloque] = 0;

                //Incrementa contador bloques libres
                ext_superblock->s_free_blocks_count++;

                //Elimina link entre inodo y bloque
                inodos->blq_inodos[inodo].i_nbloque[j] = NULL_BLOQUE;
            }
        }

        //Reinicia tamano fichero
        inodos->blq_inodos[inodo].size_fichero = 0;

        //Marca inodo como libre
        ext_bytemaps->bmap_inodos[inodo] = 0;

        //Incrementa contador inodos libres
        ext_superblock->s_free_inodes_count++;

        //Vacia nombre fichero
        directorio[pos].dir_nfich[0] = '\0';

        //Libera entrada directorio
        directorio[pos].dir_inodo = NULL_INODO;
    }

    return error;
}
