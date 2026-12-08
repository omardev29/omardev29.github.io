# Implementación del compilador, el sitio y sus dos espejos

## Frontera entre herramientas y sitio publicado

El autor trabaja con C++23, manifiestos UTF-8 y archivos locales. El visitante recibe HTML, CSS, JS y los recursos que necesite el juego elegido. Un GET directo a cualquier ficha debe devolver su documento completo. El programa de compilación será un ejecutable de consola. Compilarlo en CI y, como mínimo, en Linux con GCC y Clang. Fijar en el repositorio las versiones que pasen la suite. Mantener el sistema de build capaz de compilar a partir del código vendorizado sin descargas durante la configuración.

| Ruta en las fuentes | Responsabilidad |
| --- | --- |
| `web.site` | Configuración versionada en asignaciones simples. Título del sitio, idioma, ID destacado opcional y tema inicial. Reutiliza el lector de escalares del manifiesto. |
| `tools/web/` | Punto de entrada de la CLI, lector, validación, almacenamiento, generador y verificadores. Los adaptadores de red se usan solo desde el comando de actualización. |
| `vendor/` | Dependencias mínimas para operaciones como SHA-256 o gzip, con versión, licencia y prueba contra vectores públicos. |
| `theme/` | Plantillas controladas por el sitio, estilos comunes, cuatro hojas de tema y JS del selector y del reproductor. |
| `content/projects/<id>/`, `content/blog/<id>/` | Manifiesto normalizado, recursos en su ruta relativa y metadatos de publicación. Estas carpetas permiten reconstruir el sitio. |
| `trabajo/`, `.web/`, `dist/` | Preparación del autor, transacciones internas y sitio publicable, respectivamente. Excluir las tres del control de versiones. |

## Contrato de lectura

Leer como secuencia de líneas, admitir LF y CRLF, retirar un BOM UTF-8 inicial y rechazar UTF-8 inválido con su posición. En nivel superior aceptar identificador seguido de asignación o bloque. En bloques literales conservar espacios internos, líneas vacías y signos de puntuación. En bloques de mapa leer una clave, un igual y un valor por línea. En cadenas entre comillas reconocer comilla y barra invertida escapadas. Las rutas de los ejemplos usan separador `/` en todos los hosts. Rechazar texto residual después de una asignación o llave de cierre.

| Campo | Archivo | Regla y valor por omisión |
| --- | --- | --- |
| `id` | Ambos | Opcional al crear. Slug ASCII en minúsculas con segmentos alfanuméricos separados por guiones. Derivar del nombre de carpeta si ya cumple el formato. Solicitar ID explícito si resulta inválido o reservado. |
| `title {}`, `body {}` | Ambos | Obligatorios y con contenido. Título de una línea. En el cuerpo, separar párrafos por líneas vacías. |
| `footer {}` | Ambos | Texto opcional después del cuerpo. Aplicar las mismas reglas de párrafo y escape. |
| `tags` | Ambos | Lista separada por comas. Recortar espacios, deduplicar y usar la misma normalización en las recomendaciones. |
| `type` | WEBBUILD | Obligatorio, uno de `game` y `app`. Reserva las rutas `juegos` y `apps` como IDs de proyecto para evitar colisiones con el catálogo. |
| `repo` | WEBBUILD | URL HTTPS opcional de proyecto en uno de los proveedores admitidos. Conservar el enlace aunque no existan métricas. |
| `cover`, `images {}` | WEBBUILD | Portada opcional y mapa ordenado de ruta a texto alternativo. Exigir descripción para capturas informativas. Usar el título para identificar una portada que sirve de enlace. |
| `binaries {}`, `compression` | WEBBUILD | Mapa opcional de destinos y política `auto` u `off`. Por defecto `auto` cuando existe export web. Una compresión explícita sin export produce un aviso. |

Conservar archivo, línea y columna en nodos hasta acabar la validación. Comprobar duplicados después de normalizar mayúsculas de nombres de campo. Si una entrada no cierra un bloque, señalar el lugar de apertura y fin de archivo. El generador HTML recibe estructuras validadas. Codificar texto, atributos y segmentos de URL según su contexto. El texto «<canvas>» en una entrada del blog se muestra literalmente en ambas ediciones.

## Importación, consistencia y reproducción

1. Tomar bloqueo exclusivo para modificar la biblioteca o la salida. Leer la revisión activa. Revalidar colisiones después de tomar el bloqueo, incluso si se hizo antes un modo en seco.
2. En un directorio exclusivo de transacción dentro del mismo sistema de archivos, copiar los recursos comprobando cada ruta real. Preservar el árbol del export web. Rechazar enlaces que salgan de la raíz, archivos especiales, bucles y colisiones por mayúsculas que romperían un clon en otro sistema.
3. Obtener una sola marca UTC RFC 3339 para la publicación nueva. Guardarla en metadatos versionados junto al ID. En actualizaciones, leer la marca de los metadatos activos. Combinar el candidato con el resto de la biblioteca y generar la salida completa en staging. Inyectar reloj fijo en las pruebas.
4. Verificar y escribir un diario con revisión anterior, candidata y fase. Mover el contenido anterior y la salida previa a copias de recuperación, instalar el candidato mediante renombrados en el mismo volumen y marcar la transacción como completada antes de liberar el bloqueo. Los lectores de la CLI respetan el bloqueo. Los proveedores sirven el último artefacto desplegado mientras se prepara otro.
5. Si se interrumpe el proceso, el siguiente escritor examina el diario bajo bloqueo y restaura el par anterior o finaliza el par candidato ya validado. Probar interrupciones entre cada par de renombrados. No dar por atómica una secuencia de dos cambios de directorio. Implementar bloqueo y persistencia de diario con adaptadores mínimos del sistema operativo cuando la biblioteca estándar no ofrezca las garantías necesarias.

Ordenar colecciones antes de emitirlas y fijar niveles y marcas de tiempo de gzip. Generar rutas relativas al documento, con caracteres URL escapados por segmento. Excluir tiempos de compilación del HTML salvo la fecha de publicación guardada. Un recorrido de prueba debe servir el artefacto tanto desde `/` como desde `/prueba/`.

## HTML resultante y datos derivados

La portada usa el destacado configurado si existe y, en su ausencia, el proyecto más reciente. Si la biblioteca está vacía, los enlaces al catálogo y al blog siguen funcionando. Cada tarjeta enlaza a su ficha con un título descriptivo. La categoría se refleja en URL y `aria-current`. La ficha de app termina tras el contenido, capturas y recursos. La ficha de juego reserva espacio para el visor con relación de aspecto y muestra hasta tres juegos relacionados.

Para cada artículo, contar las palabras del cuerpo tras separar párrafos y signos de puntuación. Mostrar como mínimo un minuto y redondear hacia arriba a razón de 200 palabras por minuto. Ordenar índices por fecha UTC descendente e ID ascendente. Para relacionados ordenar por número de etiquetas coincidentes, fecha descendente e ID ascendente. El archivo clásico renderiza esos mismos registros mediante otra plantilla con encabezados, fecha, párrafos, enlaces de vuelta y de lectura siguiente. Abrir la ruta directamente en w3m, ELinks y Dillo. Una prueba debe comprobar que ningún enlace interno de un artículo clásico expulsa al lector a la edición gráfica al continuar leyendo.

## Export de Emscripten

Importar la carpeta de entrada una sola vez. En la ficha, «Jugar» crea el iframe tras la activación del visitante. El enlace directo al HTML inicial funciona con JS del escaparate deshabilitado. Mantener un estado claro de preparación y permitir abrir el juego aparte si su inicialización no progresa. El evento load del iframe indica que llegó el documento. Para juegos adaptados usar un aviso del runtime al completar la inicialización, comprobando ventana emisora y origen. Cambiar de tema debe retocar únicamente el contenedor existente.

En la primera integración admitir el export estándar sin precompresión y conservarlo como recorrido de referencia. Para el adaptador de compresión, generar un inventario con ruta, tamaño y suma de cada recurso optimizable. Usar gzip solo cuando aporte ahorro. Probar en el navegador la entrega real del archivo y evitar doble descompresión si ya se aplicó Content-Encoding. Con un export compatible integrar la resolución en los puntos de carga documentados por esa versión de Emscripten. Si falla el adaptador, reiniciar una vez desde el HTML original sin variantes. Un export arbitrario que resuelva datos de forma propia conservará su ruta original. Medir bytes **transferidos**, memoria máxima y tiempo hasta el primer fotograma antes de habilitar auto para una familia de exports.

Servir WASM con MIME adecuado. Para builds multihilo comprobar aislamiento entre orígenes y disponibilidad de SharedArrayBuffer en cada dominio. Usar un export monohilo para la edición que deba funcionar por igual en ambos Pages. Probar teclado, mando si el juego lo usa, audio después del gesto de activación, pantalla completa, recarga y retorno desde pantalla completa.

## Repositorios, red y fallos parciales

| Proveedor | Identidad y rama | Actividad |
| --- | --- | --- |
| GitHub | Resolver `owner/repo` con `GET /repos/{owner}/{repo}`. Leer `stargazers_count` y `default_branch`. | Consultar commits de esa rama y usar la fecha del committer del primero. Obtener total mediante paginación completa o un total documentado para esa consulta. |
| GitLab | Codificar la ruta completa del proyecto, incluidos subgrupos, al consultar `/api/v4/projects/{id}`. Leer `star_count` y `default_branch`. | Consultar `repository/commits` con `ref_name`. Aceptar el total solo si lo ofrece el endpoint o se recorren todas las páginas. |
| Codeberg | Resolver `/api/v1/repos/{owner}/{repo}` en Codeberg y leer estrellas y rama. | Consultar la lista de commits del repositorio con la rama explícita y seguir paginación mientras quede presupuesto. |

Proponer timeout de 10 s por petición y máximo de 10 páginas por proyecto y actualización. Conservar por separado fecha de medición, valor y estado de cada métrica. El primer commit de una página significa «último commit» únicamente para la rama consultada. Un repositorio vacío admite cero commits verificados. Un timeout a mitad de paginación deja un total desconocido o el último total completo con su fecha. Versionar las instantáneas y hacer que el renderizador las lea offline. Los tokens opcionales viven en el entorno de CI.

## Entrega y recuperación en Pages

Generar un inventario ordenado de rutas, tamaños y SHA-256 del contenido de `dist/`. Validar presupuestos de archivo, tamaño total y número de archivos para cada proveedor antes de subir. Producir un solo artefacto identificado por commit. Subirlo con el flujo de Pages de GitHub y con Direct Upload en Cloudflare en dos trabajos independientes. Usar grupos de concurrencia por destino para evitar que una ejecución antigua sustituya a una ya publicada. Una caída de un proveedor no impide que el segundo publique.

En cada dominio, solicitar una ruta profunda, un CSS, una descarga y el WASM. Verificar estado HTTP, tipo, integridad de la descarga y arranque real. Reintentar un trabajo fallido con el artefacto guardado. Para restaurar, seleccionar un artefacto verificado anterior y repetir esas pruebas. Conservar una copia recuperable de fuentes, activos e inventario fuera del despliegue efímero. Consultar los límites vigentes antes de incorporar juegos grandes. [GitHub Pages](https://docs.github.com/en/pages/getting-started-with-github-pages/github-pages-limits) · [Cloudflare Pages](https://developers.cloudflare.com/pages/platform/limits/)
