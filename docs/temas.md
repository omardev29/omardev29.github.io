# Cuatro estilos para una misma web

La primera visita abre **Web 1.0**. El selector ofrece, en este orden, Web 1.0, Neobrutalismo, Cyberpunk y Material Design 3. Las capturas del encargo fijan la dirección de arte. El 8 de diciembre de 2026 se abrieron las cuatro portadas en Chromium y se inspeccionaron controles reales en reposo y con el puntero encima. Para las tres últimas se comprobó también el estado durante la pulsación. Las medidas que siguen identifican el control de origen. Las dimensiones de adaptación a las páginas de Omar se proponen como valores de implementación.

## Web 1.0 · WFMU

**Composición de referencia.** En la captura, la página ocupa unos 1090 px centrados sobre gris cálido. Una franja negra con esquinas superiores redondeadas reúne dos líneas de navegación de color crema. Debajo hay dos columnas contiguas. La izquierda ocupa aproximadamente el 35 %, con fondo azul apagado, marca, acción circular, descripción y directorio. La derecha tiene fondo caqui, una ilustración enmarcada por su propio margen y una lista densa de emisiones con filas alternas. Los signos de identidad son la densidad, la variedad tipográfica y el contraste entre el directorio y el cartel ilustrado. [WFMU](https://wfmu.org/)

**Traducción a la portada.** Usar una envolvente de 1092 px como máximo, fondo exterior cercano a #dad8d6, lateral #6392a5, panel #cecc98 y crema #faf7b5. En la primera línea de cabecera van los destinos principales. En la segunda, enlaces a juegos, apps y archivo. En el lateral, marca propia, triángulo «Jugar al destacado» si existe un juego web, texto personal y directorio. A la derecha, el cartel del proyecto destacado con su pie. Debajo, ordenar proyectos y entradas como filas de programación. El título identifica cada obra y el enlace secundario explica qué abre. Omitir los elementos de emisión, donación o cuenta de usuario que carezcan de equivalente real.

**Catálogo, ficha y blog.** El catálogo combina un índice lateral de categorías con una lista compacta de obras. La ficha conserva el marco y coloca la imagen grande y la sinopsis en la zona editorial. Las descargas parecen un directorio con etiquetas de texto. En el blog usar subtítulos serif subrayados y cuerpo sans de 16 px como punto de partida. En pantallas estrechas mover el directorio extenso tras el contenido principal y mantener la navegación superior accesible. Permitir que los enlaces se repartan en varias líneas.

**Controles.** Para el acceso principal usar un triángulo oscuro dentro de círculo crema y una etiqueta visible. Los enlaces de texto conservan una respuesta inmediata, con subrayado al foco y al pasar el puntero. En «Contact Us» se observó un enlace sencillo sin transformación ni animación declarada. Usar foco exterior de alto contraste para teclado. Si se incorporan flechas anterior/siguiente al cartel, el visitante controla el avance. En modo de movimiento reducido el cambio de imagen es directo.

## Neobrutalismo · Neobrutalism Components

**Composición de referencia.** Franja amarilla baja, navegación casi blanca con regla negra, portada azul pálido cuadriculada, titular centrado de mucho peso, una palabra verde contorneada y estrellas verdes con borde negro. La cuadrícula continúa por debajo del contenido y sus adornos se sitúan en los márgenes. En el escaparate, la franja puede contener la última publicación enlazada cuando exista. La portada debe destacar un título real con una acción azul. [Neobrutalism Components](https://www.neobrutalism.dev/)

**Geometría.** Proponer cuadrícula de 70 px con dos gradientes lineales finos, borde de control de 2 px, radio de 4–6 px y sombra sólida negra. Usar azul #5294ff para la acción principal, que coincide con el color calculado del botón observado. Distribuir los proyectos en tarjetas delimitadas con recortes rectangulares y mantener el lienzo jugable libre de ornamentos. El artículo usa un título de gran tamaño, una columna de 65 caracteres y metadatos separados por una regla. En móvil reducir titular y márgenes decorativos antes de reducir el cuerpo de lectura.

**Botón medido.** En «Get started», la sombra inicial es negra, 4 px a la derecha y 4 px hacia abajo, con desenfoque cero. En hover el propio botón se traslada 4 px en ambos ejes y la sombra desaparece. La transición declarada dura 150 ms y usa `cubic-bezier(.4,0,.2,1)`. Durante la pulsación observada mantiene el desplazamiento. Aplicar esa mecánica a «Jugar», «Descargar» y el selector. Reservar 4 px de espacio para proteger el borde del recorte. Para tacto aplicar el mismo estado al presionar. Para teclado conservar el anillo de foco con separación y usar el hundimiento al activar.

**Detalles de implementación.** Aplicar la transición solo a desplazamiento y sombra. Dibujar el motivo cuadrado en la capa de fondo y marcar las estrellas como decorativas. Los filtros activos conservan borde y texto aunque desaparezca la sombra. Probar un puntero justo en el borde superior izquierdo del botón para detectar alternancia entre reposo y hover. Mantener la región sensible estable con un contenedor o una capa interior desplazable.

## Cyberpunk · Portal oficial de Cyberpunk 2077

**Composición de referencia.** El primer plano de la portada es amarillo intenso. La imagen del personaje ocupa la derecha, mientras el título negro, estrecho y en mayúsculas domina la izquierda. Arriba a la derecha flota una banda oscura translúcida con extremos angulares. Las llamadas a la acción presentan línea fina, pequeña muesca lateral y esquina inferior derecha cortada. El peso visual lo aportan dirección de arte, recorte y tipografía. Usar arte propio de los juegos a pantalla ancha, con punto focal ajustado para dejar espacio al título. [Portal de Cyberpunk](https://www.cyberpunk.net/es/en/)

**Medidas y estados observados.** La hoja del portal define el botón de portada con altura 48 px, ancho mínimo 232 px, texto centrado en mayúsculas y bordes laterales de 20 px que forman el marco mediante `border-image`. En «Watch trailer», el texto calculado siguió negro y el interior transparente al pasar el puntero y al pulsar. En el menú superior sí aparece una inversión cromática definida en CSS. La opción bajo el puntero adquiere fondo #fcee0a y texto negro, la flecha pasa a negro y se despliega la lista. Las opciones de la lista resaltan en amarillo. Reproducir esa diferencia de comportamiento entre navegación y botones.

**Adaptación.** En portada usar «Jugar» y «Ver ficha» en la posición de las dos acciones. Construir un marco propio con dos capas CSS poligonales o una imagen de borde propia con extremos fijos. El marco debe conservar la esquina cortada al ensancharse por una traducción. En el catálogo, usar bandas de categoría y capturas anchas con fecha y título alineados. En la ficha, el visor sustituye al cartel al iniciar. Las descargas comparten la tipografía condensada de los rótulos, con nombres de archivo en texto legible. En el blog reservar el amarillo para cabecera, separadores y enlaces destacados. Usar cuerpo convencional en caja mixta para los párrafos.

**Teclado y móvil.** Ofrecer al menú la misma inversión con foco visible. Los submenús se abren al activar, exponen su estado y se cierran con Escape devolviendo el foco al disparador. En móvil, apilar acciones y permitir que el ancho mínimo baje al ancho disponible. Reencuadrar el arte antes de que invada el título. Comprobar el foco fuera del polígono recortado y el contraste sobre cada portada. Mantener visor y texto de lectura libres de parpadeos.

## Material Design 3 · Portada de M3

**Composición de referencia.** Un carril vertical estrecho contiene icono y texto. El destino activo recibe una cápsula de color. La portada es una pareja de superficies amplias de esquinas redondeadas, con titular oscuro de gran cuerpo, texto secundario y botón violeta en forma de píldora. La separación procede principalmente de tonos y espacio entre superficies. Proponer un carril de 76–80 px, separación de 8 px entre paneles, radio de 24 px y un margen interior adaptable entre 24 y 56 px. [Material Design 3](https://m3.material.io/)

**Botón medido.** En «Get started» el fondo calculado es #6442d6 y la etiqueta blanca. En reposo la capa blanca superpuesta tiene opacidad 0. En hover alcanza 0,08 con transición de 200 ms y curva `cubic-bezier(.2,0,0,1)`. Durante la pulsación se observó una capa ripple que cambia su escala. Para «Jugar» y «Leer», anclar la onda al punto de contacto, centrarla al activar con teclado y recortarla al radio del botón. Crear el efecto como elemento decorativo dentro de un único enlace o botón semántico. La capa de estado debe quedar por debajo de la etiqueta.

**Tarjeta medida.** La tarjeta «Get started» situada más abajo tiene otra respuesta. Su CSS transiciona radio y color de fondo durante 300 ms con la misma curva, y el título admite transición de variación tipográfica. Para catálogo y recomendaciones, usar esa duración en las tarjetas. Conservar una altura estable al cambiar el peso del título y no aplicar la animación de tarjeta a cada fila de descargas.

**Adaptación por página.** El carril contiene Inicio, Proyectos, Blog y Estilo. En la portada, usar una superficie para el texto y su acción y otra para el arte del juego. En catálogo, mostrar los tres filtros como chips, con marca adicional en el elegido. En ficha, agrupar cada familia de descargas en una superficie tonal. En blog, usar cabecera espaciosa y cuerpo en una columna; las entradas sugeridas pueden volver a la cuadrícula. En móvil, convertir el carril en navegación inferior o superior compacta con etiquetas y área táctil de al menos 44 px. Comprobar que la navegación fija deja visible el último enlace.

## Un DOM, cuatro composiciones

Usar una jerarquía común de encabezado, navegación, contenido principal y pie. Definir áreas de grid para navegación, presentación, arte, catálogo y metadatos. Cada hoja de tema elige áreas, relaciones de tamaño, tipografía y reglas de interacción. Preservar el orden de lectura, el foco y el mismo iframe al cambiar `data-theme` en la raíz. Los marcos ilustrados y la cuadrícula pertenecen al CSS y los assets locales. El WEBBUILD conserva únicamente contenido y referencias a su arte.

Guardar un valor validado en almacenamiento local. Una preferencia desconocida vuelve a Web 1.0. «Alternar» rota en el orden indicado durante una navegación completa, con el índice de sesión en sessionStorage. Mantener estable la elección al cambiar de ancla o al restaurar la misma página. Respetar la preferencia de movimiento reducido desde el primer pintado. Sustituir traslaciones y ondas por cambios de borde o color instantáneos. El blog clásico se entrega con su propia plantilla sin cargar selector, temas ni scripts.

## Verificación de fidelidad

| Escenario | Qué revisar |
| --- | --- |
| Portada a la anchura de cada captura | Comparar silueta de cabecera, relación entre arte y título, densidad y ubicación de la acción principal. Excluir la barra del navegador al medir. |
| Botones con ratón, teclado y tacto | Capturar reposo, hover estabilizado, pulsación y retorno. En Neobrutalismo medir desplazamiento y sombra. En Cyberpunk revisar marco, inversión del menú y apertura. En Material comprobar capa de estado y origen de la onda. |
| Ficha con juego iniciado | Cambiar por los cuatro temas. Deben mantenerse el iframe, el progreso de la partida y el acceso al control de pantalla completa. |
| 360, 768 y 1440 px, zoom al 200 % | Revisar navegación, descarga con nombre largo, retorno al índice, lectura completa del título y ausencia de desplazamiento horizontal de la página. |
| Movimiento reducido o JS deshabilitado | Comprobar foco y activación en todos los controles disponibles. Con JS deshabilitado las rutas, filtros y descargas siguen funcionando desde el HTML inicial. |

Conservar como muestras de comparación una portada, un catálogo, una ficha con juego y un artículo por tema. Para cada ajuste registrar referencia, componente y estado. Esto permite corregir una sombra o el ritmo de una transición sin alterar las otras tres identidades.
