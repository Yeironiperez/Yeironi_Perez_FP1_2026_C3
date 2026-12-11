#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ============ COLORES TUI ============
#define RESET "\033[0m"
#define CYAN "\033[36m"
#define VERDE "\033[32m"
#define ROJO "\033[31m"
#define AMARILLO "\033[33m"
#define AZUL "\033[34m"

void limpiar() { system("cls || clear"); }
void pausa() { printf("\nPresiona ENTER para continuar..."); getchar(); getchar(); }
void titulo(const char *t) {
    printf(CYAN "\n+========================================+\n");
    printf("  %s\n", t);
    printf("+========================================+\n" RESET);
}

// ============ ESTRUCTURAS ============
typedef struct { int id; char titulo[100]; char autor[100]; int anio; int disponible; } Libro;
typedef struct { int id; char nombre[100]; char matricula[20]; char carrera[50]; } Estudiante;
typedef struct { int id; char nombre[100]; char cargo[50]; char turno[20]; } Empleado;
typedef struct { int id; int id_libro; int id_estudiante; char fecha_prestamo[20]; char fecha_devolucion[20]; int devuelto; } Prestamo;

// ============ LISTAS DINAMICAS ============
typedef struct { Libro *d; int cant; int cap; } ListaLibros;
typedef struct { Estudiante *d; int cant; int cap; } ListaEst;
typedef struct { Empleado *d; int cant; int cap; } ListaEmp;
typedef struct { Prestamo *d; int cant; int cap; } ListaPrest;

ListaLibros libros = {NULL,0,0};
ListaEst ests = {NULL,0,0};
ListaEmp emps = {NULL,0,0};
ListaPrest prests = {NULL,0,0};

// Inicializar / crecer con realloc - MEMORIA DINAMICA
void *crecer(void *ptr, int *cap, int tam) {
    if (*cap == 0) { *cap = 10; return malloc(tam * (*cap)); }
    *cap *= 2; return realloc(ptr, tam * (*cap));
}
void agregar_libro(Libro l) {
    if (libros.cant >= libros.cap) libros.d = crecer(libros.d, &libros.cap, sizeof(Libro));
    libros.d[libros.cant++] = l;
}
void agregar_est(Estudiante e) {
    if (ests.cant >= ests.cap) ests.d = crecer(ests.d, &ests.cap, sizeof(Estudiante));
    ests.d[ests.cant++] = e;
}
void agregar_emp(Empleado e) {
    if (emps.cant >= emps.cap) emps.d = crecer(emps.d, &emps.cap, sizeof(Empleado));
    emps.d[emps.cant++] = e;
}
void agregar_prest(Prestamo p) {
    if (prests.cant >= prests.cap) prests.d = crecer(prests.d, &prests.cap, sizeof(Prestamo));
    prests.d[prests.cant++] = p;
}

// ============ BUSQUEDAS / VALIDACIONES ============
int buscar_libro(int id){ for(int i=0;i<libros.cant;i++) if(libros.d[i].id==id) return i; return -1; }
int buscar_est(int id){ for(int i=0;i<ests.cant;i++) if(ests.d[i].id==id) return i; return -1; }
int buscar_emp(int id){ for(int i=0;i<emps.cant;i++) if(emps.d[i].id==id) return i; return -1; }
int buscar_prest(int id){ for(int i=0;i<prests.cant;i++) if(prests.d[i].id==id) return i; return -1; }

void fecha_hoy(char *buf){
    time_t t=time(NULL); struct tm *tm=localtime(&t);
    sprintf(buf,"%04d-%02d-%02d",tm->tm_year+1900,tm->tm_mon+1,tm->tm_mday);
}
void fecha_mas_7(char *buf){
    time_t t=time(NULL)+7*24*3600; struct tm *tm=localtime(&t);
    sprintf(buf,"%04d-%02d-%02d",tm->tm_year+1900,tm->tm_mon+1,tm->tm_mday);
}

// ============ JSON - GUARDAR ============
void guardar_json(){
    FILE *f=fopen("biblioteca.json","w"); if(!f) return;
    fprintf(f,"{\n\"libros\":[");
    for(int i=0;i<libros.cant;i++){
        fprintf(f,"%s{\"id\":%d,\"titulo\":\"%s\",\"autor\":\"%s\",\"anio\":%d,\"disponible\":%d}",
        i?",":"",libros.d[i].id,libros.d[i].titulo,libros.d[i].autor,libros.d[i].anio,libros.d[i].disponible);
    }
    fprintf(f,"],\n\"estudiantes\":[");
    for(int i=0;i<ests.cant;i++){
        fprintf(f,"%s{\"id\":%d,\"nombre\":\"%s\",\"matricula\":\"%s\",\"carrera\":\"%s\"}",
        i?",":"",ests.d[i].id,ests.d[i].nombre,ests.d[i].matricula,ests.d[i].carrera);
    }
    fprintf(f,"],\n\"empleados\":[");
    for(int i=0;i<emps.cant;i++){
        fprintf(f,"%s{\"id\":%d,\"nombre\":\"%s\",\"cargo\":\"%s\",\"turno\":\"%s\"}",
        i?",":"",emps.d[i].id,emps.d[i].nombre,emps.d[i].cargo,emps.d[i].turno);
    }
    fprintf(f,"],\n\"prestamos\":[");
    for(int i=0;i<prests.cant;i++){
        fprintf(f,"%s{\"id\":%d,\"id_libro\":%d,\"id_estudiante\":%d,\"fecha_prestamo\":\"%s\",\"fecha_devolucion\":\"%s\",\"devuelto\":%d}",
        i?",":"",prests.d[i].id,prests.d[i].id_libro,prests.d[i].id_estudiante,prests.d[i].fecha_prestamo,prests.d[i].fecha_devolucion,prests.d[i].devuelto);
    }
    fprintf(f,"]\n}\n"); fclose(f);
}

// ============ JSON - CARGAR (parser simple) ============
int extraer_int(char *p, char *clave){
    char *q=strstr(p,clave); if(!q) return -1; q=strchr(q,':'); return q?atoi(q+1):-1;
}
void extraer_str(char *p, char *clave, char *dest){
    char *q=strstr(p,clave); if(!q){dest[0]=0;return;} q=strchr(q,':'); q=strchr(q,'"'); if(!q){dest[0]=0;return;} q++;
    char *e=strchr(q,'"'); int n=e-q; strncpy(dest,q,n); dest[n]=0;
}
void cargar_json(){
    FILE *f=fopen("biblioteca.json","r"); if(!f) return;
    char buf[20000]; int n=fread(buf,1,sizeof(buf)-1,f); buf[n]=0; fclose(f);
    // Libros
    char *p=buf;
    while((p=strstr(p,"\"titulo\""))!=NULL){
        Libro l; l.id=extraer_int(p-50,"\"id\""); extraer_str(p,"\"titulo\"",l.titulo); extraer_str(p,"\"autor\"",l.autor); l.anio=extraer_int(p,"\"anio\""); l.disponible=extraer_int(p,"\"disponible\""); agregar_libro(l); p+=10;
    }
    p=buf;
    while((p=strstr(p,"\"matricula\""))!=NULL){
        Estudiante e; e.id=extraer_int(p-60,"\"id\""); extraer_str(p,"\"nombre\"",e.nombre); extraer_str(p,"\"matricula\"",e.matricula); extraer_str(p,"\"carrera\"",e.carrera); agregar_est(e); p+=10;
    }
    p=buf;
    while((p=strstr(p,"\"cargo\""))!=NULL){
        Empleado e; e.id=extraer_int(p-60,"\"id\""); extraer_str(p,"\"nombre\"",e.nombre); extraer_str(p,"\"cargo\"",e.cargo); extraer_str(p,"\"turno\"",e.turno); agregar_emp(e); p+=10;
    }
    p=buf;
    while((p=strstr(p,"\"fecha_prestamo\""))!=NULL){
        Prestamo pr; pr.id=extraer_int(p-100,"\"id\""); pr.id_libro=extraer_int(p,"\"id_libro\""); pr.id_estudiante=extraer_int(p,"\"id_estudiante\""); extraer_str(p,"\"fecha_prestamo\"",pr.fecha_prestamo); extraer_str(p,"\"fecha_devolucion\"",pr.fecha_devolucion); pr.devuelto=extraer_int(p,"\"devuelto\""); agregar_prest(pr); p+=10;
    }
}

// ============ PANTALLAS TUI ============
void menu_libros(){
    while(1){
        limpiar(); titulo("PANTALLA LIBROS");
        printf("ID | Titulo | Autor | Anio | Disponible\n");
        printf("----------------------------------------\n");
        if(libros.cant==0) printf("No hay libros.\n");
        for(int i=0;i<libros.cant;i++) printf("%d | %s | %s | %d | %s\n",libros.d[i].id,libros.d[i].titulo,libros.d[i].autor,libros.d[i].anio,libros.d[i].disponible?"SI":"NO");
        printf("\n[1] Agregar  [2] Borrar  [0] Volver\nOpcion: ");
        int op; scanf("%d",&op); getchar();
        if(op==0) break;
        if(op==1){
            Libro l; printf("ID: "); scanf("%d",&l.id); getchar();
            if(buscar_libro(l.id)!=-1){ printf(ROJO "ERROR: ID duplicado\n" RESET); pausa(); continue; }
            printf("Titulo: "); fgets(l.titulo,100,stdin); l.titulo[strcspn(l.titulo,"\n")]=0;
            printf("Autor: "); fgets(l.autor,100,stdin); l.autor[strcspn(l.autor,"\n")]=0;
            printf("Anio: "); scanf("%d",&l.anio); l.disponible=1;
            agregar_libro(l); guardar_json(); printf(VERDE "Libro guardado!\n" RESET); pausa();
        }
        if(op==2){
            int id; printf("ID a borrar: "); scanf("%d",&id);
            int idx=buscar_libro(id);
            if(idx==-1){ printf(ROJO "No existe\n" RESET); }
            else if(!libros.d[idx].disponible){ printf(ROJO "VALIDACION: No se puede borrar libro prestado\n" RESET); }
            else { for(int i=idx;i<libros.cant-1;i++) libros.d[i]=libros.d[i+1]; libros.cant--; guardar_json(); printf(VERDE "Borrado\n" RESET); }
            pausa();
        }
    }
}
void menu_estudiantes(){
    while(1){
        limpiar(); titulo("PANTALLA ESTUDIANTES");
        printf("ID | Nombre | Matricula | Carrera\n");
        for(int i=0;i<ests.cant;i++) printf("%d | %s | %s | %s\n",ests.d[i].id,ests.d[i].nombre,ests.d[i].matricula,ests.d[i].carrera);
        printf("\n[1] Agregar  [0] Volver\nOpcion: "); int op; scanf("%d",&op); getchar(); if(op==0) break;
        Estudiante e; printf("ID: "); scanf("%d",&e.id); getchar();
        if(buscar_est(e.id)!=-1){ printf(ROJO "ID duplicado\n" RESET); pausa(); continue; }
        printf("Nombre: "); fgets(e.nombre,100,stdin); e.nombre[strcspn(e.nombre,"\n")]=0;
        printf("Matricula: "); fgets(e.matricula,20,stdin); e.matricula[strcspn(e.matricula,"\n")]=0;
        printf("Carrera: "); fgets(e.carrera,50,stdin); e.carrera[strcspn(e.carrera,"\n")]=0;
        agregar_est(e); guardar_json(); printf(VERDE "Estudiante guardado\n" RESET); pausa();
    }
}
void menu_empleados(){
    while(1){
        limpiar(); titulo("PANTALLA EMPLEADOS");
        printf("ID | Nombre | Cargo | Turno\n");
        for(int i=0;i<emps.cant;i++) printf("%d | %s | %s | %s\n",emps.d[i].id,emps.d[i].nombre,emps.d[i].cargo,emps.d[i].turno);
        printf("\n[1] Agregar  [0] Volver\nOpcion: "); int op; scanf("%d",&op); getchar(); if(op==0) break;
        Empleado e; printf("ID: "); scanf("%d",&e.id); getchar();
        if(buscar_emp(e.id)!=-1){ printf(ROJO "ID duplicado\n" RESET); pausa(); continue; }
        printf("Nombre: "); fgets(e.nombre,100,stdin); e.nombre[strcspn(e.nombre,"\n")]=0;
        printf("Cargo: "); fgets(e.cargo,50,stdin); e.cargo[strcspn(e.cargo,"\n")]=0;
        printf("Turno: "); fgets(e.turno,20,stdin); e.turno[strcspn(e.turno,"\n")]=0;
        agregar_emp(e); guardar_json(); printf(VERDE "Empleado guardado\n" RESET); pausa();
    }
}
void menu_prestamos(){
    while(1){
        limpiar(); titulo("PANTALLA PRESTAMOS");
        printf("ID | Libro | Estudiante | Prestamo | Devolucion | Estado\n");
        for(int i=0;i<prests.cant;i++) printf("%d | %d | %d | %s | %s | %s\n",prests.d[i].id,prests.d[i].id_libro,prests.d[i].id_estudiante,prests.d[i].fecha_prestamo,prests.d[i].fecha_devolucion,prests.d[i].devuelto?"DEVUELTO":"PRESTADO");
        printf("\n[1] Nuevo Prestamo  [2] Devolver  [0] Volver\nOpcion: "); int op; scanf("%d",&op); getchar(); if(op==0) break;
        if(op==1){
            Prestamo p; printf("ID Prestamo: "); scanf("%d",&p.id);
            if(buscar_prest(p.id)!=-1){ printf(ROJO "ID duplicado\n" RESET); pausa(); continue; }
            printf("ID Libro: "); scanf("%d",&p.id_libro);
            printf("ID Estudiante: "); scanf("%d",&p.id_estudiante);
            int il=buscar_libro(p.id_libro), ie=buscar_est(p.id_estudiante);
            if(il==-1){ printf(ROJO "VALIDACION: Libro no existe\n" RESET); pausa(); continue; }
            if(ie==-1){ printf(ROJO "VALIDACION: Estudiante no existe\n" RESET); pausa(); continue; }
            if(!libros.d[il].disponible){ printf(ROJO "VALIDACION: Libro NO disponible, ya esta prestado\n" RESET); pausa(); continue; }
            fecha_hoy(p.fecha_prestamo); fecha_mas_7(p.fecha_devolucion); p.devuelto=0;
            libros.d[il].disponible=0; agregar_prest(p); guardar_json();
            printf(VERDE "Prestamo creado! Devolver antes de %s\n" RESET, p.fecha_devolucion); pausa();
        }
        if(op==2){
            int id; printf("ID Prestamo a devolver: "); scanf("%d",&id);
            int idx=buscar_prest(id);
            if(idx==-1){ printf(ROJO "No existe\n" RESET); }
            else if(prests.d[idx].devuelto){ printf(ROJO "Ya fue devuelto\n" RESET); }
            else {
                prests.d[idx].devuelto=1;
                int il=buscar_libro(prests.d[idx].id_libro); if(il!=-1) libros.d[il].disponible=1;
                guardar_json(); printf(VERDE "Devuelto correctamente\n" RESET);
            } pausa();
        }
    }
}

int main(){
    cargar_json();
    // Datos de ejemplo si esta vacio - para probar rapido
    if(libros.cant==0){ Libro l1={1,"Don Quijote","Cervantes",1605,1}; Libro l2={2,"Cien Anos","Garcia Marquez",1967,1}; agregar_libro(l1); agregar_libro(l2); guardar_json(); }
    if(ests.cant==0){ Estudiante e={1,"Juan Perez","2024-001","Informatica"}; agregar_est(e); guardar_json(); }

    while(1){
        limpiar();
        printf(AZUL "+----------------- BIBLIOTECA -----------------+\n");
        printf("| 1. Libros                                    |\n");
        printf("| 2. Estudiantes                               |\n");
        printf("| 3. Empleados                                 |\n");
        printf("| 4. Prestamos                                 |\n");
        printf("| 5. Guardar y Salir                           |\n");
        printf("+----------------------------------------------+\n" RESET);
        printf("Elige una opcion: ");
        int op; scanf("%d",&op);
        if(op==1) menu_libros();
        else if(op==2) menu_estudiantes();
        else if(op==3) menu_empleados();
        else if(op==4) menu_prestamos();
        else if(op==5){ guardar_json(); printf(VERDE "Datos guardados en biblioteca.json. Adios!\n" RESET); break; }
    }
    // Liberar memoria dinamica
    free(libros.d); free(ests.d); free(emps.d); free(prests.d);
    return 0;
}
