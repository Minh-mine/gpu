# GPU separada del EFI — refactorización parcial

Origen: https://github.com/JulioNectar/Hackintosh-XPS13Plus-IrisXe-Tahoe
La revisión exacta está en UPSTREAM_COMMIT. Autores originales: JulioNectar,
StezzaPilot/NootedGreen y Steven Michaud/HookCase. Modificaciones de esta entrega:
extracción, eliminación de tres sobrescrituras de pixelClock y módulo display_policy.hpp.
Se mantienen las licencias originales y sus restricciones de distribución.

## Contenido y alcance
- src/NootedGreen: código gráfico C++ extraído; no contiene EFI ni configuración personal.
- src/HookCase y macos: capa complementaria y parches originales de espacio de usuario;
  se conservan en sus lenguajes originales, NO están convertidos íntegramente a C++.
- src/display_policy.hpp: nueva lógica C++17 independiente de IOKit, sin resolución,
  pitch, reloj, profundidad ni ID de modo predeterminados. Valida tamaños, alineación,
  capacidad del buffer y coincidencia no ambigua con modos enumerados.
- Se quitaron las tres asignaciones de pixelClock=785400000 en maxSupportedDepths, validateModeDepth y
  setupDisplayTiming. Ahora se conserva el timing recibido por el controlador.

## Estado real
NO es una reescritura completa ni un controlador universal listo para instalar.
Las políticas convertStride y acceptWidth están integradas en paramsSurfCompare y
validateDisplayMode; bootMode sigue sin integrarse. Las pruebas ejecutan el módulo
portable, no los hooks IOKit.
El código original sigue incluyendo parches de topología, IDs de modo, offsets de
estructuras privadas y decisiones particulares del equipo. No basta con sustituir
literales por variables: hace falta conocer el significado y origen de cada dato.
La eliminación del reloj forzado puede cambiar el comportamiento del equipo original.

## Integración pendiente
1. Obtener por cada framebuffer un snapshot consistente del modo activo y su tabla
   enumerada; pasar timing, ID y profundidad a bootMode. Sin coincidencia, conservar
   el resultado/error original y posponer el arreglo hasta disponer de la tabla.
2. Obtener pitch REAL, formato, tamaño asignado y unidad de stride del layout activo.
   No calcular pitch únicamente con ancho*4: puede tener padding o usar otro formato.
   Pasar esos datos a stride y escribir sólo si la validación tiene éxito.
3. Reemplazar coordinadamente applyFixBootMode, getCurrentDisplayMode,
   getPixelInformation y la inyección temprana de timings; no sustituir sólo un ID.
4. Detectar topología desde fusibles documentados de cada generación; si no se
   reconoce el dispositivo, rechazar el parche. Mantener tablas de registros,
   máscaras y firmas ABI versionadas: son constantes del protocolo, no del monitor.
5. Verificar firmas y versiones de los binarios Apple antes de aplicar cada parche.

## Compilación y pruebas
Módulo portable: cmake -S . -B build-policy && cmake --build build-policy &&
ctest --test-dir build-policy --output-on-failure
También: c++ -std=c++17 -Wall -Wextra -Werror -Isrc tests/policy.cpp -o policy-tests

El build del kext sigue requiriendo macOS, Command Line Tools, MacKernelSDK y Lilu;
ver build-nootedgreen.sh. No se compiló el kext ni se verificó arranque, Metal,
suspensión o monitores externos en este entorno Linux. Los binarios Apple no están
incluidos. No copiar este paquete encima de un EFI funcional como si estuviera validado.

## Segunda iteración
- display_policy.hpp ahora usa stdint.h y no necesita la biblioteca estándar C++:
  compatible con las opciones -nostdinc++ / -fno-exceptions del build del kext.
- paramsSurfCompare conserva pitch y tiling del controlador; ya no fuerza formato
  lineal ni infiere cuatro bytes por píxel, ni usa fallbacks 0xa0/0x14. El argumento
  ngreenstride sólo acepta el valor existente: no se conoce aquí el tamaño del buffer
  para validar un cambio. -ngreenxtile deja de modificar este hook.
- validateDisplayMode respeta el doble puntero indicado por el símbolo original.
  ngreen-max-width=N reemplaza -ngreenmax2560; ausente o cero no limita el ancho.
- Pruebas ampliadas: conversión de unidades, overflow, divisibilidad, entradas nulas,
  límites inclusivos, pitch con padding, tamaño insuficiente y modos ambiguos.
- Esto cambia el comportamiento experimental del fork. Conservar layout evita una
  conversión incorrecta, pero puede retirar un workaround necesario en el XPS.
- Persisten los IDs sintéticos de boot, topología por defecto y otros parches ABI.
  No se afirma autodetección completa ni soporte de cualquier GPU/panel.

Validación segunda iteración: compilación C++17 con -Wall -Wextra -Werror,
-fno-exceptions -fno-rtti -nostdinc++; pruebas normales y UBSan. No se ejecuta ASan
porque el entorno anterior impide LeakSanitizer. No se compiló el kext de macOS.
