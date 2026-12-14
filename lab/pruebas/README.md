# Pruebas del trujamán

Programas que no están en el libro y que el trujamán (`lab/trujaman.cpp`) ha de recorrer como gdb
(`herramientas/rastro_gdb.py`). Son los casos que un lector escribe en el laboratorio y que los capítulos no
cubren: de momento, hilos (variables de condición, `std::async`, `std::latch`, `std::barrier`, semáforos,
`atomic::wait`, `stop_token`, promesas, `scoped_lock` con dos cerrojos, recursión en un hilo).

La integración continua (`.github/workflows/cpp.yml`) las traza con gdb en una carpeta aparte y compara con
ellas las paradas y la traza del trujamán. Para hacerlo a mano:

```sh
export TRAZAS=/tmp/trazas-pruebas TRUJAMAN_PRUEBAS=/tmp/trujaman-pruebas
mkdir -p "$TRAZAS"
python3 herramientas/trazar.py lab/pruebas/*.cpp
python3 lab/comparar_paradas.py
node lab/comparar_trazas.mjs
```

Sus trazas no se guardan en `datos/trazas`: esa carpeta es la del libro.
