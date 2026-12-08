# Registro de destinos de WEBBUILD

Cada línea de `binaries` declara **un archivo que el autor tiene**. Se admite una ficha sin bloque, un único destino o cualquier subconjunto válido. El catálogo no exige completar plataformas, generar variantes ni presentar huecos. El motor empaqueta lo declarado. La compatibilidad concreta del ejecutable es responsabilidad de quien lo distribuye.

## Matriz de claves canónicas

Las tres familias principales son **x64, ARM y RISC-V de 64 bits**. Usar `arm64` para ARM de 64 bits y `armv7` para ARM de 32 bits. Se conserva `x86` como destino opcional para distribuciones antiguas.

| Sistema | x64 | ARM de 64 bits | RISC-V de 64 bits |
| --- | --- | --- | --- |
| Linux glibc | `linux-x64-glibc` | `linux-arm64-glibc` | `linux-riscv64-glibc` |
| Linux musl | `linux-x64-musl` | `linux-arm64-musl` | `linux-riscv64-musl` |
| FreeBSD | `freebsd-x64` | `freebsd-arm64` | `freebsd-riscv64` |
| OpenBSD | `openbsd-x64` | `openbsd-arm64` | `openbsd-riscv64` |
| NetBSD | `netbsd-x64` | `netbsd-arm64` | `netbsd-riscv64` |

Windows acepta `windows-x64`, `windows-arm64` y `windows-x86`, además del paquete combinado. Para móviles se puede declarar también `android-riscv64` cuando el autor distribuya un binario para esa ABI.

Las filas BSD identifican un paquete para ese sistema y esa CPU. Una clave puede servir para conservar un juego de una versión antigua del sistema. El autor debe indicar en el cuerpo las versiones de sistema y las instrucciones que haya probado. Para Linux se puede añadir un cuarto componente `drm`, `wayland` o `x11`. Por ejemplo, `linux-arm64-musl-drm` identifica una edición para acceso gráfico directo mediante DRM/KMS. Sin sufijo, la interfaz muestra «multientorno» según la convención del autor. Ello no implica independencia de libc ni de CPU.

| Otros destinos | Claves admitidas | Qué significa «descargar» |
| --- | --- | --- |
| macOS | `macos-x64`, `macos-arm64`, `macos-universal` | Paquete para Intel, Apple Silicon o un paquete universal que cubra ambas. Identificar claramente el sistema incluso si el nombre del archivo dice Universal. |
| Windows, paquete combinado | `windows-universal` | Un único instalador o archivo con varias arquitecturas de Windows. Indicar cuáles incluye el autor. |
| Android | `android-arm64`, `android-armv7`, `android-x86`, `android-x64`, `android-universal` | APK por ABI o APK múltiple. Usar arm64 para arm64-v8a, armv7 para armeabi-v7a y x64 para x86_64. Un AAB debe rotularse como paquete de distribución. |
| iOS y iPadOS | `ios-arm64`, `ios-universal` | Archivo del autor con notas de versión mínima, firma y canal de instalación. «Universal» aquí indica iPhone y iPad según lo declarado por el autor. Descargar un IPA y poder instalarlo son operaciones distintas. |
| Multiplataforma | `universal` | Un único paquete portable, por ejemplo un JAR. Describir entornos compatibles y runtime requerido en el cuerpo. Mostrar «Paquete multiplataforma». |
| Navegador | `emscripten` | HTML inicial de un export autocontenido. Se importa el árbol completo de su directorio y se ofrece «Jugar» en juegos o «Abrir app» en apps. |

## Ejemplo con tres descargas y una edición jugable

```text
binaries {
  linux-x64-glibc-drm = "dist/orbita-kms.tar.gz"
  freebsd-arm64 = "dist/orbita-freebsd14-aarch64.tar.xz"
  android-universal = "dist/orbita.apk"
  emscripten = "web/index.html"
}
```

La página renderiza tres enlaces de descarga y la acción del navegador. La sección BSD contiene una fila «FreeBSD · ARM64». La edición de Linux muestra «x86-64 · glibc · DRM/KMS». Al abrir esa misma página desde iOS siguen estando disponibles las tres descargas. El agente de usuario puede ser ambiguo y el visitante podría estar buscando un archivo para otro equipo.

## Resolución y presentación

1. Comparar primero los destinos simples y luego analizar el formato específico del sistema. Validar contra las tablas. Por ejemplo, `linux-arm64` necesita libc, `freebsd-x64-glibc` lleva un componente ajeno a la familia y `android-x64-drm` lleva un protocolo reservado a Linux.
2. Rechazar dos líneas con la misma clave, incluso si apuntan a rutas diferentes. La CLI conserva la línea de cada declaración para mostrar ambos lugares. Dos claves distintas pueden compartir archivo si el autor declara expresamente su compatibilidad.
3. Resolver la ruta dentro de la preparación, verificar que es un archivo regular legible y medir sus bytes. Para `emscripten`, exigir HTML de entrada en una carpeta dedicada, separada del manifiesto y de las descargas nativas. Así se puede copiar el árbol completo sin arrastrar borradores.
4. Calcular SHA-256 leyendo por bloques. Guardar ruta pública, nombre de descarga, bytes, suma y clave. Separar las rutas de publicación por proyecto y destino para que dos archivos llamados `game.zip` no colisionen. Escapar cada segmento de URL y conservar el nombre legible en la etiqueta de descarga.
5. Ordenar por familia, arquitectura, libc y protocolo en un orden fijo. Colocar el reproductor antes de las descargas y reunir los paquetes universales bajo el sistema que les corresponda. Cada fila tiene nombre, tamaño, enlace directo y suma consultable. Los lectores de pantalla deben distinguir dos enlaces sin depender de un icono de sistema.
6. Si un paquete excede límites de alojamiento, señalar el archivo y el proveedor antes del despliegue. Mantener el índice del último artefacto válido. Para distribución por espejos, verificar que las copias correspondan a la misma suma antes de anunciar su disponibilidad.

## Casos que debe cubrir la implementación

Generar un manifiesto de prueba por cada celda de las dos tablas, otro que los reúna y uno sin `binaries`. Probar dos variantes Linux con igual CPU pero distinta libc, dos BSD con idéntico nombre de descarga, un paquete universal junto a uno específico y un APK cuyo nombre contenga espacios. Verificar que cambiar una sola clave actualiza solo la descarga correspondiente y sus índices. Un archivo llamado `arm64.zip` declarado en una clave x64 sigue siendo responsabilidad del autor. Inferir arquitecturas por nombre de archivo introduciría errores.
