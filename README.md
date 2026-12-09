<p align="center">
  <img src="assets/branding/don-key-icon-256.png" alt="Don-Key Plugins Logo" width="140" />
</p>

# Don-Key Symphonic Perc — Percusión Sinfónica y Láminas Orquestales (VST3 / AU / Standalone)

**Don-Key Symphonic Perc** es un instrumento virtual gratuito y de código abierto (**GPLv3**) para la colección **Don-Key Plugins** (por **Manuel Camargo**), diseñado para producción orquestal y sinfónica con **253 muestras reales en Dominio Público (CC0-1.0)** de la librería **Versilian Community Sample Library (VCSL)** integradas directamente en el plugin (cero descargas externas requeridas).

> © 2026 **Manuel Camargo — Don-Key Plugins** · Ver [LICENSE](LICENSE), [ASSETS_LICENSE.md](ASSETS_LICENSE.md) y [assets/branding/CREDITS.txt](assets/branding/CREDITS.txt).

---

## Instrumentos y 9 Presets Sinfónicos

### Presets en Modo Pads (20 Pads + Teclado MIDI Dual / GM Orquesta)
1. **Orquesta Sinfónica (Kit):** Timbales (Grave, Medio, Agudo, Redoble), Bombo de Concierto (*Gran Cassa* + Redoble), Caja Sinfónica (*Concert Snare* + Redoble), Triángulo (Abierto, Apagado, Redoble con grupo de muteo `M1`), Platillos de Choque (*Piatti*), Platillo Suspendido (Golpe y Crescendo), Tam-Tam / Gong, Pandereta (Golpe y Redoble), Xilófono, Glockenspiel y Campana Tubular.
2. **Triángulos, Platillos y Efectos:** Triángulo 3" (Abierto, Apagado, Redoble) y Triángulo 6", Platillos Piatti (`pp–ff` + Corto/Choke), Platillo Suspendido (Golpe, Bell, Crescendo), Tam-Tam / Gong + Frotado, Crótalos (*Finger Cymbals*), Pandereta (Golpe, Agitada, Redoble), Látigo (*Slapstick*), Cascabeles de Trineo (*Sleigh Bells*), Caja China (*Woodblock*), Árbol de Campanas (*Bell Tree*) y Yunque Sinfónico (*Anvil*).

### Presets Cromáticos (Multi-muestreados por rango MIDI + Teclado Interactivo)
3. **Timbales Sinfónicos (Timpani):** Golpes en `C2–C4` (3 capas dinámicas × 2 Round-Robin, afinación calibrada a `A4 = 440 Hz`) + **Redobles de Timbal** en `C#4–C6`.
4. **Xilófono de Concierto (Baqueta Dura):** Registro `F3–C7` con 2 capas (`pp` / `ff`).
5. **Xilófono (Baqueta Media):** Registro `F3–C7`, timbre cálido y articulado.
6. **Marimba Sinfónica (5 Octavas):** Registro `F1–C6` con 3 capas dinámicas (`soft` / `med` / `loud`).
7. **Glockenspiel (Carillón Orquestal):** Registro `G4–C7` con 3 capas dinámicas cristalinas.
8. **Vibráfono Sinfónico:** Registro `F2–E5` (baqueta suave en dinámicas bajas, baqueta dura en dinámicas altas + sustain).
9. **Campanas Tubulares (Chimes):** Registro `C3–F5` (2 capas dinámicas con resonancia natural de catedral).

---

## Características técnicas

- **Interfaz fotorrealista y redimensionable:** Panel izquierdo con selector visual de los 9 instrumentos/kits (con miniaturas fotorrealistas al estilo *Don-Key Strings*), vista escénica de estudio en alta resolución para cada instrumento, 20 pads interactivos en modo Kit, teclado de concierto y ventana redimensionable (`940×600` hasta `2400×1500`).
- **253 muestras FLAC sin pérdida (44.1 kHz / 16-bit)** de **VCSL (CC0-1.0)** embebidas en el binario (`~25 MB`).
- **Grupos de Muteo / Choke reales (`M1`–`M5`):** *Triángulo Apagado* silencia al instante el *Triángulo Abierto*, igual que la mano del percusionista; lo mismo para *Piatti*, *Platillo Suspendido*, *Pandereta* y *Caja Sinfónica*.
- **Secuenciador de Audición Orquestal (`AUDICIÓN`):** Patrones sinfónicos (*Sinfonía Clásica*, *Marcha & Scherzo*, *Fanfarria de Sala*) y motivos melódicos adaptados a cada instrumento cromático, con control de BPM (`50–200`).
- **Inspector de Pad / Instrumento:** Afinación (`-12` a `+12` semitonos), Nivel (`dB`), Paneo estéreo, Decay, Envío a Sala Sinfónica y soporte para **Cargar WAV/FLAC/AIFF propio** en los pads.
- **Bus Master Sala Sinfónica:** *Cuerpo* (saturación cálida), *Brillo* (EQ tonal), *Concert Hall Reverb* estéreo (`Mix` + `Size`) y limitador suave de salida.

---

## Compilación (Linux / macOS / Windows)

### Requisitos previos
- CMake >= 3.22, compilador C++17 (`g++`, `clang++`, MSVC o Xcode).
- En Ubuntu / Debian:
  ```bash
  sudo apt-get install -y build-essential cmake ninja-build pkg-config dpkg-dev \
    libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev \
    libxi-dev libfreetype-dev libfontconfig1-dev libgl1-mesa-dev libcurl4-openssl-dev
  ```

### Compilar VST3, Standalone y Tests
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 4
ctest --test-dir build --output-on-failure
```

Para generar el paquete `.deb` en Linux:
```bash
chmod +x scripts/make-deb.sh
./scripts/make-deb.sh
```

Para instalar el VST3 en Linux:
```bash
mkdir -p ~/.vst3
cp -r "build/DonKeySymphonicPerc_artefacts/Release/VST3/Don Key Symphonic Perc.vst3" ~/.vst3/
```

Para instalar en macOS (Apple Silicon + Intel Universal):
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release -j 4
cp -R "build/DonKeySymphonicPerc_artefacts/Release/VST3/Don Key Symphonic Perc.vst3" ~/Library/Audio/Plug-Ins/VST3/
cp -R "build/DonKeySymphonicPerc_artefacts/Release/AU/Don Key Symphonic Perc.component" ~/Library/Audio/Plug-Ins/Components/
```

---

## Créditos y Licencia

- **Autor:** © 2026 Manuel Camargo — **Don-Key Plugins**
- **Código fuente:** **GNU General Public License v3.0 (GPLv3)** — ver [LICENSE](LICENSE).
- **Muestras de audio:** **Versilian Community Sample Library (VCSL)** bajo **CC0-1.0 (Dominio Público)** — ver [ASSETS_LICENSE.md](ASSETS_LICENSE.md).
