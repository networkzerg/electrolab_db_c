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
    T --> G["leerGrupoTh()"]
    G --> R["equivalenteRes()"]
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
| `tiempo_s` | `float` | Tiempo registrado de la medida en segundos. |
| `tension_V` | `float` | Tensión medida en voltios (V). |
| `corriente_A` | `float` | Corriente medida en amperios (A). |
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
  2. Solicita `id_medida` y `codigo_comp`, verificando dos condiciones: que el `id_medida` no esté repetido en `m` y que `codigo_comp` exista en `c` (integridad referencial entre tablas).
  3. Lee `tiempo_s`, `tension_V` y `corriente_A`, rechazando valores negativos.
  4. Lee `circuito` y abre `"medidas.txt"` en modo `"a+"`.
  5. **Control de salto de línea**: Antes de escribir, se coloca al final (`fseek(f, 0, SEEK_END)`). Si el fichero no está vacío (`ftell(f) > 0`), lee el último carácter (`fseek(f, -1, SEEK_END)` + `fgetc(f)`) y añade `'\n'` con `fputc` si faltaba, evitando juntar el nuevo registro con la última línea existente.
  6. Escribe el nuevo registro con `fprintf`, actualiza `m[nm]` e incrementa `nm`, devolviendo el nuevo total.

### `ordenarComponentes(Componente c[MAX], int n)` (Opción 4 — Ordenación burbuja)
* **Funcionamiento**: Copia el array original `c` en un array auxiliar `copia[MAX]` para no alterar los datos originales en memoria, aplica el **método de la burbuja** en orden descendente por `stock` (`copia[j].stock < copia[j + 1].stock`) e imprime el resultado ordenado (`codigo`, `nombre`, `stock`).

### `theveninCircuito(Componente c[MAX], int nc)` (Opción 5 — Equivalente de Thevenin)
* **Selección de resistencias**: Solicita la tensión de la fuente y permite formar dos grupos con componentes del archivo `componentes.txt`. Para cada resistencia pide su código, busca el componente con `buscarPorCodigo` y utiliza su `valor_nom`; el valor debe ser mayor que cero.
* **Resistencia equivalente**: Si un grupo tiene más de una resistencia, se puede indicar si están conectadas en serie o en paralelo. `equivalenteRes` suma los valores para serie y calcula el inverso de la suma de inversos para paralelo. El grupo 1 representa la resistencia en serie con la fuente (`R1eq`) y el grupo 2 la resistencia entre los terminales a-b (`R2eq`).
* **Magnitudes de Thevenin**: Con el divisor de tensión calcula `Vth = Vs * R2eq / (R1eq + R2eq)` y `Rth = (R1eq * R2eq) / (R1eq + R2eq)`. El submenú permite mostrar `Vth`, `Rth` e `In = Vth / Rth`; calcular corriente, tensión y potencia para una carga `RL` no negativa; o mostrar la máxima transferencia de potencia, que ocurre cuando `RL = Rth`.
* **Prueba manual**: Con una fuente de `10 V`, un grupo 1 de `100 ohm` en serie y un grupo 2 de `100 ohm`, se espera `Vth = 5 V`, `Rth = 50 ohm` e `In = 0.1 A`. Para `RL = 100 ohm`, la opción de carga debe mostrar aproximadamente `I = 0.0333 A`, `V = 3.3333 V` y `P = 0.1111 W`; la máxima transferencia da `RL = 50 ohm` y `Pmax = 0.125 W`.

### `menu(...)` y `main(void)`
* `main(void)`: Cumple estrictamente la modularidad pedida: declara los arrays y contadores (`nc`, `nm`), llama a `cargarComponentes`, `cargarMedidas` y `menu`, y finaliza con `return 0`.
* `menu(...)`: Bucle `do ... while (op != 0)` que presenta las opciones `1–5` y `0`, controla opciones no válidas y recibe `int *nm` por referencia para conservar en `main` el incremento de medidas producido en `altaMedida`. La opción 5 llama a `theveninCircuito`.

--

