// Pruebas de escritorio: g++ -std=c++17 test_control.cpp -o test && ./test
// No copiar este archivo a Wokwi: tiene su propio main de pruebas.
#include "control.hpp"
#include <cassert>
#include <cstdio>
// Ejecuta las pruebas independientes del hardware con C++ estándar.
int main() {
    // Verifica la selección con distintas semillas y múltiples rondas de cada botón.
    for (unsigned seed=1; seed<500; ++seed) {
        db9::Archivo a; a.semilla(seed); unsigned last[3]{};
        for (int round=0; round<50; ++round) {
            unsigned seen[3]{};
            for (int draw=0;draw<3;++draw) for (unsigned b=0;b<3;++b) {
                unsigned id=a.siguiente(b), bit=1u<<id, expected=0;
                for(auto r:db9::registros[b]) expected|=1u<<r;
                assert(expected&bit); assert(!(seen[b]&bit)); assert(last[b]!=id);
                seen[b]|=bit; last[b]=id;
            }
        }
    }
    // Comprueba pulsaciones cortas, largas y la combinación secreta.
    db9::Gestos g;
    assert(g.actualizar(1,1,0)==0);
    assert(g.actualizar(0,0,60)==1); // pulsacion corta
    assert(g.actualizar(2,2,100)==0);
    assert(g.actualizar(2,0,280)==2); // pulsacion larga
    assert(g.actualizar(2,0,400)==0);
    assert(g.actualizar(0,0,410)==0);
    assert(g.actualizar(4,4,420)==0);
    assert(g.actualizar(0,0,460)==3);
    assert(g.actualizar(1,1,500)==0);
    assert(g.actualizar(3,2,530)==0);
    assert(g.actualizar(7,4,560)==10);
    assert(g.actualizar(7,0,1000)==0);
    assert(g.actualizar(3,0,1100)==0);
    assert(g.actualizar(7,4,1200)==0); // no repetir hasta soltar todos
    assert(g.actualizar(0,0,1300)==0);
    assert(g.actualizar(7,7,1400)==10);
    assert(g.actualizar(0,0,1450)==0);
    assert(g.actualizar(4,4,1500)==0);
    assert(g.actualizar(0,0,1550)==3);
    assert(g.actualizar(1,1,1600)==0);
    assert(g.actualizar(1,0,1780)==1);
    assert(g.actualizar(3,2,1800)==0);
    assert(g.actualizar(7,4,1820)==10); // combinacion tardia
    // Simula cambios rápidos de un botón para comprobar el filtro antirrebote.
    db9::Boton b;
    assert(!b.actualizar(true,0)); assert(!b.actualizar(false,5));
    assert(!b.actualizar(true,10)); assert(b.actualizar(true,35));
    assert(b.presionado()); assert(!b.actualizar(true,60));
    assert(!b.actualizar(false,70)); assert(!b.actualizar(false,95)); assert(!b.presionado());
    // Comprueba el funcionamiento de los plazos al desbordarse el contador.
    db9::Gestos wrap; assert(wrap.actualizar(1,1,0xfffffff0u)==0);
    assert(wrap.actualizar(1,0,164u)==1);
    // Imprime el resultado si todas las comprobaciones anteriores fueron superadas.
    std::puts("OK: 499 semillas, 50 rondas por boton, combinaciones, antirrebote y desbordamiento");
}
