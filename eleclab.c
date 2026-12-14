#include <stdio.h>
#include <string.h>

// maximo de registros, somos generosos.
#define MAX 200

// estructura para componentes. orden: codigo, categoria, nombre, valor, tolerancia, potencia, stock.
typedef struct {
    char codigo[20], categoria[30], nombre[50];
    float valor_nom, tolerancia, potencia_max;
    int stock;
} Componente;

// Estructura de una medida, en el mismo orden que medidas.txt.
typedef struct {
    int id_medida;
    char codigo_comp[20];
    float tiempo_s, tension_V, corriente_A;
    char circuito[40];
} Medida;

// Declaracion de las funciones que usa el programa.
int cargarComponentes(Componente c[MAX]);
int cargarMedidas(Medida m[MAX]);
int buscarPorCodigo(Componente c[MAX], int n, char codigo[]);
void listarTablas(Componente c[MAX], int nc, Medida m[MAX], int nm);
void auditarComponente(Componente c[MAX], int nc, Medida m[MAX], int nm);
int altaMedida(Componente c[MAX], int nc, Medida m[MAX], int nm);
void ordenarComponentes(Componente c[MAX], int n);
void menu(Componente c[MAX], int nc, Medida m[MAX], int *nm);
void theveninCircuito(Componente c[MAX], int nc);

// lee los componentes del archivo y devuelve cuantos registros cargo.
int cargarComponentes(Componente c[MAX])
{
    // variables para el archivo, el registro temporal y la cantidad cargada.
    FILE *f;
    Componente r;
    int n;

    f = fopen("componentes.txt", "r");
    if (f == NULL) {
        printf("componentex estsa en el directorio?\n");
        return 0;
    }
    n = 0;
    while (n < MAX && fscanf(f, "%19s %29s %49s %f %f %f %d", r.codigo,
           r.categoria, r.nombre, &r.valor_nom, &r.tolerancia,
           &r.potencia_max, &r.stock) == 7) c[n++] = r;
    fclose(f);
    return n;
}
// lee las medidas del archivo y devuelve cuantos registros cargo
int cargarMedidas(Medida m[MAX])
{
    // variables para el archivo, el registro temporal y la cantidad cargada
    FILE *f;
    Medida r;
    int n;

    f = fopen("medidas.txt", "r");
    if (f == NULL) {
        printf("No se pudo abrir medidas.txt\n");
        return 0;
    }
    n = 0;
    while (n < MAX && fscanf(f, "%d %19s %f %f %f %39s", &r.id_medida,
           r.codigo_comp, &r.tiempo_s, &r.tension_V, &r.corriente_A,
           r.circuito) == 6) m[n++] = r;
    fclose(f);
    return n;
}

// Recorre los componentes y devuelve la posicion del codigo buscado.
// Devuelve -1 cuando el codigo no aparece en la tabla.
int buscarPorCodigo(Componente c[MAX], int n, char codigo[])
{
    // Contador para revisar cada componente.
    int i;

    for (i = 0; i < n; i++)
        if (strcmp(c[i].codigo, codigo) == 0) return i;
    return -1;
}


// Muestra los datos de las dos tablas en la consola.
void listarTablas(Componente c[MAX], int nc, Medida m[MAX], int nm)
{
    // Contador para recorrer componentes y medidas.
    int i;

    printf("\nComponentes\n%8s %15s %20s %10s %10s %5s\n",
           "Codigo", "Categoria", "Nombre", "Valor", "Potencia", "Stock");
    for (i = 0; i < nc; i++)
        printf("%8s %15s %20s %10.2f %10.2f %5d\n", c[i].codigo,
               c[i].categoria, c[i].nombre, c[i].valor_nom,
               c[i].potencia_max, c[i].stock);
    printf("\nMedidas\n%5s %8s %10s %10s %10s %15s\n",
           "ID", "Codigo", "Tiempo", "Tension", "Corriente", "Circuito");
    for (i = 0; i < nm; i++)
        printf("%5d %8s %10.0f %10.0f %#10.3g %15s\n", m[i].id_medida,
               m[i].codigo_comp, m[i].tiempo_s, m[i].tension_V,
               m[i].corriente_A, m[i].circuito);
}

// relacion medida/componente, calcula su potencia y guarda un informe en un txt.
void auditarComponente(Componente c[MAX], int nc, Medida m[MAX], int nm)
{
    // variables para los id, el informe, los contadores y la potencia
    char codigo[20], nombre[40];
    int i, comp, seguras, sobrecargas;
    float potencia;
    FILE *f;

    printf("Codigo: ");
    scanf("%19s", codigo);
    comp = buscarPorCodigo(c, nc, codigo);
    if (comp < 0) printf("no existe ese componente en el registro\n");
    else {
        sprintf(nombre, "Informe_%s.txt", codigo);
        f = fopen(nombre, "w");
        if (f == NULL) printf("ups, no se creó el informe.\n");
        else {
            seguras = 0;
            sobrecargas = 0;
            fprintf(f, "informe de %s (%s)\n", codigo, c[comp].nombre);
            for (i = 0; i < nm; i++) {
                if (strcmp(m[i].codigo_comp, codigo) == 0) {
                    potencia = m[i].tension_V * m[i].corriente_A;
                    if (potencia > c[comp].potencia_max) {
                        sobrecargas++;
                        printf("alerta: medida %d, %.2f W\n", //avisar cuando haya una sobrecarga... 
                               m[i].id_medida, potencia);
                        fprintf(f, "%d %.2f W sobrecarga\n",
                                m[i].id_medida, potencia);
                    } else {
                        seguras++;
                        fprintf(f, "%d %.2f W segura\n", m[i].id_medida, potencia);
                    }
                }
            }
            fprintf(f, "seguras: %d\nsobrecargas: %d\n", seguras, sobrecargas);
            fclose(f);
            printf("Informe: hay %d medidas seguras y %d sobrecargas\n",
                   seguras, sobrecargas);
        }
    }
}

// Pide los datos de una medida y la guarda en el archivo.
int altaMedida(Componente c[MAX], int nc, Medida m[MAX], int nm)
{
    // Variables para la medida, el archivo y las busquedas.
    Medida r;
    FILE *f;
    int i, comp, ultimo, tiempo, tension;

    if (nm >= MAX) {
        printf("No caben mas medidas\n");
        return nm;
    }

    // Comprueba que el componente exista.
    r.id_medida = 1;
    for (i = 0; i < nm; i++)
        if (m[i].id_medida >= r.id_medida)
            r.id_medida = m[i].id_medida + 1;
    printf("Codigo del componente: ");
    scanf("%19s", r.codigo_comp);
    comp = buscarPorCodigo(c, nc, r.codigo_comp);
    if (comp < 0) {
        printf("El componente no existe\n");
        return nm;
    }

    printf("ID asignado: %d\n", r.id_medida);
    printf("Tiempo (s, entero): ");
    scanf("%d", &tiempo);
    r.tiempo_s = tiempo;
    printf("Tension (V, entera): ");
    scanf("%d", &tension);
    r.tension_V = tension;
    printf("Corriente (A): ");
    scanf("%f", &r.corriente_A);
    if (r.tiempo_s < 0 || r.tension_V < 0 || r.corriente_A < 0) {
        printf("algun valor es negativo? en serio?\n");
        return nm;
    }

    printf("nombre del circuito (ej. Banco_DC): ");
    scanf("%39s", r.circuito);
    f = fopen("medidas.txt", "a+");
    if (f == NULL) {
        printf("no se abrió medidas.txt\n");
        return nm;
    }
    fseek(f, 0, SEEK_END);
    if (ftell(f) > 0) {
        fseek(f, -1, SEEK_END);
        ultimo = fgetc(f);
        if (ultimo != '\n') fputc('\n', f);
    }
    fseek(f, 0, SEEK_END);
    fprintf(f, "%d %s %d %d %#.3g %s\n", r.id_medida, r.codigo_comp,
            tiempo, tension, r.corriente_A, r.circuito);
    fclose(f);
    m[nm] = r;
    printf("Medida guardada\n");
    return nm + 1;
}

// ordena una copia de los componentes por stock usando el metodo burbuja.
void ordenarComponentes(Componente c[MAX], int n)
{
    // variables para luego de recorrer la copia, mostrarla ordenada
    Componente copia[MAX];
    Componente temp;
    int i, j;

    for (i = 0; i < n; i++) copia[i] = c[i];
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (copia[j].stock < copia[j + 1].stock) {
                temp = copia[j]; copia[j] = copia[j + 1]; copia[j + 1] = temp;
            }
    printf("\ncomponentes por stock\n");
    for (i = 0; i < n; i++)
        printf("%s %s %d\n", copia[i].codigo, copia[i].nombre,
               copia[i].stock);
}

// usa la primera resistencia como R1 y las siguientes para formar R2.
// calcula Vth, Rth e In con los valores equivalentes.
void theveninCircuito(Componente c[MAX], int nc)
{
    float Vs, R1, R2, Vth, Rth, In, inv;
    int indices[MAX], nres, n, tipo, i;

    // Guarda las posiciones de las resistencias validas.
    nres = 0;
    for (i = 0; i < nc; i++) {
        if (strcmp(c[i].categoria, "Resistencia") == 0 &&
            c[i].valor_nom > 0) {
            indices[nres] = i;
            nres++;
        }
    }
    if (nres < 2) {
        printf("se necesitan dos resistencias validas\n");
        return;
    }

    // Pide la fuente y muestra las opciones que se pueden usar.
    do {
        printf("tension en V: ");
        scanf("%f", &Vs);
        if (Vs < 0) printf("la tension no puede ser negativa xD\n");
    } while (Vs < 0);

    printf("\nrresistencias disponibles:\n");
    for (i = 0; i < nres; i++)
        printf("%d %s %s %.2f ohm\n", i + 1, c[indices[i]].codigo,
               c[indices[i]].nombre, c[indices[i]].valor_nom);

    do {
        printf("cuantas resistencias (1-%d): ", nres);
        scanf("%d", &n);
    } while (n < 1 || n > nres);
    if (n < 2) {
        printf("se necesitan al menos dos resistencias\n");
        return;
    }

    // elegir si las resistencias van en serie (tipo1) o paralelo (tipo2)
    do {
        printf("conexion de resistencias (1 serie, 2 paralelo): ");
        scanf("%d", &tipo);
    } while (tipo != 1 && tipo != 2);

    // aritmetica entre R1 y R2 equivalente.
    R1 = c[indices[0]].valor_nom;
    R2 = 0;
    if (tipo == 1) {
        for (i = 1; i < n; i++)
            R2 += c[indices[i]].valor_nom;
    } else {
        inv = 0;
        for (i = 1; i < n; i++)
            inv += 1 / c[indices[i]].valor_nom;
        R2 = 1 / inv;
    }

    //formulas de Thevenin y Norton.
    Vth = Vs * R2 / (R1 + R2);
    Rth = R1 * R2 / (R1 + R2);
    In = Vth / Rth;

    printf("\n\nthevenin y norton del circuito con %d resistencias\n", n);
    printf("R1 = %s (%.2f ohm), total equivalente = %.2f ohm\n",
           c[indices[0]].codigo, R1, R2);
    printf("Vth = %.4f V\nRth = %.4f ohm\nIn = %.4f A\n",
           Vth, Rth, In);
}

// repite el menu y ejecuta la opcion seleccionada.
void menu(Componente c[MAX], int nc, Medida m[MAX], int *nm)
{
    // menu y variable para nnumero de la opcion seleccionada.
    int op;

    do {
        printf("\nElecTROLAb - Menu principal\n");
        printf("\n1 Listar\n2 Auditar\n3 Alta medida\n4 Ordenar stock\n5 Thevenin\n0 Salir\n\nOpcion: ");
        scanf("%d", &op);
        if (op == 1) listarTablas(c, nc, m, *nm);
        else if (op == 2) auditarComponente(c, nc, m, *nm);
        else if (op == 3) *nm = altaMedida(c, nc, m, *nm);
        else if (op == 4) ordenarComponentes(c, nc);
        else if (op == 5) theveninCircuito(c, nc);
        else if (op != 0) printf("Opcion no valida\n");
    } while (op != 0);
}

// cargar tablas y menu principa
int main(void)
{
    // Arreglos para las tablas y cantidades de registros cargados.
    Componente componentes[MAX];
    Medida medidas[MAX];
    int nc, nm;

    // lee los registros y carga el menu principal
    nc = cargarComponentes(componentes);
    nm = cargarMedidas(medidas);

    menu(componentes, nc, medidas, &nm);
    return 0;
}