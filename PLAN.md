# Plan del escaparate de Omar

La interfaz publicada, las plantillas, el texto editorial y toda la CLI están en **inglés**, incluidas la ayuda y los diagnósticos. El manual operativo implementado se encuentra en el [README](README.md). Las arquitecturas principales son x64, ARM y RISC-V de 64 bits. GitHub Pages sirve la instantánea preparada con `web release` desde la raíz de main. Cloudflare Pages consume `dist/`.

La portada debe llevar en un par de clics desde «ese juego tiene buena pinta» hasta una partida servida por la propia web. El blog comparte identidad con los proyectos y tiene además una edición de solo texto. El sitio se publica como archivos estáticos en GitHub Pages y Cloudflare Pages. itch.io puede seguir siendo otra puerta de entrada. La navegación, las imágenes y el arranque de los juegos deben funcionar con las plataformas externas desconectadas. El diseño prescinde de anuncios.

## Documentación de implementación

| Documento | Consultar para… |
| --- | --- |
| [Manual de la CLI](docs/cli.md) | Preparar un juego, publicar un artículo, actualizar descargas, interpretar errores y reconstruir desde un clon. |
| [Destinos de binarios](docs/binarios.md) | Elegir las claves opcionales de Linux, Windows, BSD, macOS, móviles, universal y navegador. |
| [Motor y publicación](docs/motor.md) | Implementar el parser C++23, la importación recuperable, los renderizadores, los datos de repositorios y el despliegue. |
| [Cuatro estilos e interacciones](docs/temas.md) | Reproducir la composición y el comportamiento de WFMU, Neobrutalism, Cyberpunk y Material Design 3. |

## 1. Punto de partida y rutas

En la revisión `4847107` de `main` hay un `index.html`, recursos de WordPress en `wp-content/`, un README de la práctica anterior y una licencia. La portada enlaza a dos rutas bajo `/index.php/`; el repositorio solo contiene un `index.html`. Antes del cambio de portada, revisar si esos destinos siguen teniendo contenido que conservar, guardar una referencia a la versión anterior y probar las rutas que deban mantenerse. Construir la nueva salida en `dist/` permite ensayar la migración por separado.

| Ruta propuesta | Qué encuentra el visitante |
| --- | --- |
| `/` | Un proyecto destacado con «Jugar» o «Ver proyecto», acceso al catálogo y la última entrada del blog. |
| `/projects/`, `/projects/games/`, `/projects/apps/` | Catálogo completo y dos vistas enlazables. Las tres se generan como HTML y los filtros son enlaces normales. |
| `/projects/<id>/` | Portada, descripción, capturas, descargas por plataforma y repositorio si se declaró. En juegos web, acción principal «Jugar». |
| `/blog/`, `/blog/<id>/` | Archivo del más reciente al más antiguo y artículo con fecha, duración de lectura y enlaces relacionados. |
| `/text/`, `/text/<id>/` | Índice y artículos completos del blog clásico. Se entra escribiendo la URL. Omitir estas rutas del menú y del sitemap y marcar la edición con `noindex`. La URL es pública y se puede compartir. |

Al pie de un juego, seleccionar hasta tres juegos que compartan etiquetas. En una entrada, aplicar la misma regla entre artículos. Completar huecos con publicaciones recientes del mismo grupo, excluir la página actual, desempatar por ID y ocultar la sección cuando esté vacía. Las apps terminan después de su propia ficha.

## 2. Dirección visual y cambio de estilo

La primera visita usa **Web 1.0**, con WFMU como referencia. Las otras opciones son **Neobrutalismo**, **Cyberpunk** y **Material Design 3**. El selector aplica el tema al documento actual y recuerda la elección. El modo opcional «Alternar» cambia al navegar. La edición clásica del blog usa su propia plantilla independiente del selector.

La especificación define la composición, los controles y los estados de cada tema a partir de las cuatro referencias y las capturas entregadas. [Diseño e interacción](docs/temas.md)

## 3. Qué escribe el autor

Crear una carpeta de preparación dentro del repositorio, por ejemplo `trabajo/orbita/`, colocar en ella los archivos y ejecutar allí `web make`. La CLI detecta exactamente un manifiesto, `WEBBUILD` o `BLOGBUILD`. La carpeta se podrá borrar después de una importación correcta. Un ejemplo de proyecto sería el siguiente.

```text
title {
Órbita
}
type = "game"
repo = "https://codeberg.org/usuario/orbita"
tags = "arcade, espacio"
cover = "media/portada.webp"
compression = "auto"
body {
Esquiva los restos de la estación y vuelve a casa.

Usa las flechas para girar y espacio para frenar.
}
images {
  "media/estacion.webp" = "La nave frente al anillo exterior"
}
binaries {
  linux-x64-glibc-drm = "dist/orbita-drm.tar.gz"
  linux-x64-glibc = "dist/orbita-multi.tar.gz"
  windows-x64 = "dist/orbita.zip"
  emscripten = "web/index.html"
}
footer {
Hecho durante la jam de invierno.
}
```

Para el blog basta un archivo `BLOGBUILD` con este contenido.

```text
title {
Cómo aprendí a dibujar órbitas
}
body {
La primera versión dibujaba un círculo perfecto. El problema apareció al mover la cámara.
}
```

- Leer UTF-8 y admitir finales de línea Unix y Windows. Los nombres de campos ignoran mayúsculas, así que `BODY` y `body` son equivalentes. En bloques de texto, aceptar también `title {Órbita}`. En formato multilínea, una llave de cierre sola termina el bloque y `\}` al principio de línea permite escribir esa llave literalmente. Las líneas vacías separan párrafos. Escapar texto y atributos al emitir HTML.
- Las asignaciones aceptan valores entre comillas, o rutas simples sin espacios. Los bloques de mapa contienen una pareja por línea. Los campos pertenecen a una lista fija. La gramática se limita a valores y bloques, sin ejecución de instrucciones.
- Exigir título y cuerpo, además de `type` para proyectos, con valores `game` y `app`. Los demás campos son opcionales. Derivar el ID de la carpeta en la primera importación y guardarlo. Permitir `id = "orbita"` para actualizar un proyecto desde otra carpeta. Ante un ID existente pedir la intención mediante `web make --update` y conservar URL y fecha original.
- Validar cada clave contra el registro por familia del documento de destinos. En Linux la ausencia de `prot` indica multientorno. Mostrar el valor explícito, como DRM, cuando exista. Tratar `emscripten` como destino independiente. Validar claves duplicadas, campos desconocidos, rutas inexistentes y rutas que escapen de la carpeta incluso a través de enlaces simbólicos. Indicar archivo, línea, clave y corrección esperada.
- Fijar fecha y hora UTC en la primera compilación satisfactoria de cada entrada. Guardar esa marca en la fuente importada para que una reconstrucción o el segundo alojamiento conserven el orden. Estimar la lectura con las palabras del artículo divididas entre 200, redondeadas hacia arriba con mínimo de un minuto.

## 4. Compilador y publicación cotidiana

Implementar `web` en C++23 usando biblioteca estándar para análisis, rutas, fechas y renderizado. Mantener el núcleo compilable sin descargar paquetes. Cuando haga falta una biblioteca, por ejemplo para gzip, incluir versión, licencia y fuentes en `vendor/`. La compilación normal del sitio debe funcionar sin red. Git y el transporte HTTPS de la actualización de estadísticas son operaciones externas al núcleo.

1. **Importar.** Desde la carpeta temporal, localizar la raíz del sitio, analizar el manifiesto y construir un modelo de proyecto o artículo. Copiar manifiesto, metadatos persistentes, imágenes, binarios y directorio completo del juego web a una zona de preparación. Conservar los nombres relativos que usa el cargador del juego.
2. **Conservar las fuentes.** Organizar la biblioteca permanente en `content/projects/<id>/` y `content/blog/<id>/`. Guardar originales y metadatos suficientes para reconstruir todo desde un clon limpio. Separar `theme/` (plantillas, CSS y JS) y `tools/web/` (compilador). Excluir de Git las carpetas temporales y la salida regenerable.
3. **Generar.** Aplicar las plantillas al catálogo completo con la importación candidata. Emitir índices, fichas, artículos en ambas ediciones y archivos descargables en una salida provisional. Verificar enlaces, recursos y colisiones. Publicar la nueva salida local solo después de validar. Serializar importaciones concurrentes y registrar la revisión activa para recuperar la última compilación válida si el proceso se interrumpe.
4. **Repetir y revisar.** `web build` regenera desde la biblioteca permanente. Un reintento con entradas idénticas debe producir la misma salida. `web make` indica el ID, la URL generada y los recursos incorporados antes de señalar que ya es seguro limpiar la carpeta de trabajo.
5. **Enviar.** Revisar los cambios importados, hacer commit y push de las fuentes y activar el despliegue. Mantener el push como paso explícito para poder compilar borradores localmente. La automatización de publicación compila una vez y distribuye esa salida a los dos destinos.

## 5. Juegos web, descargas y redundancia

Para `emscripten`, el valor apunta al HTML de entrada dentro de una carpeta dedicada al export. Copiar ese árbol completo, incluidos JS, WASM, datos, audio y workers que cargue en ejecución. La ficha muestra primero la captura, los controles y «Jugar». Al activarlo, cargar el HTML local en un iframe con título accesible, opción de pantalla completa y enlace para abrir el juego en su propia página. Si falla la carga, mantener accesibles la apertura directa y las descargas nativas. Detectar referencias externas en los recursos conocidos y verificar con una partida de prueba bloqueando dominios ajenos.

**Compresión.** Para la primera versión, admitir entradas Emscripten sin precompresión. Con `compression = "auto"`, generar variantes gzip para WASM, JS y datos cuando reduzcan tamaño y conservar originales. Un pequeño cargador compartido podrá seleccionar una variante mediante una prueba real de soporte, descomprimirla en cliente si se sirve como archivo gzip y entregar el recurso al cargador de Emscripten mediante un adaptador probado para ese export. Si el navegador, las cabeceras o el tipo de export impiden usarla, cargar el árbol original. Con `compression = "off"`, usar directamente el export original. Validar primero un juego real en ambos dominios, incluidos MIME de WASM, longitud descargada y arranque con caché fría. Documentar aparte los exports con hilos que requieren aislamiento entre orígenes y ofrecer una compilación monohilo para la ruta portátil.

**Presupuesto gratuito.** Antes de importar cada juego, medir archivo mayor, tamaño total, número de ficheros y descarga por partida. Contrastar con los límites vigentes de GitHub Pages, del repositorio y de Cloudflare Pages. Si un paquete supera el máximo por archivo, prever fragmentación y reensamblado probado para los datos web, o una distribución más pequeña. Para descargas nativas grandes, usar dos copias verificadas con el mismo SHA-256 e indicar sus destinos. Una ficha solo contará como jugable en ambos espejos cuando el juego arranque desde cada uno con el otro desconectado. [Límites de GitHub Pages](https://docs.github.com/en/pages/getting-started-with-github-pages/github-pages-limits) · [Límites de Cloudflare Pages](https://developers.cloudflare.com/pages/platform/limits/)

## 6. Datos de repositorios y blog clásico

Reconocer URLs de proyecto de GitHub, GitLab y Codeberg. Durante una actualización explícita o antes del build de publicación, consultar sus API públicas con adaptadores por proveedor. Obtener estrellas y rama predeterminada desde el proyecto, fecha del último commit desde esa rama y total de commits alcanzables cuando el proveedor exponga un contador fiable o permita completar la paginación dentro del presupuesto. Mantener las métricas por separado para poder presentar resultados parciales. Guardar valor, fecha de consulta y URL en una instantánea versionada. Ante límite de peticiones, repositorio privado o caída, reutilizar la última lectura con su fecha u omitir el dato desconocido. Una estadística ausente nunca se presentará como cero. Las visitas se sirven desde el HTML generado.

Para `/text/`, renderizar el mismo artículo con una segunda plantilla mínima. Usar título de documento, encabezados, fecha legible, párrafos, listas y enlaces relativos al índice y a otros artículos clásicos. Prescindir de CSS, fuentes, imágenes necesarias para entender el texto y scripts. Comprobar acentos, orden de lectura, líneas estrechas y navegación por teclado abriendo el índice y dos artículos enlazados en ELinks, w3m y Dillo.

## 7. Despliegue y orden de implementación

Usar GitHub Actions tras el push a la rama de publicación para compilar la CLI y generar un artefacto `dist/` identificado por commit y suma de comprobación. Dos trabajos independientes consumirán ese artefacto mediante GitHub Pages Actions y Cloudflare Pages Direct Upload. Guardar credenciales de despliegue en el entorno de CI. Usar enlaces internos relativos y probar ambos dominios por separado. Conservar la última versión verificada y habilitar también la subida manual del artefacto a Cloudflare si GitHub está caído. Reintentar el destino fallido con el mismo artefacto.

| Fase | Entrega | Criterio para avanzar |
| --- | --- | --- |
| 1. Contrato y dirección de arte | Gramática breve, ejemplos de juego, app y artículo, mapa de rutas y bocetos ajustados a las capturas. | El autor puede describir los tres contenidos y ubicar «Jugar» en todos los temas. |
| 2. Primer recorrido completo | CLI C++23, importación persistente, un tema base, catálogo, blog y edición clásica. | Borrar el directorio temporal de prueba, reconstruir sin red y obtener las mismas páginas, fechas y recursos. Una entrada inválida conserva la versión anterior. |
| 3. Juego real | Export web local, descargas, compresión opcional y primer despliegue de prueba en ambos proveedores. | Completar una partida en cada espejo con caché fría, repetir con compresión desactivada y verificar las descargas por su suma. |
| 4. Catálogo y estilos | Cuatro temas, selector persistente, filtros, recomendaciones y estadísticas con caché. | Cambiar tema desde una ficha sin reiniciar el juego, navegar sin JS y generar el sitio durante una caída de las API. Probar teclado, movimiento reducido y móvil. |
| 5. Sustitución de la portada | Migración de rutas acordadas, doble despliegue y procedimiento de restauración. | Comprobar enlaces profundos en ambos dominios, leer dos entradas en los tres navegadores clásicos y restaurar el artefacto anterior en un ensayo. |

La primera demostración debería usar un juego propio pequeño, una app y dos entradas. Esa muestra permite comprobar el recorrido de publicación, la independencia de itch.io y el blog clásico antes de invertir tiempo en el catálogo completo o en efectos más costosos.
