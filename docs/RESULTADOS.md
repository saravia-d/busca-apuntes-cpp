# Benchmark reproducible

**20 de diciembre de 2026** · Linux x86-64 · GCC 14.2 · compilación con optimización `-O2`.

Se midieron 1 000 archivos sintéticos de texto, con 575 812 bytes de contenido y 1 218 términos distintos. El benchmark ejecutó 12 consultas en cinco repeticiones. En las 60 comparaciones coincidieron todas las notas, el orden, el número de línea y el fragmento. Las consultas incluyen aciertos frecuentes, términos combinados y una búsqueda ausente.

| Operación | Mediana (ms) | Percentil 95 (ms) |
| --- | ---: | ---: |
| Construcción del índice | 7.1746 | — |
| Búsqueda lineal | 4.5222 | 4.7543 |
| Consulta de un índice ya construido | 0.0314 | 0.0476 |

La construcción tardó aproximadamente **7.17 ms** en esta ejecución. A partir de las medianas, la búsqueda indexada amortizó ese costo en unas **dos consultas** dentro de la misma sesión. El cálculo divide el tiempo de construir el índice entre la diferencia de medianas por consulta y redondea hacia arriba. Cada ejecución de `buscar` vuelve a construir el índice. El modo `sesion` lo reutiliza.

## Repetir la medición

```sh
make all test
./build/busca-apuntes generar-demo demo-1000
./build/busca-apuntes benchmark demo-1000 5
```

Si ya tienes la carpeta de ejemplo incluida en el ZIP, usa su ruta directamente. El programa define el conjunto de consultas en `src/herramientas.cpp`.

El descubrimiento inicial de archivos queda fuera de ambos tiempos. La búsqueda lineal abre y procesa cada archivo en cada consulta, y el índice mantiene en memoria las listas de apariciones y el texto de las notas. Los tiempos de búsqueda incluyen ordenar todos los resultados y preparar sus fragmentos. Se alternó el orden de las dos mediciones para cada consulta y se dejó que el sistema operativo usara su caché habitual.

El tiempo y el punto de amortización dependen del tamaño y la distribución de las notas, las consultas y el equipo. El índice conserva una copia de las líneas en memoria. Estas cifras corresponden al corpus sintético incluido.

[Salida de la medición](benchmark-linux.txt)
