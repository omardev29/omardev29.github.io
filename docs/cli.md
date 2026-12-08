# Manual de diseño de la CLI `web`

La CLI implementada usa inglés en toda su salida. Los ejemplos narrativos de este documento están en español. Tras verificar, ejecutar `web release` para preparar la instantánea que publica GitHub Pages desde main. El [manual operativo en inglés](../README.md) contiene el recorrido completo.

Este es el contrato propuesto para implementar la herramienta. Los ejemplos describen el comportamiento esperado de la primera versión. El recorrido diario del autor es preparar una carpeta, comprobarla, importarla y revisar el resultado antes del push.

## Primera publicación, de principio a fin

Desde la raíz del clon ya preparado para usar el motor, crear una plantilla de juego. La inicialización crea únicamente el directorio indicado y un WEBBUILD con título, tipo y cuerpo. Un proyecto puede empezar como anuncio, incluso antes de compilar el primer binario.

```sh
web new game trabajo/orbita
cd trabajo/orbita
# Editar WEBBUILD y copiar aquí las capturas y distribuciones disponibles.
web check
web make --dry-run
web make
cd ../..
web verify
git status --short
```

La última línea de una importación correcta identifica el contenido (por ejemplo, `project/orbita`), la ruta pública (`/projects/orbita/`) y la copia permanente (`content/projects/orbita/`). El autor puede entonces quitar su carpeta temporal. Para publicar, revisar y añadir a Git el directorio permanente y los cambios de tema o motor destinados a esa publicación. Hacer commit y push a la rama configurada para Pages. Los dos despliegues deben informar por separado de su resultado.

## Comandos, entradas y efectos

| Invocación | Directorio de ejecución | Lee, escribe y devuelve |
| --- | --- | --- |
| `web --help`, `web help make`, `web --version` | Cualquiera | Ayuda general, opciones del comando o versión del programa y formato soportado. |
| `web new game DIR`, `web new app DIR`, `web new blog DIR` | Dentro del sitio | Escribe el manifiesto apropiado en DIR. Rechaza un destino ocupado. El nombre final de la carpeta propone el ID. |
| `web check [DIR]` | Dentro del sitio | Examina el directorio indicado o el actual. Comprueba sintaxis, campos, destinos y referencias locales. Imprime todos los errores independientes que pueda localizar en una pasada. |
| `web make [DIR] [--update] [--dry-run]` | Carpeta temporal o raíz con DIR explícito | Valida un solo manifiesto. En seco, enumera la URL, los archivos, sus bytes y si la operación crea o actualiza. En ejecución efectiva, importa y reconstruye índices, recomendaciones y artículos clásicos. |
| `web build` | Dentro del sitio | Regenera todo en `dist/` a partir de `content/`, las plantillas y las instantáneas de repositorios. No necesita red ni la carpeta temporal. |
| `web verify` | Dentro del sitio | Recorre el artefacto existente. Comprueba enlaces internos, identificadores de fragmentos, recursos HTML/CSS conocidos, rutas de descargas, sumas declaradas y puntos de entrada de juegos. Emite una lista de fallos con el archivo de origen. |
| `web stats refresh [ID]` | Dentro del sitio | Actualiza solo las instantáneas de proyectos con `repo`. Con ID limita el alcance a ese proyecto. Un fallo de red conserva los datos previos y se comunica al operador. Ejecutar `web build` para incorporar cambios. |

Resolver la raíz ascendiendo hasta el directorio que contiene la configuración de sitio versionada `web.site`. El comando `new` también requiere esa raíz. Documentar la creación inicial de ese archivo como parte de instalar el motor en este repo. El directorio actual determina qué manifiesto se importa, nunca qué otras carpetas temporales se publican. Rechazar importaciones desde la salida, desde la biblioteca permanente o desde fuera de la raíz. Aceptar rutas citadas con espacios.

## Corregir una ficha existente

Para editar tras limpiar el área temporal, copiar la fuente permanente a una carpeta de trabajo, conservando el ID explícito del manifiesto. El importador escribirá ese ID en la copia permanente si se dedujo durante la primera publicación. Los recursos se guardan bajo las mismas rutas relativas que declara el manifiesto.

```sh
cp -R content/projects/orbita trabajo/orbita-v2
# Sustituir solo los archivos que hayan cambiado y editar WEBBUILD.
web check trabajo/orbita-v2
web make trabajo/orbita-v2 --update --dry-run
web make trabajo/orbita-v2 --update
web verify
```

Una actualización reemplaza la ficha completa. Si se quita una clave de `binaries`, la descarga desaparece de la siguiente edición. La vista previa debe enumerar altas, cambios y retiradas. Conservar la fecha de primera publicación aunque el autor copie una versión vieja del manifiesto. Un ID desconocido con `--update` es un error. Reimportar exactamente la misma revisión con `--update` devuelve éxito y cero cambios. Resolver ID y tipo antes de copiar archivos grandes.

## Publicar una entrada

```sh
web new blog trabajo/primera-jam
# Editar el BLOGBUILD que acaba de crearse.
web make trabajo/primera-jam
web verify
```

El resultado incluye `blog/primera-jam/index.html`, `text/primera-jam/index.html` y ambas portadas de archivo actualizadas. El resumen de la operación presenta fecha UTC y minutos de lectura. Una entrada con dos párrafos funciona sin configurar nada más.

## Diagnósticos y automatización

Escribir resultados normales en stdout y errores en stderr. Usar código 0 para éxito, 2 para uso o manifiesto inválido, 3 para conflicto de identidad o bloqueo de escritura, 4 para errores de disco o verificación y 5 para fallo de consulta remota del comando de estadísticas. Si fallan varios proveedores, terminar las demás consultas y enumerar cuáles conservan una instantánea antigua. El pipeline puede continuar con el último dato válido ante código 5 de ese comando. Un error de importación o verificación detiene la publicación.

```text
WEBBUILD:14:3  destino desconocido «linux-x64-muls»
               Se admiten glibc y musl en este campo.
WEBBUILD:18:16 recurso ausente «web/orbita.wasm»
               Referido por el export web/orbita.js durante la comprobación.
```

El segundo diagnóstico se emite cuando la referencia se puede resolver estáticamente. Los nombres de recursos construidos durante la ejecución requieren además probar el juego en navegador. En caso de disco lleno, informar de la ruta afectada. Ante bloqueo concurrente, mostrar la operación activa y permitir reintentar después. La comprobación y el modo en seco preservan el contenido, la fecha de publicación y la salida previa.

## Pruebas de aceptación de la CLI

1. Ejecutar `new` con un destino ocupado y comprobar que el archivo anterior conserva su suma.
2. Introducir un campo duplicado y una descarga ausente. `check` debe señalar ambas líneas y `make` debe dejar utilizable la edición anterior.
3. Importar un blog un segundo día con `--update` y verificar que mantiene su lugar cronológico. Un artículo realmente nuevo sí ocupa el primer puesto.
4. Interrumpir una importación después de copiar el último binario y antes de activar la revisión. Al reabrir el sitio se debe recuperar una edición completa y se debe poder reintentar.
5. Clonar las fuentes en otra ruta, compilar con la red deshabilitada y comparar los hashes de todos los archivos publicados.
