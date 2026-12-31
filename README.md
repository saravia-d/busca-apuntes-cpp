# Busca Apuntes

Buscador local en **C++20** para carpetas de apuntes `.txt` y `.md`. Escribe `automata` y obtén los archivos donde aparece «autómata», con el número de línea y un fragmento del texto.

**Proyecto de portafolio** · [Darien Valentino Saravia Torres (@saravia-d)](https://github.com/saravia-d)

Desarrollo documentado con asistencia de ChatGPT.

## Probar con la demo

Genera 1 000 apuntes sintéticos con el ejecutable. Los comandos se ejecutan desde la raíz del repositorio.

### Windows con CMake y Visual Studio

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure

.\build\Release\busca-apuntes.exe generar-demo demo-1000
.\build\Release\busca-apuntes.exe sesion demo-1000
.\build\Release\busca-apuntes.exe benchmark demo-1000 5
```

### Linux con GCC y Make

```sh
make all test
./build/busca-apuntes generar-demo demo-1000
./build/busca-apuntes sesion demo-1000
./build/busca-apuntes benchmark demo-1000 5
```

Si trabajas desde una copia del repositorio, puedes generar los mismos apuntes con `busca-apuntes generar-demo demo-1000` y usar esa carpeta en los ejemplos. Desde la sesión interactiva, escribe `/salir` para cerrar.

## Buscar en tus propios archivos

| Comando | Uso |
| --- | --- |
| `busca-apuntes sesion CARPETA` | Crea un índice en memoria una vez y permite varias consultas. |
| `busca-apuntes buscar CARPETA "caminos mínimos"` | Construye un índice y muestra hasta cinco resultados. |
| `busca-apuntes buscar CARPETA "caminos mínimos" --lineal` | Lee cada archivo para una consulta puntual. |
| `busca-apuntes generar-demo CARPETA_NUEVA [CANTIDAD]` | Genera 1 000 notas por defecto en una carpeta nueva. |
| `busca-apuntes benchmark CARPETA [REPETICIONES]` | Mide construcción y búsquedas en ambos modos y compara sus resultados completos. |

El catálogo incluye subcarpetas y archivos de texto UTF-8 con extensiones `.txt` y `.md`. Trabaja con archivos regulares y omite enlaces simbólicos. Las consultas aceptan mayúsculas y tildes opcionales en las vocales, y distinguen **ñ** de **n**. Con varias palabras, la nota debe contener todos los términos, aunque aparezcan en líneas distintas. Los resultados se ordenan por coincidencias totales y, en empate, por ruta. El fragmento empieza cerca de la primera aparición de cualquier término.

Cada sesión consulta una instantánea en memoria de la carpeta. Abre una sesión nueva para incorporar cambios en los apuntes. Tus archivos se leen localmente.

## Decisión técnica

El índice guarda, para cada término, una lista ordenada de los documentos donde aparece. Cada entrada contiene la frecuencia y la posición de la primera aparición. Para buscar varias palabras, el motor interseca las listas empezando por la más corta. La búsqueda lineal usa el mismo reconocimiento de palabras y criterio de orden y vuelve a leer el contenido de los archivos en cada consulta.

La medición distingue el costo inicial de indexar y el costo de cada consulta posterior. Este diseño permite mostrar con datos cuándo una sesión de varias búsquedas aprovecha el trabajo inicial. [Benchmark y alcance](docs/RESULTADOS.md)

El código de búsqueda está en `src/buscador.cpp`. El ejecutable, el generador de datos y el benchmark se apoyan en la misma biblioteca. Las pruebas de `tests/` comprueban acentos, empates, rutas, intersección de términos y equivalencia de ambos métodos. El flujo de GitHub Actions está preparado para Linux y Windows.
