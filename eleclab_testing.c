#include <stdio.h>
#include <string.h>

#define MAX 200

typedef struct {
    char codigo[20], categoria[30], nombre[50];
    float valor_nom, tolerancia, potencia_max;
    int stock;
} Componente;

typedef struct {
    int id_medida;
    char codigo_comp[20], circuito[40];
    float tiempo_s, tension_V, corriente_A;
} Medida;

int cargarComponentes(Componente c[MAX]);
int cargarMedidas(Medida m[MAX]);
int buscarPorCodigo(Componente c[MAX], int n, char codigo[]);
void listarTablas(Componente c[MAX], int nc, Medida m[MAX], int nm);
void auditarComponente(Componente c[MAX], int nc, Medida m[MAX], int nm);
int altaMedida(Componente c[MAX], int nc, Medida m[MAX], int nm);
void ordenarComponentes(Componente c[MAX], int n);
void menu(Componente c[MAX], int nc, Medida m[MAX], int *nm);
double equivalenteRes(double r[MAX], int n, int tipo);                    // [NUEVO]
double leerGrupoTh(Componente c[MAX], int nc, char nombre[]);             // [NUEVO]
void theveninCircuito(Componente c[MAX], int nc);                         // [NUEVO]

int cargarComponentes(Componente c[MAX])
{
    FILE *f;
    Componente r;
    int n;

    f = fopen("componentes.txt", "r");
    if (f == NULL) return 0;
    n = 0;
    while (n < MAX && fscanf(f, "%19s %29s %49s %f %f %f %d", r.codigo,
           r.categoria, r.nombre, &r.valor_nom, &r.tolerancia,
           &r.potencia_max, &r.stock) == 7) c[n++] = r;
    fclose(f);
    return n;
}

int cargarMedidas(Medida m[MAX])
{
    FILE *f;
    Medida r;
    int n;

    f = fopen("medidas.txt", "r");
    if (f == NULL) return 0;
    n = 0;
    while (n < MAX && fscanf(f, "%d %19s %f %f %f %39s", &r.id_medida,
           r.codigo_comp, &r.tiempo_s, &r.tension_V, &r.corriente_A,
           r.circuito) == 6) m[n++] = r;
    fclose(f);
    return n;
}

int buscarPorCodigo(Componente c[MAX], int n, char codigo[])
{
    int i;

    for (i = 0; i < n; i++)
        if (strcmp(c[i].codigo, codigo) == 0) return i;
    return -1;
}

void listarTablas(Componente c[MAX], int nc, Medida m[MAX], int nm)
{
    int i;

    printf("\nComponentes\nCodigo Categoria Nombre Valor Potencia Stock\n");
    for (i = 0; i < nc; i++)
        printf("%s %s %s %.2f %.2f %d\n", c[i].codigo, c[i].categoria,
               c[i].nombre, c[i].valor_nom, c[i].potencia_max, c[i].stock);
    printf("\nMedidas\nID Codigo Tiempo Tension Corriente Circuito\n");
    for (i = 0; i < nm; i++)
        printf("%d %s %.2f %.2f %.2f %s\n", m[i].id_medida, m[i].codigo_comp,
               m[i].tiempo_s, m[i].tension_V, m[i].corriente_A, m[i].circuito);
}

void auditarComponente(Componente c[MAX], int nc, Medida m[MAX], int nm)
{
    char codigo[20], nombre[40];
    int i, comp, seguras, sobrecargas;
    float potencia;
    FILE *f;

    printf("Codigo: ");
    scanf("%19s", codigo);
    comp = buscarPorCodigo(c, nc, codigo);
    if (comp < 0) printf("No existe el componente\n");
    else {
        sprintf(nombre, "Informe_%s.txt", codigo);
        f = fopen(nombre, "w");
        if (f == NULL) printf("No se pudo crear el informe\n");
        else {
            seguras = 0;
            sobrecargas = 0;
            fprintf(f, "Informe de %s (%s)\n", codigo, c[comp].nombre);
            for (i = 0; i < nm; i++) {
                if (strcmp(m[i].codigo_comp, codigo) == 0) {
                    potencia = m[i].tension_V * m[i].corriente_A;
                    if (potencia > c[comp].potencia_max) {
                        sobrecargas++;
                        printf("Alerta: medida %d, %.2f W\n", m[i].id_medida, potencia);
                        fprintf(f, "%d %.2f W sobrecarga\n", m[i].id_medida, potencia);
                    } else {
                        seguras++;
                        fprintf(f, "%d %.2f W segura\n", m[i].id_medida, potencia);
                    }
                }
            }
            fprintf(f, "Seguras: %d\nSobrecargas: %d\n", seguras, sobrecargas);
            fclose(f);
            printf("Informe guardado: %d seguras, %d sobrecargas\n", seguras, sobrecargas);
        }
    }
}

int altaMedida(Componente c[MAX], int nc, Medida m[MAX], int nm)
{
    Medida r;
    FILE *f;
    int i, comp, repetido, ultimo;

    if (nm >= MAX) return nm;
    printf("ID y codigo del componente: ");
    scanf("%d %19s", &r.id_medida, r.codigo_comp);
    repetido = 0;
    for (i = 0; i < nm; i++)
        if (m[i].id_medida == r.id_medida) repetido = 1;
    comp = buscarPorCodigo(c, nc, r.codigo_comp);
    if (repetido || comp < 0) printf("ID repetido o componente inexistente\n");
    else {
        printf("Tiempo, tension y corriente: ");
        scanf("%f %f %f", &r.tiempo_s, &r.tension_V, &r.corriente_A);
        if (r.tiempo_s < 0 || r.tension_V < 0 || r.corriente_A < 0)
            printf("Los valores no pueden ser negativos\n");
        else {
            printf("Circuito: ");
            scanf("%39s", r.circuito);
            f = fopen("medidas.txt", "a+");
            if (f == NULL) printf("No se pudo abrir medidas.txt\n");
            else {
                fseek(f, 0, SEEK_END);
                if (ftell(f) > 0) {
                    fseek(f, -1, SEEK_END);
                    ultimo = fgetc(f);
                    if (ultimo != '\n') fputc('\n', f);
                }
                fseek(f, 0, SEEK_END);
                fprintf(f, "%d %s %f %f %f %s\n", r.id_medida, r.codigo_comp,
                        r.tiempo_s, r.tension_V, r.corriente_A, r.circuito);
                fclose(f);
                m[nm] = r;
                nm++;
                printf("Medida guardada\n");
            }
        }
    }
    return nm;
}

void ordenarComponentes(Componente c[MAX], int n)
{
    Componente copia[MAX], temp;
    int i, j;

    for (i = 0; i < n; i++) copia[i] = c[i];
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (copia[j].stock < copia[j + 1].stock) {
                temp = copia[j]; copia[j] = copia[j + 1]; copia[j + 1] = temp;
            }
    printf("\nComponentes por stock\n");
    for (i = 0; i < n; i++) printf("%s %s %d\n", copia[i].codigo, copia[i].nombre, copia[i].stock);
}

/* ================= [NUEVO] BLOQUE THEVENIN ================= */

/* Reduce un vector de resistencias a una sola. tipo: 1 = serie, 2 = paralelo */
double equivalenteRes(double r[MAX], int n, int tipo)
{
    double res, inv;
    int i;

    if (tipo == 1) {
        res = 0;
        for (i = 0; i < n; i++) res += r[i];
    } else {
        inv = 0;
        for (i = 0; i < n; i++) inv += 1.0 / r[i];
        res = 1.0 / inv;
    }
    return res;
}

/* Pide los codigos de un grupo de resistencias, toma su valor_nom de la
   tabla de componentes y devuelve la resistencia equivalente del grupo */
double leerGrupoTh(Componente c[MAX], int nc, char nombre[])
{
    double r[MAX], eq;
    char codigo[20];
    int n, tipo, i, idx;

    printf("\n--- %s ---\n", nombre);
    do {
        printf("Numero de resistencias (1-%d): ", MAX);
        scanf("%d", &n);
    } while (n < 1 || n > MAX);

    for (i = 0; i < n; i++) {
        do {
            printf("Codigo de la resistencia %d: ", i + 1);
            scanf("%19s", codigo);
            idx = buscarPorCodigo(c, nc, codigo);       /* reutiliza la busqueda existente */
            if (idx < 0) printf("No existe el componente\n");
            else if (c[idx].valor_nom <= 0) {
                printf("Ese componente no tiene un valor valido\n");
                idx = -1;
            }
        } while (idx < 0);
        r[i] = c[idx].valor_nom;                        /* el valor sale de la tabla */
        printf("%s = %.2f ohm\n", c[idx].nombre, c[idx].valor_nom);
    }

    tipo = 1;
    if (n > 1) {
        do {
            printf("Conexion (1 = serie, 2 = paralelo): ");
            scanf("%d", &tipo);
        } while (tipo != 1 && tipo != 2);
    }

    eq = equivalenteRes(r, n, tipo);
    printf("Equivalente de %s = %.4f ohm\n", nombre, eq);
    return eq;
}

/* Calcula Vth, Rth, In, carga RL y maxima transferencia */
void theveninCircuito(Componente c[MAX], int nc)
{
    double Vs, R1eq, R2eq, Vth, Rth, RL, I;
    int op;

    if (nc == 0) {
        printf("No hay componentes cargados\n");
        return;
    }
    printf("Tension de la fuente Vs (V): ");
    scanf("%lf", &Vs);
    R1eq = leerGrupoTh(c, nc, "Grupo 1 (en serie con la fuente)");
    R2eq = leerGrupoTh(c, nc, "Grupo 2 (entre los terminales a-b)");

    Vth = Vs * R2eq / (R1eq + R2eq);
    Rth = (R1eq * R2eq) / (R1eq + R2eq);

    do {
        printf("\n1 Vth, Rth e In\n2 Carga RL concreta\n3 Maxima transferencia\n0 Volver\n\n Opcion: ");
        scanf("%d", &op);
        if (op == 1)
            printf("Vth = %.4f V, Rth = %.4f ohm, In = %.4f A\n", Vth, Rth, Vth / Rth);
        else if (op == 2) {
            printf("RL (ohm): ");
            scanf("%lf", &RL);
            I = Vth / (Rth + RL);
            printf("RL = %.2f ohm -> I = %.4f A, V = %.4f V, P = %.4f W\n",
                   RL, I, I * RL, I * I * RL);
        }
        else if (op == 3)
            printf("RL optima = %.4f ohm, Pmax = %.4f W\n", Rth, Vth * Vth / (4 * Rth));
        else if (op != 0) printf("Opcion no valida\n");
    } while (op != 0);
}

/* ================= FIN BLOQUE THEVENIN ================= */

void menu(Componente c[MAX], int nc, Medida m[MAX], int *nm)
{
    int op;

    do {
        printf("\nMenu de opciones de ElecTROLAb\n");
        printf("\n5 Thevenin (nuevo)\n");                                   // [NUEVO]
        printf("\n1 Listar\n2 Auditar\n3 Alta medida\n4 Ordenar stock\n0 Salir \n\n Opcion: ");
        scanf("%d", &op);
        if (op == 1) listarTablas(c, nc, m, *nm);
        else if (op == 2) auditarComponente(c, nc, m, *nm);
        else if (op == 3) *nm = altaMedida(c, nc, m, *nm);
        else if (op == 4) ordenarComponentes(c, nc);
        else if (op == 5) theveninCircuito(c, nc);                         // [NUEVO]
        else if (op != 0) printf("Opcion no valida\n");
    } while (op != 0);
}

int main(void)
{
    Componente componentes[MAX];
    Medida medidas[MAX];
    int nc, nm;

    nc = cargarComponentes(componentes);
    nm = cargarMedidas(medidas);
    menu(componentes, nc, medidas, &nm);
    return 0;
}