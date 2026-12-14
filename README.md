# Informe Técnico del Proyecto — Sistema de Bases de Datos en C (`ElecTROLAb`)

Este informe analiza el código fuente final del proyecto frente a los requisitos obligatorios, la rúbrica y los criterios de evaluación del documento **Trabajo en Grupo: Programad vuestro propio sistema de bases de datos en C**.

---

## 1. Visión general y arquitectura del programa

El programa implementa un sistema gestor de base de datos relacional en C orientado a un laboratorio de electrónica/electricidad (**ElecTROLAb**). Gestiona dos tablas en memoria mediante arrays de estructuras de tamaño fijo (`MAX = 200`), cargadas al inicio desde ficheros de texto (`.txt`) y manipuladas mediante un menú interactivo en bucle.

```mermaid
flowchart TD
    Main["main(void)"] --> C1["cargarComponentes() <-- componentes.txt"]
    Main --> C2["cargarMedidas() <-- medidas.txt"]
    Main --> Menu["menu() (bucle do-while)"]
    Menu -->|Op 1| L["listarTablas()"]
    Menu -->|Op 2| A["auditarComponente() --> Informe_CODIGO.txt"]
    Menu -->|Op 3| M["altaMedida() --> medidas.txt (append)"]
    Menu -->|Op 4| O["ordenarComponentes() (burbuja)"]
    Menu -->|Op 5| T["theveninCircuito()"]
    A --> B["buscarPorCodigo()"]
    M --> B
    T --> R["Elegir cantidad y conexion de resistencias; calcular Vth, Rth e In"]
```

### Cabeceras y constantes utilizadas
* `#include <stdio.h>`: entrada/salida por consola (`printf`, `scanf`), formateo de nombres de fichero (`sprintf`) y gestión de ficheros de texto (`fopen`, `fclose`, `fscanf`, `fprintf`, `fseek`, `ftell`, `fgetc`, `fputc`).
* `#include <string.h>`: comparación de cadenas (`strcmp`).
* `#define MAX 200`: capacidad máxima estática para ambos arrays de registros.

---

## 2. Modelo de datos (Tablas y relación)

Las dos tablas representan entidades del dominio relacionadas mediante un **campo común** (`codigo` en `Componente` ↔ `codigo_comp` en `Medida`), en una relación **1 a N** (un componente puede tener cero, una o varias mediciones asociadas).

### Tabla 1: `Componente` (`componentes.txt`)
| Campo | Tipo en C | Descripción |
| :--- | :--- | :--- |
| `codigo` | `char[20]` | **Clave primaria**: identificador único del componente (sin espacios). |
| `categoria` | `char[30]` | Tipo o familia del componente (sin espacios). |
| `nombre` | `char[50]` | Nombre descriptivo (sin espacios). |
| `valor_nom` | `float` | Valor nominal eléctrico. |
| `tolerancia` | `float` | Tolerancia del componente. |
| `potencia_max` | `float` | Potencia máxima soportada en vatios (W). Usada en la auditoría. |
| `stock` | `int` | Cantidad disponible en almacén. Usada en la ordenación. |

### Tabla 2: `Medida` (`medidas.txt`)
| Campo | Tipo en C | Descripción |
| :--- | :--- | :--- |
| `id_medida` | `int` | Identificador numérico único de la medición. |
| `codigo_comp` | `char[20]` | **Campo común (clave externa)**: enlaza con `Componente.codigo`. |
| `tiempo_s` | `float` | Tiempo de la medida. Al dar de alta se pide como entero. |
| `tension_V` | `float` | Tensión medida. Al dar de alta se pide como entero. |
| `corriente_A` | `float` | Corriente medida en amperios (A). Se guarda con tres cifras significativas. |
| `circuito` | `char[40]` | Nombre del circuito donde se realizó la prueba (sin espacios). |

---

## 3. Análisis detallado de componentes y funciones

### `cargarComponentes(Componente c[MAX])` y `cargarMedidas(Medida m[MAX])`
* **Funcionamiento**: Abren `"componentes.txt"` y `"medidas.txt"` en modo `"r"`. Si alguno falla (`f == NULL`), devuelven `0`. Leen registro a registro comprobando simultáneamente que no se supere `MAX` y que `fscanf` devuelva exactamente el número esperado de campos (`7` en componentes, `6` en medidas). Cada registro válido se copia en el array (`c[n++] = r` / `m[n++] = r`) y al terminar cierran el fichero con `fclose(f)`.
* **Detalle técnico destacable**: Utilizan especificadores de ancho (`%19s`, `%29s`, `%49s`, `%39s`) para evitar desbordamientos de cadena y controlan el fin de lectura por el valor devuelto por `fscanf`, evitando el antipatrón `while (!feof(f))`.

### `buscarPorCodigo(Componente c[MAX], int n, char codigo[])`
* **Funcionamiento**: Función auxiliar de búsqueda secuencial. Recorre el array `c` desde `0` hasta `n - 1` comparando `strcmp(c[i].codigo, codigo) == 0`.
* **Retorno**: Devuelve el índice `i` si encuentra el componente, o `-1` si no existe. Evita duplicar bucles de búsqueda en `auditarComponente` y `altaMedida`.

### `listarTablas(Componente c[MAX], int nc, Medida m[MAX], int nm)` (Opción 1)
* **Funcionamiento**: Muestra en consola los registros cargados en memoria de ambas tablas.
* **Observación**: En `Componentes` imprime `codigo`, `categoria`, `nombre`, `valor_nom`, `potencia_max` y `stock` (omite mostrar `tolerancia`, aunque sí se lee y almacena desde el `.txt`). En `Medidas` imprime los 6 campos.

### `auditarComponente(Componente c[MAX], int nc, Medida m[MAX], int nm)` (Opción 2 — Cruce de tablas)
* **Funcionamiento**:
  1. Solicita un `codigo` y valida que exista mediante `buscarPorCodigo`. Si devuelve `-1`, informa `"No existe el componente"`.
  2. Construye dinámicamente el nombre del fichero de salida (`Informe_<codigo>.txt`) con `sprintf` y lo abre en modo `"w"`.
  3. **Cruce de tablas**: Recorre `m[0..nm-1]` buscando medidas cuyo `codigo_comp` coincida con `codigo`.
  4. Calcula la potencia instantánea `potencia = m[i].tension_V * m[i].corriente_A` y la compara con `c[comp].potencia_max` de la tabla de componentes.
  5. Clasifica cada medida como **segura** o **sobrecarga** (mostrando alertas por consola si supera el límite), escribe el desglose y el resumen final en el fichero y cierra el archivo.

### `altaMedida(Componente c[MAX], int nc, Medida m[MAX], int nm)` (Opción 3 — Integridad y persistencia)
* **Funcionamiento**:
  1. Comprueba que haya espacio en el array (`nm < MAX`).
  2. Calcula automáticamente el ID como el siguiente al mayor que ya existe.
  3. Pide el código del componente y comprueba que exista en `componentes.txt`.
  4. Pide por separado el tiempo y la tensión como enteros, la corriente y el nombre del circuito. Rechaza valores negativos.
  5. Abre `"medidas.txt"` en modo `"a+"`. Si el último registro no termina con salto de línea, lo añade antes de guardar el nuevo.
  6. Escribe los campos en este orden: ID, código, tiempo, tensión, corriente y circuito. Guarda tiempo y tensión sin decimales y corriente con tres cifras significativas. Después actualiza el array y devuelve el nuevo total.

### `ordenarComponentes(Componente c[MAX], int n)` (Opción 4 — Ordenación burbuja)
* **Funcionamiento**: Copia el array original `c` en un array auxiliar `copia[MAX]` para no alterar los datos originales en memoria, aplica el **método de la burbuja** en orden descendente por `stock` (`copia[j].stock < copia[j + 1].stock`) e imprime el resultado ordenado (`codigo`, `nombre`, `stock`).

### `theveninCircuito(Componente c[MAX], int nc)` (Opción 5 — Equivalente de Thevenin)
* **Selección y cálculo**: Muestra las resistencias válidas de `componentes.txt` y pide el voltaje, la cantidad y la conexión serie/paralelo. La primera resistencia de la lista es R1; las restantes, hasta la cantidad indicada, forman R2. Se necesitan al menos dos resistencias. Calcula `Vth = Vs * R2 / (R1 + R2)`, `Rth = (R1 * R2) / (R1 + R2)` e `In = Vth / Rth`.
* **Prueba manual**: Con `Vs = 10 V`, cantidad `3` y R2 en serie, R001 es R1 (`100 ohm`) y R002/R003 forman R2 (`11000 ohm`). Se esperan `Vth = 9.9099 V`, `Rth = 99.0991 ohm` e `In = 0.1000 A`.

### `menu(...)` y `main(void)`
* `main(void)`: Cumple estrictamente la modularidad pedida: declara los arrays y contadores (`nc`, `nm`), llama a `cargarComponentes`, `cargarMedidas` y `menu`, y finaliza con `return 0`.
* `menu(...)`: Bucle `do ... while (op != 0)` que presenta las opciones `1–5` y `0`, controla opciones no válidas y recibe `int *nm` por referencia para conservar en `main` el incremento de medidas producido en `altaMedida`. La opción 5 llama a `theveninCircuito`.

--

